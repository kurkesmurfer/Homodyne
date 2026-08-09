# Homodyne VCV Rack Plugin — Kurkesmurfer

RACK_DIR ?= ../../Rack-SDK

FLAGS += -I../dsp

SOURCES += plugin.cpp
SOURCES += amp.cpp
SOURCES += bandf.cpp
SOURCES += quadosc.cpp
SOURCES += demod.cpp
SOURCES += hilbert.cpp
SOURCES += polar.cpp

DISTRIBUTABLES += res
DISTRIBUTABLES += $(wildcard LICENSE*)
DISTRIBUTABLES += $(wildcard *.md)

include $(RACK_DIR)/plugin.mk
