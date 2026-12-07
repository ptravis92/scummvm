MODULE := engines/potatohead

MODULE_OBJS = \
	actors.o \
	batting.o \
	boardgame.o \
	console.o \
	dressup.o \
	fishgame.o \
	metaengine.o \
	module.o \
	partsdata.o \
	piecontest.o \
	potatohead.o \
	potatoparts.o \
	resources.o \
	saveload.o \
	script.o \
	solodressup.o

# This module can be built as a plugin
ifeq ($(ENABLE_POTATOHEAD), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
