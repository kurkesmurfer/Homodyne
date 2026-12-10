# mk/kurk.mk -- shared build block of the Kurkesmurfer plugin standard.
#
# Master copy: Plugins/Kurkesmurfer/templates/mk/kurk.mk. Vendored into every
# plugin repo as mk/kurk.mk and never edited there; replace it with a newer
# copy instead. Included by the root Makefile AFTER $(RACK_DIR)/plugin.mk, so
# SLUG, VERSION, ARCH_NAME and the ARCH_* flags are known here.
#
# Contract (keeps the VCV Library build safe):
#   - never redefines all, dist, install or clean from plugin.mk (it may add
#     prerequisites to clean);
#   - touches no SDK at parse time; a missing SDK is reported by the recipe
#     that needs it, naming the variable to set;
#   - writes only to build/, test/, the target folders and Rack's plugin
#     folder (install targets).
KURK_MK_VERSION := 1.1.0

# ---- Locations (override in local.mk or the environment) --------------------
TOOLCHAIN_DIR      ?= $(HOME)/Development/rack-plugin-toolchain
TOOLCHAIN_IMAGE    ?= rack-plugin-toolchain:19
METAMODULE_SDK_DIR ?= $(HOME)/Development/metamodule-plugin-sdk
TOOLCHAIN_BASE_DIR ?= /Applications/ArmGNUToolchain/12.3.rel1/arm-none-eabi/bin
LIBDAISY_DIR       ?= $(HOME)/Development/Daisy/libDaisy
DAISYSP_DIR        ?= $(HOME)/Development/Daisy/DaisySP
NT_API_PATH        ?= $(HOME)/Development/distingNT_API
PICO_SDK_PATH      ?= $(HOME)/Development/pico-sdk
PANELGEN_DIR       ?= $(HOME)/Development/PanelGenerator
# Mirror of a MetaModule SD card: the latest .mmplugin of every plugin (make mm).
MM_SDCARD_DIR      ?= $(abspath $(CURDIR)/../mm-sdcard)

JOBS          ?= 4
RACK_USER_DIR ?= $(HOME)/Library/Application Support/Rack2
RACK_ARCH     ?= mac-arm64
MM_THEME      ?= light
PANEL_THEME   ?= both
export PANEL_THEME

KURK_TARGETS     ?= vcv
MM_MODULES       ?=
MM_CMAKE_FLAGS   ?=
MM_ASSETS_CMD    ?=
DAISY_FLASH_GOAL ?= program-dfu

# $(call kurk-need,VAR): fail with a clear message when $(VAR) does not exist.
kurk-need = @test -e "$($(1))" || { echo "$(1) not found: $($(1)) -- set it in local.mk or the environment" >&2; exit 1; }

.PHONY: prerelease release smoke smoke-restore
.PHONY: kurk-info sdk-versions test test-clean reinstall \
        cross toolchain toolchain-batch try-cross rack-check \
        panels panels-sync panels-check \
        mm mm-assets mm-manifest mm-clean mm-sdcard daisy daisy-flash nt targets

# ---- Info -------------------------------------------------------------------
kurk-info:
	@echo "slug      $(SLUG)"
	@echo "version   $(VERSION)"
	@echo "targets   $(KURK_TARGETS)"
	@echo "kurk.mk   $(KURK_MK_VERSION)"

sdk-versions:
	@for v in RACK_DIR TOOLCHAIN_DIR METAMODULE_SDK_DIR LIBDAISY_DIR DAISYSP_DIR NT_API_PATH PICO_SDK_PATH PANELGEN_DIR; do \
	  case $$v in \
	    RACK_DIR) d="$(RACK_DIR)";; TOOLCHAIN_DIR) d="$(TOOLCHAIN_DIR)";; \
	    METAMODULE_SDK_DIR) d="$(METAMODULE_SDK_DIR)";; LIBDAISY_DIR) d="$(LIBDAISY_DIR)";; \
	    DAISYSP_DIR) d="$(DAISYSP_DIR)";; NT_API_PATH) d="$(NT_API_PATH)";; \
	    PICO_SDK_PATH) d="$(PICO_SDK_PATH)";; PANELGEN_DIR) d="$(PANELGEN_DIR)";; esac; \
	  if [ -d "$$d/.git" ]; then r=$$(git -C "$$d" describe --always --tags 2>/dev/null); \
	  elif [ -d "$$d" ]; then r="present (no git)"; else r="missing"; fi; \
	  printf "%-19s %s  %s\n" "$$v" "$$r" "$$d"; done
	@printf "%-19s %s\n" "arm-none-eabi-gcc" "$$("$(TOOLCHAIN_BASE_DIR)/arm-none-eabi-gcc" -dumpversion 2>/dev/null || echo missing)"

