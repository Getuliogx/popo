//---------------------------------------------------------------------------
// File name:   pad.c
// Modified to add DualShock 3 (PS3) USB support via ds34usb
//---------------------------------------------------------------------------

#include "pad.h"
#include "timer.h"
#include "libds34usb.h"
#include "ds34common.h"
#include <string.h>

static char padBuf_t[2][256] __attribute__((aligned(64)));
struct padButtonStatus buttons_t[2];
s32 padtype_t[2] = {-1, -1}; //Flag controller ports not yet opened
u32 paddata, paddata_t[2];
u32 old_pad = 0, old_pad_t[2] = {0, 0};
u32 new_pad, new_pad_t[2];
u32 joy_flags = 0;
u32 joy_value = 0;

/* DS3 USB state */
static int ds3usb_ready = 0;
static u32 ds3_old_pad[2] = {0, 0};
static u32 ds3_paddata[2] = {0, 0};
static u32 ds3_new_pad[2] = {0, 0};

//---------------------------------------------------------------------------
// Wait for specific PAD, but also accept disconnected state
void waitPadReady(int port, int slot)
{
	int state, lastState;
	char stateString[16];

	state = padGetState(port, slot);
	lastState = -1;
	while((state != PAD_STATE_DISCONN)
		&& (state != PAD_STATE_STABLE)
		&& (state != PAD_STATE_FINDCTP1)){
		if (state != lastState)
			padStateInt2String(state, stateString);
		lastState = state;
		state=padGetState(port, slot);
	}
}
//---------------------------------------------------------------------------
// Wait for any PAD, but also accept disconnected states
// Also accepts DS3 USB as ready
void waitAnyPadReady(void)
{
	int state_1, state_2;
	int timeout = 0;

	// If DS3 is ready, don't block forever on native pads
	if (ds3usb_ready) {
		// Quick check only
		state_1 = padGetState(0, 0);
		state_2 = padGetState(1, 0);
		if ((state_1 == PAD_STATE_STABLE) || (state_1 == PAD_STATE_FINDCTP1) ||
		    (state_2 == PAD_STATE_STABLE) || (state_2 == PAD_STATE_FINDCTP1) ||
		    (ds34usb_get_status(0) & DS34USB_STATE_RUNNING) ||
		    (ds34usb_get_status(1) & DS34USB_STATE_RUNNING))
			return;
	}

	state_1 = padGetState(0, 0);
	state_2 = padGetState(1, 0);
	while((state_1 != PAD_STATE_DISCONN) && (state_2 != PAD_STATE_DISCONN)
		&& (state_1 != PAD_STATE_STABLE) && (state_2 != PAD_STATE_STABLE)
		&& (state_1 != PAD_STATE_FINDCTP1) && (state_2 != PAD_STATE_FINDCTP1)){
		state_1 = padGetState(0, 0);
		state_2 = padGetState(1, 0);

		// Also accept DS3
		if (ds3usb_ready) {
			if ((ds34usb_get_status(0) & DS34USB_STATE_RUNNING) ||
			    (ds34usb_get_status(1) & DS34USB_STATE_RUNNING))
				break;
		}

		if (++timeout > 500000) // safety
			break;
	}
}
//---------------------------------------------------------------------------
// setup one PAD
int setup1Pad(int port)
{
	int i, state, modes;

	if(padtype_t[port] < 0){                          //if port not yet opened
		if(padPortOpen(port, 0, &padBuf_t[port][0]) != 1) //if open still fails
			return 0;                                         //then abort attempt
	}

	padtype_t[port] = 0; //mark port open, but assume no controller connected
	waitPadReady(port, 0);
	state = padGetState(port, 0);
	if(state != PAD_STATE_DISCONN){ //if anything connected to this port
		modes = padInfoMode(port, 0, PAD_MODETABLE, -1);
		if (modes != 0){ //modes != 0, so it may be a dualshock type
			for(i=0; i<modes; i++){
				if (padInfoMode(port, 0, PAD_MODETABLE, i) == PAD_TYPE_DUALSHOCK){
					padtype_t[port] = 2; //flag normal PS2 controller
					break;
				}
			} //ends for (modes)
		} else { //modes == 0, so this is a digital controller
			padtype_t[port] = 1; //flag digital controller
		}
	}
	if(padtype_t[port] == 2)                                      //if DS
		padSetMainMode(port, 0, PAD_MMODE_DUALSHOCK, PAD_MMODE_LOCK); //Set DS
	else                                                          //else
		padSetMainMode(port, 0, PAD_MMODE_DIGITAL, PAD_MMODE_UNLOCK); //Set Dig
	waitPadReady(port, 0);                                        //Completion
	return 1;
}//ends setup1Pad(port)
//---------------------------------------------------------------------------
// Initialize DS3 USB support (call after loading ds34usb IRX)
int setupDS3USB(void)
{
	if (!ds34usb_init()) {
		ds3usb_ready = 0;
		return 0;
	}

	// Enable both ports
	ds34usb_reinit_ports(0x03); // bit0 = port0, bit1 = port1

	ds3usb_ready = 1;
	ds3_old_pad[0] = ds3_old_pad[1] = 0;
	ds3_paddata[0] = ds3_paddata[1] = 0;
	ds3_new_pad[0] = ds3_new_pad[1] = 0;

	return 1;
}
//---------------------------------------------------------------------------
void shutdownDS3USB(void)
{
	if (ds3usb_ready) {
		ds34usb_deinit();
		ds3usb_ready = 0;
	}
}
//---------------------------------------------------------------------------
// Convert ds34usb report data into libpad-style button bits
static u32 ds3_buttons_to_paddata(u8 *data)
{
	// data[0] + data[1] form the 16-bit button word in standard DualShock order
	// (same bit layout as libpad PAD_xxx defines)
	// ds34usb reports are ACTIVE-LOW (idle = 0xFFFF), like native libpad
	// buttons, so invert them the same way readpad does (0xffff ^ btns).
	u16 btns = data[0] | (data[1] << 8);
	return (u32)(0xffff ^ btns);
}
//---------------------------------------------------------------------------
// Read DS3 USB pads and update ds3_* variables
static void read_ds3_pads(void)
{
	int port;
	u8 data[32];
	int status;

	if (!ds3usb_ready)
		return;

	for (port = 0; port < 2; port++) {
		status = ds34usb_get_status(port);

		if (status & DS34USB_STATE_RUNNING) {
			memset(data, 0, sizeof(data));
			if (ds34usb_get_data(port, data)) {
				// success
				ds3_paddata[port] = ds3_buttons_to_paddata(data);
				ds3_new_pad[port] = ds3_paddata[port] & ~ds3_old_pad[port];
				ds3_old_pad[port] = ds3_paddata[port];
			} else {
				ds3_new_pad[port] = 0;
			}
		} else {
			ds3_paddata[port] = 0;
			ds3_new_pad[port] = 0;
			ds3_old_pad[port] = 0;
		}
	}
}
//---------------------------------------------------------------------------
// setup any PAD (native)
int setupPad(void)
{
	int ret, port;

	padInit(0);

	ret = 0;
	for(port=0; port<2; port++){
		ret |= setup1Pad(port);
	} //ends for (port)

	// DS3 is initialized later from LoadModules / main after IRX is loaded
	// (setupDS3USB is called from gsm_api.c)

	return ret;
}//ends setupPad()
//---------------------------------------------------------------------------
// read PAD, without KB, and allow no auto-repeat.
int readpad_noKBnoRepeat(void)
{
	int port, state, ret[2] = {0, 0};

	// Native pads
	for(port=0; port<2; port++){
		if((state=padGetState(port, 0))==PAD_STATE_STABLE
			||(state == PAD_STATE_FINDCTP1)){
			ret[port] = padRead(port, 0, &buttons_t[port]);
			if (ret[port] != 0){
				paddata_t[port] = 0xffff ^ buttons_t[port].btns;
				new_pad_t[port] = paddata_t[port] & ~old_pad_t[port];
				old_pad_t[port] = paddata_t[port];
			}
		}else{
			new_pad_t[port]=0;
		}
	}

	// DS3 USB pads
	read_ds3_pads();

	// Merge native + DS3
	new_pad = new_pad_t[0] | new_pad_t[1] | ds3_new_pad[0] | ds3_new_pad[1];
	paddata = paddata_t[0] | paddata_t[1] | ds3_paddata[0] | ds3_paddata[1];

	return (ret[0]|ret[1]) | (ds3_paddata[0] | ds3_paddata[1] ? 1 : 0);
}
//---------------------------------------------------------------------------
// read PAD, but ignore KB. Also rechecks for gamepad after failed access
// and now also reads DS3 USB.
int readpad_no_KB(void)
{
	static u64 rpt_time[2]={0,0};
	static int rpt_count[2];
	static u64 work_time[2]={0,0};
	int port, state, ret[2] = {0, 0};

	for(port=0; port<2; port++){
		if((state=padGetState(port, 0))==PAD_STATE_STABLE
			||(state == PAD_STATE_FINDCTP1)){
			ret[port] = padRead(port, 0, &buttons_t[port]);
			if (ret[port] != 0){
				paddata_t[port] = 0xffff ^ buttons_t[port].btns;
				new_pad_t[port] = paddata_t[port] & ~old_pad_t[port];
				if(old_pad_t[port] == paddata_t[port]){
					if(Timer() > rpt_time[port]){
						new_pad_t[port]=paddata_t[port];
						rpt_time[port] = Timer() + 40;
						if(rpt_count[port]++ < 20)
							rpt_time[port] += 43;
					}
				}else{
					rpt_count[port] = 0;
					rpt_time[port] = Timer()+400;
					old_pad_t[port] = paddata_t[port];
				}
			}
		}else{
			new_pad_t[port]=0;
			old_pad_t[port]=0;
			
			if((padtype_t[port] == 0) || (state == PAD_STATE_DISCONN)){
				if(Timer() > work_time[port]+2000){
					setup1Pad(port);
					work_time[port] = Timer();
				}
			}
		}
	}

	// DS3 USB
	read_ds3_pads();

	new_pad = new_pad_t[0]|new_pad_t[1] | ds3_new_pad[0] | ds3_new_pad[1];
	paddata = paddata_t[0]|paddata_t[1] | ds3_paddata[0] | ds3_paddata[1];
	return (ret[0]|ret[1]) | (ds3_paddata[0] | ds3_paddata[1] ? 1 : 0);
}
//---------------------------------------------------------------------------
int readpad(void)
{
	int	ret;

	if((ret=readpad_no_KB()) && new_pad)
		return ret;

	return 0;
}
//---------------------------------------------------------------------------
int readpad_noRepeat(void)
{
	int	ret;

	if((ret=readpad_noKBnoRepeat()) && new_pad)
		return ret;

	return 0;
}
//---------------------------------------------------------------------------
// End of file: pad.c
//---------------------------------------------------------------------------
