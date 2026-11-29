BLOCKSDS    ?= /opt/blocksds/core
BLOCKSDSEXT ?= /opt/blocksds/external

NAME          := kart-ds
GAME_TITLE    := Kart DS
GAME_SUBTITLE := Prototipo
GAME_AUTHOR   := Yo

SOURCEDIRS  := source
INCLUDEDIRS := source

include $(BLOCKSDS)/sys/default_makefiles/rom_arm9_only/Makefile
