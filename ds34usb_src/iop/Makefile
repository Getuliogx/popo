# Standalone build of ds34usb.irx for GSM-DS3USB
IOP_BIN  = ds34usb.irx
IOP_OBJS = ds34usb.o smsutils.o imports.o

IOP_CFLAGS += -Wall
IOP_INCS   += -I.

# Modern PS2SDK's Makefile.iopglobal defines no default goal and no "clean",
# so they must be declared here, BEFORE the includes (first rule = default goal).
all: $(IOP_BIN)

clean:
	rm -rf $(IOP_OBJS_DIR) $(IOP_BIN) $(IOP_BIN_ELF) $(IOP_BIN_STRIPPED_ELF)

rebuild: clean all

include $(PS2SDK)/Defs.make
include $(PS2SDK)/samples/Makefile.iopglobal
