
.SUFFIXES:

TARGET := InkOsR4
BUILD := build
SOURCES := source
INCLUDES := include

GAME_TITLE := InkOsR4
GAME_SUBTITLE1 := R4 Custom Operating System
GAME_SUBTITLE2 := Homebrew Game Launcher

ARCH := -march=armv5te -mtune=arm946e-s -mthumb

CFLAGS := -g -Wall -O2 -ffunction-sections -fdata-sections $(ARCH)
CFLAGS += $(INCLUDE) -DARM9
CXXFLAGS := $(CFLAGS) -fno-rtti -fno-exceptions
ASFLAGS := -g $(ARCH)

LDFLAGS = -specs=ds_arm9.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)
LIBS := -lnds9
LIBDIRS := $(LIBNDS)

include $(DEVKITARM)/ds_rules
