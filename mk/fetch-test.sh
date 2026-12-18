#!/bin/bash
# fetch-test.sh -- smoke test one pre-release on this machine (Kurkesmurfer standard).
# Master: Plugins/Kurkesmurfer/templates/mk/fetch-test.sh. Needs: gh (logged in), curl/unzip not needed.
#
#   fetch-test.sh <Slug> [<tag>] [--platform P] [--dir D] [--restore]
#
#   <tag>        default: the newest pre-release of kurkesmurfer/<Slug> (REPO=owner/name overrides)
#   --platform   lin-x64 win-x64 mac-x64 mac-arm64 (VCV, default: this machine), or mm nt daisy
#   --dir        mm/nt/daisy: the SD card or folder (mm/nt default: the one mounted card
#                that has metamodule-plugins/ resp. programs/plug-ins/; else current folder)
#   --restore    VCV: put back the plugin version this script backed up last time, and stop
#   --verdict    only record PASS/FAIL (e.g. after testing the card in the MetaModule later)
#
# MetaModule: puts <Slug>-v<ver>.mmplugin in metamodule-plugins/ (removing other versions
# of that plugin), the repo's test/smoke-mm.yml as kurk-smoke/<Slug>-smoke.yml, then
# ejects the card. Test on the module, then record the verdict (now or with --verdict).
#
# VCV: downloads the package for this platform, checks SHA256SUMS, backs up the installed
# version, installs, then starts Rack with the repo's test/smoke.vcv (from that same tag).
# Afterwards it asks PASS/FAIL plus a note and appends it to the pre-release notes;
# `make release` refuses until every platform has a PASS.
set -euo pipefail

die() { echo "fetch-test: $*" >&2; exit 1; }
command -v gh >/dev/null || die "GitHub CLI (gh) not found: brew install gh, then gh auth login"

slug="" tag="" platform="" dir="" restore=0 verdict_only=0
while [ $# -gt 0 ]; do
  case "$1" in
    --platform) platform="$2"; shift 2 ;;
    --dir) dir="$2"; shift 2 ;;
    --restore) restore=1; shift ;;
    --verdict) verdict_only=1; shift ;;
    -h|--help) sed -n '2,25p' "$0"; exit 0 ;;
    *) if [ -z "$slug" ]; then slug="$1"; elif [ -z "$tag" ]; then tag="$1"; else die "unexpected: $1"; fi; shift ;;
  esac
done
[ -n "$slug" ] || die "usage: fetch-test.sh <Slug> [<tag>] [--platform P] [--dir D] [--restore]"
repo="${REPO:-kurkesmurfer/$slug}"

# ---- this machine ------------------------------------------------------------
os=$(uname -s); cpu=$(uname -m)
case "$os" in
  Darwin) host=mac-$([ "$cpu" = arm64 ] && echo arm64 || echo x64)
          # Rosetta: an Intel Rack on Apple silicon still wants mac-x64; use --platform.
          user_dir="$HOME/Library/Application Support/Rack2" ;;
  Linux)  host=lin-x64
          user_dir="$HOME/.local/share/Rack2"; [ -d "$user_dir" ] || user_dir="$HOME/.Rack2" ;;
  MINGW*|MSYS*|CYGWIN*) host=win-x64
          user_dir="$(cygpath -u "${LOCALAPPDATA:-$USERPROFILE/AppData/Local}")/Rack2" ;;
  *) die "unknown system $os" ;;
esac
platform="${platform:-$host}"

