// Diagnostic "stage colors": paint the whole TV with a solid color so you can
// see how far the exit/launch sequence got before it hung.
// Enabled with -DGSM_DEBUG_STAGES (Makefile: DEBUG_STAGES=1, the default for now;
// build with DEBUG_STAGES=0 to compile it out).
//
// Color value is 0xBBGGRR written to the GS BGCOLOR register.
#ifndef DBGSTAGE_H
#define DBGSTAGE_H

#ifdef GSM_DEBUG_STAGES
// First stage: also switch both read circuits off (PMODE=0) so the whole screen
// shows the background color. Later stages only change the color.
#define DBG_STAGE_INIT(rgb) do { \
	*(volatile unsigned long long *)0x12000000 = 0; \
	*(volatile unsigned long long *)0x120000E0 = (rgb); } while (0)
#define DBG_STAGE(rgb) do { \
	*(volatile unsigned long long *)0x120000E0 = (rgb); } while (0)
#else
#define DBG_STAGE_INIT(rgb) do { } while (0)
#define DBG_STAGE(rgb) do { } while (0)
#endif

// Stage colors (0xBBGGRR)
#define STG_RED     0x0000FF	// GSM: gsKit/pad cleanup done
#define STG_GREEN   0x00FF00	// GSM: InitGSM done
#define STG_BLUE    0xFF0000	// GSM: SetGsCrt syscall done
#define STG_YELLOW  0x00FFFF	// GSM: about to call RunLoaderElf / browser
#define STG_MAGENTA 0xFF00FF	// GSM: loader copied to RAM, about to jump to it
#define STG_CYAN    0xFFFF00	// LOADER: started (args copied)
#define STG_WHITE   0xFFFFFF	// LOADER: user memory wiped
#define STG_ORANGE  0x0080FF	// LOADER: target ELF loaded OK
#define STG_PURPLE  0x800080	// LOADER: target ELF FAILED to load
#define STG_GREY    0x808080	// LOADER: about to ExecPS2 the target ELF

#endif
