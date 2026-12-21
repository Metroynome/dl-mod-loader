IOP_BIN = mapscan.irx
IOP_OBJS = main.o imports.o
IOP_INCS += -I../../include
ifeq ($(STORAGE),usb)
IOP_INCS += -DDL_USB
endif
all: $(IOP_BIN)
include $(PS2SDK)/Defs.make
include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.iopglobal
