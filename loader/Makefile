# Loader sub-ELF for GSM (modern PS2SDK compatible)

EE_BIN  = loader.elf
EE_OBJS = loader.o

EE_INCS := -I$(PS2SDK)/sbv/include -I$(PS2SDK)/ee/include -I$(PS2SDK)/common/include -I.

# Keep flags minimal; Makefile.pref already sets the correct EE toolchain flags
EE_CFLAGS  := -D_EE -DNEWLIB_PORT_AWARE -O2 -G0 -Wall $(EE_INCS)
EE_LDFLAGS := -L$(PS2SDK)/sbv/lib -L$(PS2SDK)/ee/lib

LOADADDR  = 0x90000
STACKADDR = 0xA8000
STACKSIZE = 0x04000

ifeq ($(DEBUG),1)
LOADADDR  = 0x1700000
STACKADDR = 0x1720000
STACKSIZE = 0x08000
EE_LIBS  += -ldebug
endif

EE_LDFLAGS += -Wl,-Ttext -Wl,$(LOADADDR) -Wl,--defsym -Wl,_stack_size=$(STACKSIZE) -Wl,--defsym -Wl,_stack=$(STACKADDR) -s

EE_LIBS += -lfileXio -lpatches -lkernel

all: $(EE_BIN)

clean:
	rm -f *.o *.a *.s *.elf

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
