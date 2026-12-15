# DS3/DS4 USB driver (IOP module) - taken from Open PS2 Loader (modules/ds34usb)
IOP_BIN = ds34usb.irx
IOP_OBJS = ds34usb.o smsutils.o imports.o

IOP_INCS += -I.

include $(PS2SDK)/Defs.make

all: $(IOP_BIN)

clean:
	rm -r -f $(IOP_BIN) $(IOP_OBJS) $(IOP_OBJS_DIR) $(IOP_BIN_DIR) $(IOP_LIB_DIR)

rebuild: clean all

include $(PS2SDK)/samples/Makefile.iopglobal