# ---- Host tests (test/Makefile provides `test` and `clean`) ------------------
test:
	@if [ -f test/Makefile ]; then $(MAKE) -C test test; else echo "test: no test/Makefile"; fi

test-clean:
	@test -f test/Makefile && $(MAKE) -C test clean || true

clean: test-clean

# ---- Native install ---------------------------------------------------------
# Rack prefers an unpacked plugin folder over the .vcvplugin archive, so a stale
# folder shadows updates; remove it first.
reinstall: dist
	rm -rf "$(RACK_USER_DIR)/plugins-$(RACK_ARCH)/$(SLUG)"
	$(MAKE) --no-print-directory install

# macOS: the SDK builds with -mmacosx-version-min=10.9; current Xcode libc++
# needs 11.0 and warns in every translation unit. EXTRA_* come after the SDK's
# own flags, so this one wins. arm64 is 11.0+ anyway.
ifdef ARCH_MAC
EXTRA_FLAGS   += -mmacosx-version-min=11.0
EXTRA_LDFLAGS += -mmacosx-version-min=11.0
endif

# ---- Cross build (rack-plugin-toolchain, Docker) -----------------------------
#   make cross        host tests, all four platforms, then restore the native
#                     build (the toolchain cleans the tree through the mount)
#   make try-cross    put the toolchain's $(RACK_ARCH) package into Rack
#   make rack-check   what Rack extracted, its signature, what Rack logged
# Panels are not re-emitted in the container: the committed src/*_panel.hpp
# and res/*.svg are used, so run a native make first after editing panels.
cross: test toolchain-batch
	$(MAKE) install

toolchain:
	$(call kurk-need,TOOLCHAIN_DIR)
	@command -v docker >/dev/null || { echo "Docker is required by the VCV toolchain" >&2; exit 1; }
	cd "$(TOOLCHAIN_DIR)" && $(MAKE) -j$(JOBS) docker-plugin-build PLUGIN_DIR="$(CURDIR)" MAKE=make

# Same as toolchain, without --interactive --tty, for scripts and the runner.
toolchain-batch:
	$(call kurk-need,TOOLCHAIN_DIR)
	@command -v docker >/dev/null || { echo "Docker is required by the VCV toolchain" >&2; exit 1; }
	mkdir -p "$(TOOLCHAIN_DIR)/plugin-build"
	docker run --rm \
		--volume="$(CURDIR)":/home/build/plugin-src \
		--volume="$(TOOLCHAIN_DIR)/plugin-build":/home/build/rack-plugin-toolchain/plugin-build \
		--volume="$(TOOLCHAIN_DIR)/Rack-SDK-mac-x64":/home/build/rack-plugin-toolchain/Rack-SDK-mac-x64 \
		--volume="$(TOOLCHAIN_DIR)/Rack-SDK-mac-arm64":/home/build/rack-plugin-toolchain/Rack-SDK-mac-arm64 \
		--volume="$(TOOLCHAIN_DIR)/Rack-SDK-win-x64":/home/build/rack-plugin-toolchain/Rack-SDK-win-x64 \
		--volume="$(TOOLCHAIN_DIR)/Rack-SDK-lin-x64":/home/build/rack-plugin-toolchain/Rack-SDK-lin-x64 \
		--env PLUGIN_DIR=/home/build/plugin-src \
		$(TOOLCHAIN_IMAGE) /bin/bash -c "make -j$(JOBS) plugin-build MAKE=make"
	@ls -l "$(TOOLCHAIN_DIR)"/plugin-build/$(SLUG)-$(VERSION)-*.vcvplugin

try-cross:
	@pkg=$$(ls -t "$(TOOLCHAIN_DIR)"/plugin-build/$(SLUG)-*-$(RACK_ARCH).vcvplugin 2>/dev/null | head -1); \
	test -n "$$pkg" || { echo "no $(RACK_ARCH) package in $(TOOLCHAIN_DIR)/plugin-build -- run make toolchain-batch" >&2; exit 1; }; \
	dst="$(RACK_USER_DIR)/plugins-$(RACK_ARCH)"; \
	test -d "$$dst" || { echo "Rack plugin folder not found: $$dst" >&2; exit 1; }; \
	rm -rf "$$dst/$(SLUG)" "$$dst/$(SLUG)"-*.vcvplugin; \
	cp "$$pkg" "$$dst/"; \
	echo "installed $$(basename $$pkg) -- (re)start Rack, then: make rack-check"

