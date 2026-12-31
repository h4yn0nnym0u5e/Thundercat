#if !defined(_HEADER_H_)
#define _HEADER_H_

#include <usb_desc.h> // ensure we know the build options
#if defined(MIDI2_HAS_DESCRIPTORS)
#define MIDI2_INTERFACE
#include <usb_midi2.h>
#include <midi2cpp.h>
#endif // defined(MIDI2_NUM_GROUPS)

#include <Arduino.h>
#include <MIDI.h>
#include <Wire.h>
#include <TFT_eSPI.h>
#undef SPISettings // undo macro hack
#include <WS2812Serial.h>
#include <initGT911.h>
#include <LittleFS.h>
#include <PacketSerial.h>
#include <DS_MCP4018.h>
#include <ResponsiveAnalogRead.h>
#include <ADC.h>
#include <AnalogBufferDMA.h>
#include <KickSort.h>
#include <naturalorder.h>
#include <ThunderFonts.h>


#define CONCAT(a,b,c) a##b##c

#include "hardware.h"
#include "config.h"
#include "crc32.h"
#include "smartknob.pb.h"
#include <arduino_freertos.h>
#include <queue.h>
#include "RingLEDs.h" 
#include "expanders.h"
#include "DPex.h"
//#include "RingLEDs.h" 
#include "contPot.h"
#include "Touches.h"
#include "basics.h" // #includes settings.h
#include "buildinfo.h"
extern FaderMonsterSettings faderMonsterSettings; // needed for UI
extern FaderMonsterLast faderMonsterLast;
extern ScrollerResult lineNumTextGen(int n, char* buffer, int maxl);
extern ScrollerResult fileSysTextGen(int n, char* buffer, int maxl);
#define BUTTON_WITH_LED(nm, txt) extern ButtonWithLED buttonWithLED_##nm;
BUTTON_WITH_LED_LIST
#undef BUTTON_WITH_LED
extern ButtonWithLED* ButtonsWithLEDs[];

#include "ui.h"
#include "classes.h"

extern TouchTask touchTask;
extern TouchADCtask touchADCtask;
extern ScribbleTask scribbleTask;
extern MainLCDtask mainLCDtask;
extern PotsTask potsTask;
extern SmartKnobTask smartKnobTask;
extern RingLEDsTask ringLEDsTask;
extern SuperTask superTask;
extern MIDItask midiTask;
// use StripTask& StripTask::getStriptask(n) for strip tasks


extern void taskRoot(void*);
extern uint16_t* allocateDMAbuffer(int w, int h);
extern void cycleLED(elapsedMillis& em, int& colour, int ring, int led = 11);
extern void MIDIbegin(void);

extern ContinuousPot allPots[NUM_POTS];
//typedef RingLEDs<NUM_POTS> FaderMonsterRingLEDs; 
extern  RingLEDs<NUM_POTS> rings;
extern FileSys fileSys;
extern const char* ManufacturerName;
extern const char* ProductName;


// hacky things to be got rid of later. Probably.
extern void  dw(int p, int v);
extern void dlus(uint32_t t);
extern void sb(uint8_t b);

extern WS2812Serial leds;
extern uint8_t bits;
extern bool countBits;
extern char dbgBuffer[200];
extern bool dbgWritten;
extern uint32_t ADCupdateMicros;
extern int ADCcount;
extern uint32_t missedADCcallbackCount;
namespace freertos
{
    extern TaskHandle_t g_yield_task;
}
extern int rainbow[LEDS_PER_RING], cold2hot[LEDS_PER_RING];
extern const image_4bit_info
        tl_button_info, tr_button_info, bl_button_info, br_button_info,
        keycap28_info;
extern "C"
{
extern unsigned long _estack;
extern unsigned long _ebss;
extern unsigned long _heap_start;
extern unsigned long _heap_end;
extern uint8_t* _g_current_heap_end;
#if defined(configTEENSY_HEAP_ALLOCATION)
extern uint8_t* _g_heap_start;
extern uint8_t* _g_heap_max;
#endif // defined(configTEENSY_HEAP_ALLOCATION)
}


#define COUNT_OF(a) (int)(sizeof a / sizeof a[0])
#endif // !defined(_HEADER_H_)
