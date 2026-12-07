# Homodyne -- VCV Rack 2 plugin, Kurkesmurfer standard (see mk/kurk.mk).
#
# This is the only Makefile the VCV Library build runs. `make dist` needs
# nothing but RACK_DIR; everything else lives in mk/kurk.mk and is inert
# unless one of its own targets is asked for.
RACK_DIR ?= $(HOME)/Development/Rack-SDK

# Target-free models live in dsp/.
FLAGS += -Idsp

# Rack SDK 2.6.x declares its user-defined literals as `operator"" _i8`;
# recent Apple clang warns about the space (-Wdeprecated-literal-operator).
# Not our code, so silence that warning only. -Wno-unknown-warning-option
# keeps older clang in the cross toolchain quiet; gcc ignores unknown -Wno-*.
FLAGS += -Wno-deprecated-literal-operator -Wno-unknown-warning-option

SOURCES += $(wildcard src/*.cpp)

DISTRIBUTABLES += res
DISTRIBUTABLES += $(wildcard presets)
DISTRIBUTABLES += $(wildcard LICENSE*)

include $(RACK_DIR)/plugin.mk

# Local, uncommitted path overrides (SDK locations etc.).
-include local.mk
include mk/targets.mk
include mk/kurk.mk
