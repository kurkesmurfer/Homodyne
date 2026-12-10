#!/bin/bash
# release.sh -- prerelease / release steps behind `make prerelease` and `make release`.
# Master: Plugins/Kurkesmurfer/templates/mk/release.sh. Called by mk/kurk.mk:
#   release.sh prerelease <Slug> <version> "<targets>" [rcN]
#   release.sh release    <Slug> <version> "<platforms>" [rcN]
set -euo pipefail
die() { echo "$1: $2" >&2; exit 1; }
step=$1 slug=$2 version=$3 list=$4 rc=${5:-}
command -v gh >/dev/null || die "$step" "GitHub CLI (gh) not found: brew install gh, then gh auth login"
url=$(git remote get-url origin) || die "$step" "no git remote 'origin'"
repo=$(echo "$url" | sed -E 's#^(git@github\.com:|https://github\.com/)##; s#\.git$##')
git fetch -q --tags origin

rcs=$(git tag -l "v$version-rc*" | sed "s/^v$version-rc//" | grep -E '^[0-9]+$' | sort -n || true)
last=$(echo "$rcs" | tail -1)

case "$step" in
prerelease)
  [ -z "$(git status --porcelain --untracked-files=no)" ] || die prerelease "uncommitted changes: commit first"
  git fetch -q origin
  [ "$(git rev-parse HEAD)" = "$(git rev-parse @{u} 2>/dev/null)" ] || die prerelease "HEAD is not pushed (git push first)"
  n=${rc:-$(( ${last:-0} + 1 ))}; tag="v$version-rc$n"
  git rev-parse -q --verify "refs/tags/$tag" >/dev/null && die prerelease "$tag exists already"
  if [ -f .github/workflows/kurk-build.yml ]; then
    git tag -a "$tag" -m "$slug $version rc$n"
    git push -q origin "$tag"
    echo "pushed $tag: GitHub builds it and creates the pre-release (Actions tab: https://github.com/$repo/actions)"
  else
    # No CI in this repo (private plugins): build here, upload from here.
    out="build/release/$tag"; rm -rf "$out"; mkdir -p "$out"
    for t in $list; do
      case $t in
        vcv) make toolchain-batch
             cp "${TOOLCHAIN_DIR:?}/plugin-build/$slug-$version-"*.vcvplugin "$out/" ;;
        mm)  make mm && cp "metamodule/metamodule-plugins/$slug-v$version.mmplugin" "$out/" ;;
        nt)  make nt && cp distingnt/plugins/*.o "$out/" ;;
        daisy) make daisy && for f in daisy/build/*.bin; do cp "$f" "$out/$slug-$version-daisy-$(basename "$f")"; done ;;
      esac
    done
    ( cd "$out" && shasum -a 256 * > SHA256SUMS && cat SHA256SUMS )
    git tag -a "$tag" -m "$slug $version rc$n" && git push -q origin "$tag"
    printf 'Pre-release built locally from %s. Not a release: smoke test it first.\n\nSmoke tests (written by fetch-test.sh; `make release` needs a PASS for every platform):\n' \
      "$(git rev-parse HEAD)" > "$out.notes"
    gh release create "$tag" -R "$repo" --prerelease --verify-tag --title "$slug $tag" --notes-file "$out.notes" "$out"/*
  fi ;;

release)
  # Families release independently: vcv (lin/win/mac x64/mac arm64), mm, nt, daisy.
  # A family goes out when all of ITS platforms have a PASS on the rc; the others
  # stay pending and are added to the same release later (`make release` again).
  # All families of one version come from one rc (one commit). A fix that a later
  # family needs is a new version.
  fam_of() { case $1 in lin-x64|win-x64|mac-x64|mac-arm64) echo vcv ;; *) echo "$1" ;; esac; }
  asset_fam() { case $1 in *.vcvplugin) echo vcv ;; *.mmplugin) echo mm ;; *.o) echo nt ;; *daisy*.bin) echo daisy ;; *) echo other ;; esac; }
  final="v$version"
  if gh release view "$final" -R "$repo" >/dev/null 2>&1; then
    from=$(gh release view "$final" -R "$repo" --json body -q .body | sed -nE 's/.*pre-release (v[^ ]+-rc[0-9]+).*/\1/p' | head -1)
    [ -n "$from" ] || die release "$final exists but does not name its rc"
    [ -z "$rc" ] || [ "$from" = "v$version-rc$rc" ] || die release "$final was released from $from; other families must come from that rc too (or make a new version)"
    tag=$from; exists=1
  else
    n=${rc:-$last}; [ -n "$n" ] || die release "no v$version-rcN tag: make prerelease first"
    tag="v$version-rc$n"; exists=0
  fi
  body=$(gh release view "$tag" -R "$repo" --json body -q .body) || die release "no GitHub pre-release $tag (CI still running?)"
  have=""; [ $exists = 1 ] && have=$(gh release view "$final" -R "$repo" --json assets -q '.assets[].name')
  fams=""; for p in $list; do f=$(fam_of "$p"); case " $fams " in *" $f "*) ;; *) fams="$fams $f" ;; esac; done
  [ -z "${FAMILY:-}" ] || fams=" $FAMILY"
  ready="" pending=""
  for f in $fams; do
    done_f=0; for a in $have; do [ "$(asset_fam "$a")" = "$f" ] && done_f=1; done
    if [ $done_f = 1 ]; then echo "  $f: released already"; continue; fi
    miss=""
    for p in $list; do
      [ "$(fam_of "$p")" = "$f" ] || continue
      v=$(echo "$body" | grep -E "^- $p: (PASS|FAIL)" | tail -1 | awk '{print $3}' || true)
      [ "$v" = PASS ] || miss="$miss $p(${v:-untested})"
    done
    if [ -z "$miss" ]; then ready="$ready $f"; echo "  $f: ready"; else pending="$pending $f"; echo "  $f: pending, no PASS for$miss"; fi
  done
  echo "smoke results for $tag:"; echo "$body" | grep -E '^- [a-z0-9-]+: (PASS|FAIL)' || true
  [ -n "$ready" ] || die release "nothing to release from $tag"
  read -r -p "Release$ready of $slug $version from $tag? Type the version to confirm: " ok
  [ "$ok" = "$version" ] || die release "not confirmed, nothing done"
  sha=$(git rev-parse "$tag^{commit}")
  d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
  gh release download "$tag" -R "$repo" -D "$d"
  ( cd "$d" && shasum -a 256 -c SHA256SUMS )
  up=""
  for a in $(cd "$d" && ls); do
    f=$(asset_fam "$a"); case " $ready " in *" $f "*) up="$up $a" ;; esac
  done
  # SHA256SUMS of the final release covers every family released so far.
  ( cd "$d"; for a in $up $have; do grep -F "  $a" SHA256SUMS || true; done | sort -u > SHA256SUMS.final; mv SHA256SUMS.final SHA256SUMS.out )
  # The last PASS line of each platform in the families released now.
  passes() { for p in $list; do case " $ready " in *" $(fam_of "$p") "*)
      echo "$body" | grep -E "^- $p: PASS" | tail -1 ;; esac; done; }
  if [ $exists = 0 ]; then
    { echo "$slug $version. Same files as pre-release $tag (built from $sha)."; echo
      echo "Released:$ready"; [ -z "$pending" ] || echo "Pending:$pending"; echo; echo "Smoke tested:"; passes; } > "$d.notes"
    git tag -a "$final" "$sha" -m "$slug $version" && git push -q origin "$final"
    cp "$d/SHA256SUMS.out" "$d/SHA256SUMS.new"; mv "$d/SHA256SUMS.new" "$d/SHA256SUMS"
    ( cd "$d" && gh release create "$final" -R "$repo" --verify-tag --latest --title "$slug $version" --notes-file "$d.notes" $up SHA256SUMS )
  else
    old=$(gh release view "$final" -R "$repo" --json body -q .body)
    printf '%s\n\nAdded%s (%s). Smoke tested:\n%s\n' "$old" "$ready" "$(date '+%Y-%m-%d')" "$(passes)" > "$d.notes"
    mv "$d/SHA256SUMS.out" "$d/SHA256SUMS"
    ( cd "$d" && gh release upload "$final" -R "$repo" --clobber $up SHA256SUMS )
    gh release edit "$final" -R "$repo" --notes-file "$d.notes" >/dev/null
  fi
  rm -f "$d.notes"
  echo "released$ready as $final: https://github.com/$repo/releases/tag/$final"
  [ -z "$pending" ] || echo "still pending:$pending -- test those, then make release again" ;;
*) die release.sh "unknown step $step" ;;
esac
