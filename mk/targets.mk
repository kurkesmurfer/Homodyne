# mk/targets.mk -- the per-repo part of the Kurkesmurfer standard.
# Everything shared is in mk/kurk.mk; never edit that file in a plugin repo.

# Targets this plugin supports, in build order: vcv mm daisy nt (rp2040 later).
KURK_TARGETS := vcv mm

# --- MetaModule ----------------------------------------------------------------
# All six modules; metamodule/plugin.json is generated from the root manifest.
# MM_MODULES :=
# The committed metamodule/assets are used as they are. To re-bake them after a
# panel change (needs cairosvg + Pillow, and the cairo library):
#   make mm MM_ASSETS_CMD='python3 metamodule/scripts/build_panels.py'