rack_exe() {
  [ -n "${RACK_EXE:-}" ] && { echo "$RACK_EXE"; return; }
  local c
  for c in "/Applications/VCV Rack 2 Pro.app/Contents/MacOS/Rack" \
           "/Applications/VCV Rack 2 Free.app/Contents/MacOS/Rack" \
           "$HOME/Rack2Pro/Rack" "$HOME/Rack2Free/Rack" \
           "${RACK_SYSTEM_DIR:-/nonexistent}/Rack" \
           "$HOME/.local/share/VCV/Rack2Pro/Rack" "$HOME/.local/share/VCV/Rack2Free/Rack" \
           /opt/VCV/Rack2Pro/Rack /opt/VCV/Rack2Free/Rack /usr/share/VCV/Rack2Pro/Rack \
           /opt/Rack2Pro/Rack /opt/Rack2Free/Rack \
           /c/Program\ Files/VCV/Rack2*/Rack.exe; do
    [ -x "$c" ] && { echo "$c"; return; }
  done
  command -v Rack 2>/dev/null && return
  return 1
}

plugdir="$user_dir/plugins-$platform"; [ -d "$plugdir" ] || plugdir="$user_dir/plugins"
backup="$user_dir/kurk-backup/$platform"

if [ "$restore" = 1 ]; then
  [ -d "$backup/$slug" ] || ls "$backup/$slug"-*.vcvplugin >/dev/null 2>&1 || die "no backup of $slug in $backup"
  rm -rf "$plugdir/$slug" "$plugdir/$slug"-*.vcvplugin
  cp -R "$backup/$slug"* "$plugdir/"
  echo "restored $slug from $backup -- restart Rack"; exit 0
fi

# ---- which pre-release --------------------------------------------------------
if [ -z "$tag" ]; then
  tag=$(gh release list -R "$repo" --limit 30 --json tagName,isPrerelease \
        -q '[.[] | select(.isPrerelease)][0].tagName')
  [ -n "$tag" ] || die "no pre-release in $repo"
fi
echo "== $repo $tag on $platform"

work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
if [ "$verdict_only" = 0 ]; then
case "$platform" in
  lin-x64|win-x64|mac-x64|mac-arm64) pat="*-$platform.vcvplugin" ;;
  mm) pat="*.mmplugin" ;;
  nt) pat="*.o" ;;
  daisy) pat="*daisy*.bin" ;;
  *) die "unknown platform $platform" ;;
esac
gh release download "$tag" -R "$repo" -D "$work" -p "$pat" -p SHA256SUMS
( cd "$work"
  if command -v sha256sum >/dev/null; then sha256sum --ignore-missing -c SHA256SUMS
  else grep -F "$(ls | grep -v SHA256SUMS)" SHA256SUMS | shasum -a 256 -c -; fi ) \
  || die "checksum mismatch -- not installed"
files=$(cd "$work" && ls | grep -v '^SHA256SUMS$')

