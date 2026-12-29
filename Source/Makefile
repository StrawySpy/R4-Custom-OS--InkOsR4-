.SUFFIXES:

include $(DEVKITARM)/ds_rules

TARGET := InkOsR4
BUILD := build

SOURCES := source
DATA := loader
INCLUDES := include build

ARCH := -march=armv5te -mtune=arm946e-s -mthumb

CFLAGS := -g -Wall -O2 -ffunction-sections -fdata-sections
CFLAGS += $(ARCH)
CFLAGS += $(INCLUDE) -DARM9

CXXFLAGS := $(CFLAGS) -fno-rtti -fno-exceptions
ASFLAGS := -g $(ARCH)

LDFLAGS = -specs=ds_arm9.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)

LIBS := -lnds9 -lfat
LIBDIRS := $(LIBNDS) $(PORTLIBS)

GAME_TITLE := InkOsR4
GAME_SUBTITLE1 := R4 Custom OS
GAME_SUBTITLE2 := Multi-console launcher

ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT := $(CURDIR)/$(TARGET)

export VPATH := $(foreach dir,$(SOURCES) $(DATA),$(CURDIR)/$(dir))

export DEPSDIR := $(CURDIR)/$(BUILD)

CFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))

BINFILES := $(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.bin)))

export OFILES := $(CFILES:.c=.o) $(addsuffix .o,$(BINFILES))

export LD := $(CC)

export INCLUDE := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
$(foreach dir,$(LIBDIRS),-I$(dir)/include) \
-I$(CURDIR)/$(BUILD)

export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

.PHONY: all clean

all: $(BUILD)

$(BUILD):
	mkdir -p $@
	$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	rm -rf $(BUILD) $(TARGET).elf $(TARGET).nds

else

DEPENDS := $(OFILES:.o=.d)

$(OUTPUT).nds: $(OUTPUT).elf

$(OUTPUT).elf: $(OFILES)

nds_loader_arm9.o: load_bin.h bootstub_bin.h

load_bin.h: load.bin.o
	@test -f $@

bootstub_bin.h: bootstub.bin.o
	@test -f $@

%.bin.o: %.bin
	@$(bin2o)

-include $(DEPENDS)

endif
