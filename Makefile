BLOCKSDS    ?= /opt/blocksds/core
BLOCKSDSEXT ?= /opt/blocksds/external

NAME          := kart-ds
GAME_TITLE    := Kart DS
GAME_SUBTITLE := Prototipo
GAME_AUTHOR   := Yo

SOURCEDIRS  := source
INCLUDEDIRS := source

$(info Carpetas: $(wildcard $(BLOCKSDS)/sys/default_makefiles/*))

DEFMK := $(firstword $(wildcard \
    $(BLOCKSDS)/sys/default_makefiles/rom_arm9only/Makefile \
    $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile \
    $(BLOCKSDS)/sys/default_makefiles/rom_combo/Makefile \
    $(BLOCKSDS)/sys/default_makefiles/rom_arm9arm7/Makefile))

include $(DEFMK)