# ---- install / place ------------------------------------------------------------
case "$platform" in
  mm|nt)
    sub=$([ "$platform" = mm ] && echo metamodule-plugins || echo programs/plug-ins)
    if [ -z "$dir" ]; then
      cards=""
      for v in /Volumes/* /media/"$USER"/* /run/media/"$USER"/*; do
        [ -d "$v/$sub" ] && cards="$cards$v
"; done
      n=$(printf '%s' "$cards" | grep -c . || true)
      [ "$n" = 1 ] || die "found $n mounted cards with $sub/ -- insert the card or give --dir"
      dir=$(printf '%s' "$cards" | head -1)
    fi
    dst="$dir/$sub"; mkdir -p "$dst"
    for f in $files; do
      if [ "$platform" = mm ]; then rm -f "$dst/$slug.mmplugin" "$dst/$slug"-v[0-9]*.mmplugin; fi
      cp "$work/$f" "$dst/"; echo "placed $dst/$f"
    done
    if [ "$platform" = mm ]; then
      if gh api "repos/$repo/contents/test/smoke-mm.yml?ref=$tag" -H "Accept: application/vnd.github.raw" > "$work/smoke-mm.yml" 2>/dev/null; then
        mkdir -p "$dir/kurk-smoke"; cp "$work/smoke-mm.yml" "$dir/kurk-smoke/$slug-smoke.yml"
        echo "placed $dir/kurk-smoke/$slug-smoke.yml"
      else echo "note: no test/smoke-mm.yml in $repo at $tag -- load a patch by hand"; fi
    fi
    sync
    case "$(uname -s)" in
      Darwin) diskutil eject "$dir" >/dev/null && echo "card ejected" || echo "eject the card yourself" ;;
      *) echo "unmount the card before removing it" ;;
    esac
    echo "Now test on the module. Record the result here, or later with: fetch-test.sh $slug $tag --platform $platform --verdict" ;;
  daisy)
    dir=${dir:-.}; mkdir -p "$dir"; for f in $files; do cp "$work/$f" "$dir/"; echo "placed $dir/$f"; done
    echo "Flash it (Daisy web programmer or dfu-util)." ;;
  *)
    [ "$platform" = "$host" ] || die "$platform package can't run on this $host machine"
    [ -d "$plugdir" ] || die "Rack plugin folder not found: $plugdir (start Rack once)"
    mkdir -p "$backup"
    newver=$(echo "$files" | sed -E "s/^$slug-(.*)-$platform\.vcvplugin$/\1/")
    curver=$( { grep -o '"version": *"[^"]*"' "$plugdir/$slug/plugin.json" 2>/dev/null || true; } | head -1 | sed -E 's/.*"([^"]*)"$/\1/')
    ls "$plugdir/$slug-$newver-$platform.vcvplugin" >/dev/null 2>&1 && curver=$newver
    # Back up what was there before testing; a re-test of the same version keeps that backup.
    if [ "$curver" != "$newver" ] && { [ -d "$plugdir/$slug" ] || ls "$plugdir/$slug"-*.vcvplugin >/dev/null 2>&1; }; then
      rm -rf "$backup/$slug" "$backup/$slug"-*.vcvplugin
      cp -R "$plugdir/$slug"* "$backup/" 2>/dev/null || true
      echo "backed up the installed $slug to $backup (fetch-test.sh $slug --restore)"
    fi
    rm -rf "$plugdir/$slug" "$plugdir/$slug"-*.vcvplugin
    for f in $files; do cp "$work/$f" "$plugdir/"; done
    echo "installed $files"
    patch="$work/smoke.vcv"
    if gh api "repos/$repo/contents/test/smoke.vcv?ref=$tag" -H "Accept: application/vnd.github.raw" > "$patch" 2>/dev/null; then
      cp "$patch" "$user_dir/kurk-smoke-$slug.vcv"; patch="$user_dir/kurk-smoke-$slug.vcv"
    else
      echo "note: no test/smoke.vcv in $repo at $tag -- Rack starts with its last patch"; patch=""
    fi
    if exe=$(rack_exe); then
      echo "starting Rack (quit Rack when done) ..."
      if [ "$host" = win-x64 ] && [ -n "$patch" ]; then patch=$(cygpath -w "$patch"); fi
      "$exe" ${patch:+"$patch"} >/dev/null 2>&1 || true
    else
      echo "Rack not found (set RACK_EXE). Start it yourself${patch:+ and open $patch}, then come back here."
      read -r -p "press Enter when done " _
    fi ;;
esac

fi

# ---- verdict ------------------------------------------------------------------------
while :; do read -r -p "smoke test $platform: [p]ass, [f]ail or [s]kip? " v; case "$v" in p|f|s) break;; esac; done
[ "$v" = s ] && { echo "nothing recorded"; exit 0; }
read -r -p "note (optional): " note
verdict=$([ "$v" = p ] && echo PASS || echo FAIL)
line="- $platform: $verdict ($(date '+%Y-%m-%d %H:%M'))${note:+ $note}"
body=$(gh release view "$tag" -R "$repo" --json body -q .body)
printf '%s\n%s\n' "$body" "$line" > "$work/notes.md"
gh release edit "$tag" -R "$repo" --notes-file "$work/notes.md" >/dev/null
echo "recorded in $tag: $line"
