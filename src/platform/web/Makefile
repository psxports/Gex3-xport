PROJECT_ROOT := $(abspath ../../..)
SHORT_NAME := G3
FULL_NAME := Gex 3
CONFIG ?= Release
APP_SOURCES := $(wildcard $(PROJECT_ROOT)/src/*.c) $(wildcard $(PROJECT_ROOT)/src/*.cpp)
APP_DEFINES := -DWND_TITLE='"Gex 3 (xport)"' -DWND_WIDTH=960 -DWND_HEIGHT=720 -DFIELD_RATE=60
WEB_EXCLUDE_FILES := DATA/AKUJI/* DATA/WARZONE/*

include ../../../../xport/src/platform/web/Makefile
