#!/usr/bin/env bash
# mk/adopt-panels.sh -- adopt PanelGenerator emits into a Kurkesmurfer plugin.
# Part of the shared standard (master copy in Plugins/Kurkesmurfer/templates).
#
# usage: adopt-panels.sh [emit|one <doc.panelgen>|check] [panelgen-dir]
#   emit (default): adopt every wired module panel (Panels/<M>.panelgen for
#       which src/<M>.cpp or src/<M>.hpp includes "<M>_panel.hpp"), plus its
#       <M>_Light.panelgen if present. Unwired panels never touch res/.
#   one <doc>: adopt a single document (used by mk/kurk.mk to re-emit only
#       panels whose .panelgen is newer than the adopted header).
#   check: list modules that have no Panels/<M>.panelgen source.
#
# Adopting = emit into build/panels/<doc>, copy the SVGs into res/ and
# <Module>_panel.hpp into src/, rebinding setPanel to createThemedPanel when
# a light variant exists.
#
# PANEL_THEME (env, default "both") is passed to PanelGenerator's THEME.
set -euo pipefail

MODE="${1:-emit}"
HERE="$(cd "$(dirname "$0")/.." && pwd)"
THEME="${PANEL_THEME:-both}"

if [ "$MODE" = one ]; then
    DOC_ARG="${2:?usage: adopt-panels.sh one <doc.panelgen> [panelgen-dir]}"
    PG_DIR="${3:-$HOME/Development/PanelGenerator}"
else
    PG_DIR="${2:-$HOME/Development/PanelGenerator}"
fi

modules(){
    for doc in "$HERE"/Panels/*.panelgen; do
        [ -e "$doc" ] || continue
        m=$(basename "$doc" .panelgen)
        case $m in *_Light) continue;; esac
        [ -f "$HERE/src/$m.cpp" ] || continue
        grep -qs "\"${m}_panel.hpp\"" "$HERE/src/$m.cpp" "$HERE/src/$m.hpp" && echo "$m"
    done
}

check(){
    rc=0
    for src in "$HERE"/src/*.cpp; do
        m=$(basename "$src" .cpp)
        [ "$m" = plugin ] && continue
        if [ -f "$HERE/Panels/$m.panelgen" ]; then
            echo "ok       Panels/$m.panelgen"
        else
            echo "MISSING  Panels/$m.panelgen"; rc=1
        fi
    done
    exit $rc
}

adopt_one(){
    doc="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
    name=$(basename "$doc" .panelgen)
    stem=$name
    case $name in *_Light) stem=${name%_Light};; esac
    out="$HERE/build/panels/$name"
    rm -rf "$out"
    ( cd "$PG_DIR" && make emit DOC="$doc" OUT="$out" THEME="$THEME" ) >/dev/null
    # documents awaiting a proper module name still emit as MyModule
    if [ -f "$out/res/MyModule.svg" ]; then
        cp "$out/res/MyModule.svg" "$out/res/$stem.svg"
        [ -f "$out/res/MyModule-light.svg" ] && cp "$out/res/MyModule-light.svg" "$out/res/$stem-light.svg"
        [ -f "$out/MyModule_panel.hpp" ] && sed "s|MyModule|$stem|g" "$out/MyModule_panel.hpp" > "$out/${stem}_panel.hpp"
    fi
    [ -f "$out/res/$stem.svg" ] || { echo "adopt: $name emitted no res/$stem.svg" >&2; exit 1; }
    if [ "$name" = "$stem" ]; then
        cp "$out/res/$stem.svg" "$HERE/res/$stem.svg"
        if [ -f "$out/res/$stem-light.svg" ]; then
            cp "$out/res/$stem-light.svg" "$HERE/res/$stem-light.svg"
        fi
        [ -f "$out/${stem}_panel.hpp" ] || { echo "adopt: $name emitted no ${stem}_panel.hpp" >&2; exit 1; }
        # The emitter's MetaModule note has "res/*.svg" inside a /* */ block,
        # which clang reports as -Wcomment; neutralise it here.
        sed -e 's|res/\*\.svg|res/<name>.svg|g' -e 's|assets/\*\.png|assets/<name>.png|g' \
            "$out/${stem}_panel.hpp" > "$HERE/src/${stem}_panel.hpp"
        rebind "$HERE/src/${stem}_panel.hpp"
        # The widget library: <Plugin>Widgets.hpp is generated (always
        # copied); <Plugin>WidgetBase.hpp is the author's (copied only once).
        for f in "$out"/*Widgets.hpp; do
            if [ -e "$f" ]; then cp "$f" "$HERE/src/"; fi
        done
        for f in "$out"/*WidgetBase.hpp; do
            if [ -e "$f" ] && [ ! -e "$HERE/src/$(basename "$f")" ]; then cp "$f" "$HERE/src/"; fi
        done
    else
        # light-variant document: its faceplate goes into the light slot
        cp "$out/res/$stem.svg" "$HERE/res/$stem-light.svg"
    fi
    echo "adopted  $name  (stem=$stem, theme=$THEME)"
}

# Rebind a generated setPanel(createPanel(...)) line to the themed pair when a
# light sibling exists on disk.
rebind(){
    python3 - "$HERE" "$1" <<'PY'
import sys, pathlib, re
root, hpp = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
s = hpp.read_text()
m = re.search(r'res/(\w+)\.svg', s)
if m:
    name = m.group(1)
    if (root / 'res' / f'{name}-light.svg').exists():
        pat = re.compile(
            r'widget->setPanel\(createPanel\(asset::plugin\(pluginInstance, "res/%s\.svg"\)\)\);' % name)
        repl = ('widget->setPanel(createThemedPanel(asset::plugin(pluginInstance, "res/%s-light.svg"),\n'
                '                                   asset::plugin(pluginInstance, "res/%s.svg")));' % (name, name))
        if pat.search(s):
            hpp.write_text(pat.sub(repl, s))
            print('rebound  ', name)
PY
}

emit(){
    for m in $(modules); do
        adopt_one "$HERE/Panels/$m.panelgen"
        [ -f "$HERE/Panels/${m}_Light.panelgen" ] && adopt_one "$HERE/Panels/${m}_Light.panelgen"
    done
    echo "make dist install when panels were adopted"
}

case "$MODE" in
    check) check ;;
    one)   adopt_one "$DOC_ARG"
           stem=$(basename "$DOC_ARG" .panelgen)
           [ -f "$HERE/Panels/${stem}_Light.panelgen" ] && adopt_one "$HERE/Panels/${stem}_Light.panelgen"
           true ;;
    *)     emit ;;
esac