rack-check:
	@lib="$(RACK_USER_DIR)/plugins-$(RACK_ARCH)/$(SLUG)/plugin.dylib"; \
	test -f "$$lib" || { echo "not extracted yet -- start Rack first"; exit 1; }; \
	ls -l "$$lib"; codesign -dv "$$lib" 2>&1 | grep -E "^(Signature|CodeDirectory)"; \
	codesign --verify "$$lib" 2>/dev/null && echo "signature: valid" || echo "signature: INVALID (macOS will refuse to load it)"; \
	grep -i "$(SLUG)" "$(RACK_USER_DIR)/log.txt" 2>/dev/null | tail -5

# ---- Panels (PanelGenerator) -------------------------------------------------
# Panels/<M>.panelgen (+ optional <M>_Light.panelgen) -> src/<M>_panel.hpp and
# res/<M>.svg (+ res/<M>-light.svg). A module takes part only once it is wired
# to its generated header: Panels/<M>.panelgen exists AND src/<M>.cpp (or
# src/<M>.hpp) includes "<M>_panel.hpp". A .panelgen that is still being drawn
# never overwrites hand-made artwork. Every native build re-emits the wired
# panels whose .panelgen is newer than their header; only where PanelGenerator
# exists (never in the toolchain container). Force with PANELS_AUTO=1 / =.
#   make panels-sync   out-of-date panels only (what the build does)
#   make panels        re-emit every panel
#   make panels-check  list modules without a .panelgen source
PANEL_CANDIDATES := $(filter $(basename $(notdir $(wildcard Panels/*.panelgen))), \
                             $(basename $(notdir $(wildcard src/*.cpp))))
PANEL_MODULES := $(foreach m,$(PANEL_CANDIDATES),$(if $(shell grep -ls '"$(m)_panel.hpp"' src/$(m).cpp src/$(m).hpp),$(m)))
PANEL_HPPS    := $(PANEL_MODULES:%=src/%_panel.hpp)
PANELS_AUTO   ?= $(if $(wildcard $(PANELGEN_DIR)/Makefile),1,)

ifneq ($(PANELS_AUTO),)
.SECONDEXPANSION:
$(PANEL_HPPS): src/%_panel.hpp: Panels/%.panelgen $$(wildcard Panels/$$*_Light.panelgen)
	bash mk/adopt-panels.sh one $< "$(PANELGEN_DIR)"
	@touch $@

# Objects depend on their generated header (no recipe: compile.mk supplies it).
$(PANEL_MODULES:%=build/src/%.cpp.o): build/src/%.cpp.o: src/%_panel.hpp
endif

panels-sync: $(PANEL_HPPS)

panels:
	$(call kurk-need,PANELGEN_DIR)
	bash mk/adopt-panels.sh emit "$(PANELGEN_DIR)"

panels-check:
	bash mk/adopt-panels.sh check "$(PANELGEN_DIR)"

# ---- MetaModule --------------------------------------------------------------
# metamodule/plugin.json is generated from the root plugin.json (MM_MODULES =
# subset, empty = all); the version is always the root version.
mm-manifest:
	python3 mk/mm-manifest.py plugin.json metamodule/plugin.json $(MM_MODULES)

mm-assets:
	$(if $(MM_ASSETS_CMD),METAMODULE_SDK_DIR="$(METAMODULE_SDK_DIR)" $(MM_ASSETS_CMD),@echo "mm-assets: no MM_ASSETS_CMD set, using committed assets")

mm: mm-manifest mm-assets
	$(call kurk-need,METAMODULE_SDK_DIR)
	$(call kurk-need,TOOLCHAIN_BASE_DIR)
	cmake --fresh -S metamodule -B metamodule/build -G Ninja \
		-DMETAMODULE_SDK_DIR="$(METAMODULE_SDK_DIR)" \
		-DTOOLCHAIN_BASE_DIR="$(TOOLCHAIN_BASE_DIR)" \
		$(MM_CMAKE_FLAGS)
	cmake --build metamodule/build
	@# The firmware reads the version from the file name (<Name>-v<version>.mmplugin):
	@# it shows it in the plugin list and orders several versions by it.
	@out=metamodule/metamodule-plugins; \
	if [ -f "$$out/$(SLUG).mmplugin" ]; then mv -f "$$out/$(SLUG).mmplugin" "$$out/$(SLUG)-v$(VERSION).mmplugin"; fi; \
	ls -l "$$out/$(SLUG)-v$(VERSION).mmplugin"
	$(MAKE) --no-print-directory mm-sdcard

# Copy the latest package to $(MM_SDCARD_DIR)/metamodule-plugins, replacing any
# other version of this plugin there (only the newest one per plugin is kept).
mm-sdcard:
	@pkg=metamodule/metamodule-plugins/$(SLUG)-v$(VERSION).mmplugin; \
	test -f "$$pkg" || { echo "no $$pkg -- run make mm" >&2; exit 1; }; \
	dst="$(MM_SDCARD_DIR)/metamodule-plugins"; mkdir -p "$$dst"; \
	rm -f "$$dst/$(SLUG).mmplugin" "$$dst/$(SLUG)"-v[0-9]*.mmplugin; \
	cp "$$pkg" "$$dst/"; \
	echo "mm-sdcard: $$dst/$(SLUG)-v$(VERSION).mmplugin"

mm-clean:
	rm -rf metamodule/build metamodule/metamodule-plugins

# ---- Daisy -------------------------------------------------------------------
daisy:
	$(call kurk-need,LIBDAISY_DIR)
	$(call kurk-need,DAISYSP_DIR)
	PATH="$(TOOLCHAIN_BASE_DIR):$$PATH" $(MAKE) -C daisy \
		LIBDAISY_DIR="$(LIBDAISY_DIR)" DAISYSP_DIR="$(DAISYSP_DIR)"

daisy-flash: daisy
	PATH="$(TOOLCHAIN_BASE_DIR):$$PATH" $(MAKE) -C daisy $(DAISY_FLASH_GOAL) \
		LIBDAISY_DIR="$(LIBDAISY_DIR)" DAISYSP_DIR="$(DAISYSP_DIR)"

# ---- Disting NT ----------------------------------------------------------------
nt:
	$(call kurk-need,NT_API_PATH)
	PATH="$(TOOLCHAIN_BASE_DIR):$$PATH" $(MAKE) -C distingnt NT_API_PATH="$(NT_API_PATH)"

# ---- Everything this repo supports -----------------------------------------------
targets: dist $(filter mm daisy nt,$(KURK_TARGETS))

# ---- Pre-release, smoke test, release (GitHub) -------------------------------------
# make prerelease [RC=n]  tag v$(VERSION)-rc<next> on the pushed HEAD. With
#                         .github/workflows/kurk-build.yml, GitHub builds every
#                         target and creates the pre-release; without it (private
#                         repos) everything is built here and uploaded with gh.
# make smoke [TAG=..]     on any machine: fetch this platform's package, install,
#                         start Rack with test/smoke.vcv, record PASS/FAIL.
#                         Same as mk/fetch-test.sh $(SLUG) (works without a checkout).
# make release [RC=n] [FAMILY=vcv|mm|nt|daisy]
#                         only you decide. Per family: VCV goes out when its four
#                         platforms have a PASS on that rc, MM/NT/Daisy each on
#                         their own PASS; pending families are added to the same
#                         release v$(VERSION) later (run make release again).
#                         Asks you to type the version; publishes the SAME files.
#                         All families of one version come from one rc.
# SMOKE_PLATFORMS = every platform Peet tests on: Apple silicon Mac, Intel Mac
# (2019 MBP), Linux (2015 MBP), Windows (VM / Boot Camp, Git Bash + gh).
# Override in mk/targets.mk if a plugin needs otherwise.
SMOKE_PLATFORMS ?= $(if $(filter vcv,$(KURK_TARGETS)),lin-x64 win-x64 mac-x64 mac-arm64) $(filter mm nt daisy,$(KURK_TARGETS))

prerelease:
	TOOLCHAIN_DIR="$(TOOLCHAIN_DIR)" bash mk/release.sh prerelease "$(SLUG)" "$(VERSION)" "$(KURK_TARGETS)" $(RC)

release:
	bash mk/release.sh release "$(SLUG)" "$(VERSION)" "$(SMOKE_PLATFORMS)" $(RC)

smoke:
	bash mk/fetch-test.sh "$(SLUG)" $(TAG)

smoke-restore:
	bash mk/fetch-test.sh "$(SLUG)" --restore
