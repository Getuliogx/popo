# =============================================================================
# GSM with DualShock 3 USB support
# -----------------------------------------------------------------------------
# Runtime (same folder as GSM.ELF):
#   USBD.IRX + DS34USB.IRX (built from ds34usb_src/iop)
# =============================================================================

.SILENT:

PACKAGE = GSM
EE_BIN  = $(PACKAGE).ELF

EE_OBJS := gsm_engine.o gsm_api.o elf.o loader.o
EE_OBJS += iomanx.o filexio.o ps2fs.o fakehost.o
EE_OBJS += usbd.o ds34usb.o
EE_OBJS += timer.o pad.o libds34usb.o

EE_INCS += -I$(PS2SDK)/ee/include -I$(PS2SDK)/common/include
EE_INCS += -I$(PS2SDK)/ports/include
EE_INCS += -I$(GSKIT)/include -I$(GSKIT)/ee/dma/include -I$(GSKIT)/ee/gs/include -I$(GSKIT)/ee/toolkit/include
EE_INCS += -I.

# Diagnostic stage colors (see dbgstage.h). OFF by default; "make DEBUG_STAGES=1" enables.
DEBUG_STAGES ?= 0
export DEBUG_STAGES
ifeq ($(DEBUG_STAGES),1)
EE_CFLAGS  += -DGSM_DEBUG_STAGES
endif

EE_CFLAGS  += -D_EE -DNEWLIB_PORT_AWARE -O2 -G0 -Wall -Wno-array-bounds $(EE_INCS)
EE_ASFLAGS += -I$(PS2SDK)/ee/include -I$(PS2SDK)/common/include -I.

EE_LIBS = -lmc -lpad -lfileXio -lpatches -ldebug -lc -lkernel
EE_LIBS += -L$(GSKIT)/lib -lgskit -ldmakit

# NOTE: do NOT use -nostartfiles. The PS2SDK crt0.o (linked automatically by the
# compiler driver) provides _start and _exit. Our custom linkfile only lays out
# the sections (ENTRY(_start)) and still needs crt0.o.
EE_LDFLAGS = -Tlinkfile -Wl,-zmax-page-size=128 -L$(PS2SDK)/ee/lib -L$(PS2SDK)/sbv/lib -s

# Compile .S with the C compiler driver so the preprocessor runs
# (needed for #include "as_reg_compat.h" and ABI_EABI64)
%.o: %.S
	$(EE_CC) $(EE_CFLAGS) -c $< -o $@

%.o: %.c
	$(EE_CC) $(EE_CFLAGS) -c $< -o $@

all: $(EE_BIN)
	rm -f 'uncompressed $(PACKAGE).ELF'
	mv $(PACKAGE).ELF 'uncompressed $(PACKAGE).ELF'
	$(EE_STRIP) 'uncompressed $(PACKAGE).ELF' || true
	@if command -v ps2-packer >/dev/null 2>&1; then \
		ps2-packer 'uncompressed $(PACKAGE).ELF' $(PACKAGE).ELF >/dev/null; \
	else \
		echo "ps2-packer not found, keeping uncompressed as $(PACKAGE).ELF"; \
		cp 'uncompressed $(PACKAGE).ELF' $(PACKAGE).ELF; \
	fi

$(EE_BIN): $(EE_OBJS)
	$(EE_CC) $(EE_CFLAGS) $(EE_LDFLAGS) -o $@ $(EE_OBJS) $(EE_LIBS)

dump:
	ee-objdump -D 'uncompressed $(PACKAGE).ELF' > $(PACKAGE).dump

clean:
	rm -f *.ELF *.o *.a *.s *.i *.map
	$(MAKE) -C loader clean || true
	$(MAKE) -C ds34usb_src/iop clean || true

rebuild: clean all

# bin2s helper: use system bin2s if available, otherwise our script
BIN2S = $(shell command -v bin2s 2>/dev/null || command -v $(PS2DEV)/bin/bin2s 2>/dev/null || command -v $(PS2SDK)/bin/bin2s 2>/dev/null || echo "sh genbin2s.sh")

iomanx.s:
	$(BIN2S) $(PS2SDK)/iop/irx/iomanX.irx iomanx.s iomanx_irx

filexio.s:
	$(BIN2S) $(PS2SDK)/iop/irx/fileXio.irx filexio.s filexio_irx

ps2fs.s:
	$(BIN2S) $(PS2SDK)/iop/irx/ps2fs.irx ps2fs.s ps2fs_irx

fakehost.s:
	$(BIN2S) $(PS2SDK)/iop/irx/fakehost.irx fakehost.s fakehost_irx

usbd.s:
	$(BIN2S) $(PS2SDK)/iop/irx/usbd.irx usbd.s usbd_irx

# ds34usb.irx is built from ds34usb_src/iop and embedded into the ELF
ds34usb_src/iop/ds34usb.irx:
	$(MAKE) -C ds34usb_src/iop

ds34usb.s: ds34usb_src/iop/ds34usb.irx
	$(BIN2S) ds34usb_src/iop/ds34usb.irx ds34usb.s ds34usb_irx

loader.s:
	$(MAKE) -C loader
	$(BIN2S) loader/loader.elf loader.s loader_elf


# Generated IRX stubs (bin2s)
iomanx.o: iomanx.s
filexio.o: filexio.s
ps2fs.o: ps2fs.s
fakehost.o: fakehost.s
loader.o: loader.s
usbd.o: usbd.s
ds34usb.o: ds34usb.s

%.o: %.s
	$(EE_CC) $(EE_CFLAGS) -c $< -o $@

include $(PS2SDK)/samples/Makefile.pref
# Do NOT include Makefile.eeglobal - we define our own rules above
