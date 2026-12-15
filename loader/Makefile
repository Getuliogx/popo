# Loader sub-ELF for GSM (modern PS2SDK compatible)

EE_BIN  = loader.elf
EE_OBJS = loader.o

EE_INCS := -I$(PS2SDK)/sbv/include -I$(PS2SDK)/ee/include -I$(PS2SDK)/common/include -I. -I..

# Keep flags minimal; Makefile.pref already sets the correct EE toolchain flags
EE_CFLAGS  := -D_EE -DNEWLIB_PORT_AWARE -O2 -G0 -Wall $(EE_INCS)
ifeq ($(DEBUG_STAGES),1)
EE_CFLAGS  += -DGSM_DEBUG_STAGES
endif
EE_LDFLAGS := -L$(PS2SDK)/sbv/lib -L$(PS2SDK)/ee/lib

# The modern PS2SDK pulls much more libc into this loader (~170 KB), so the old
# layout (stack at 0xA8000, only ~96 KB after the load address) put the stack
# INSIDE the loader image. Keep the stack well above the end of the image.
LOADADDR  = 0x90000
STACKADDR = 0xE0000
STACKSIZE = 0x08000

ifeq ($(DEBUG),1)
LOADADDR  = 0x1700000
STACKADDR = 0x1720000
STACKSIZE = 0x08000
EE_LIBS  += -ldebug
endif

# The SDK linkfile hard-codes ".text 0x00100000" (where GSM itself runs!), and
# -Ttext is NOT reliable against an explicit address in a linker script. So build
# our own linkfile from the SDK one with the load address patched in.
EE_LINKFILE = loader.ld

EE_LDFLAGS += -Wl,--defsym -Wl,_stack_size=$(STACKSIZE) -Wl,--defsym -Wl,_stack=$(STACKADDR) -s

EE_LIBS += -lfileXio -lpatches -lkernel

all: $(EE_BIN)

loader.ld: $(PS2SDK)/ee/startup/linkfile
	sed 's/\.text 0x00100000/.text $(LOADADDR)/' $< > $@
	@grep -q '\.text $(LOADADDR)' $@ || { echo "ERROR: could not patch load address in linkfile"; rm -f $@; exit 1; }

$(EE_BIN): loader.ld

clean:
	rm -f *.o *.a *.s *.elf loader.ld

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
