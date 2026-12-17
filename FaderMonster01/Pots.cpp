/*  
 * Based loosely on ADS8688 library example
 */

#include <Arduino.h>
#include <ADS8688.h>
#include "header.h"
#include <TeensyTimerTool.h>
using namespace TeensyTimerTool;
//================================================================================
// Create all instances of buttons with RGB LEDs in them
bool dummyFn(void) { return true; } 
#define BITNUM_A(x) (x<<8)
#define BITNUM_B(x) (x)
//#define _BUTTON_WITH_LED(vn,ln, u,p,b,o) ButtonWithLED vn{ln, dummyFn};
#define _BUTTON_WITH_LED(vn,ln,idx,txt,  u,p,b,o) ButtonWithLED vn{ln, idx, txt, []()->bool { return !_DO_GET(getGPIObit, u,p,b,o); }};
#define BUTTON_WITH_LED(nm, txt) _BUTTON_WITH_LED(buttonWithLED_##nm, buttonLED_##nm, BWL_##nm##_IDX, txt, nm)
  BUTTON_WITH_LED_LIST
#undef BUTTON_WITH_LED
#undef _BUTTON_WITH_LED
#undef BITNUM_B
#undef BITNUM_A

// And an array of pointers to them, too
ButtonWithLED* ButtonsWithLEDs[] {
#define BUTTON_WITH_LED(nm, txt) &buttonWithLED_##nm,
  BUTTON_WITH_LED_LIST
#undef BUTTON_WITH_LED
};

//================================================================================
static uint8_t NmbOfADC = 3;                    // Number of ADCs in series.
static ADS8688 bank = ADS8688(ADC_CS, ADC_SPI); // Instantiate ADS8688 chain with hardware from config.h

ContinuousPot PotsTask::allPots[NUM_POTS]
  {
    {4.096f, CH1_POL, CH2_POL, 0.1f},
    {4.096f, CH1_POL, CH2_POL, 0.1f},
    {4.096f, CH1_POL, CH2_POL, 0.1f},
    {4.096f, CH1_POL, CH2_POL, 0.1f},
    {4.096f, CH1_POL, CH2_POL, 0.1f},
    {4.096f, CH1_POL, CH2_POL, 0.1f},
    {4.096f, CH1_POL, CH2_POL, 0.1f},
    {4.096f, CH1_POL, CH2_POL, 0.1f}
  };

// Faders don't cover the full voltage range, so
// we have some empirically-determined limits 
// defined in config.h
FaderPot PotsTask::allFaders[NUM_FADERS]  
  {
    {FADER_MIN_V, FADER_MAX_V, FADER_POL},
    {FADER_MIN_V, FADER_MAX_V, FADER_POL},
    {FADER_MIN_V, FADER_MAX_V, FADER_POL},
    {FADER_MIN_V, FADER_MAX_V, FADER_POL},
    {FADER_MIN_V, FADER_MAX_V, FADER_POL},
    {FADER_MIN_V, FADER_MAX_V, FADER_POL},
    {FADER_MIN_V, FADER_MAX_V, FADER_POL},
    {FADER_MIN_V, FADER_MAX_V, FADER_POL},
  };

StripTask* PotsTask::stripTasks[NUM_POTS]{nullptr};
MIDIreq PotsTask::potReqs[NUM_POTS];
MIDIreq PotsTask::faderReqs[NUM_FADERS];
MIDIreq PotsTask::buttonReqs[NUM_POTS];

static const int potMap[]   = POT_MAP;
static const int faderMap[] = FADER_MAP;

//================================================================================
void zeroPots(void)
{
  for (int i=0;i<NUM_POTS;i++)
  {
    allPots[i].setCurrent(0.0f);
  }
}


static const int ADC_TX_COUNT{1 + (NUM_POTS*2 + NUM_FADERS)/8};
static uint16_t ADCrawBuffer[ADC_TX_COUNT * 8];
static uint16_t ADCbuffer[NUM_POTS*2 + NUM_FADERS];

void PotsTask::printADCs(void)
{
  for (int i=0;i<NUM_FADERS;i++)
  {
    const char* pad = TouchTask::keyStatuses[i]?"  ":"";
#define htons(x) ((((x)<<8)&0xFF00) | (((x)>>8)&0xFF))    
//*    
    Serial.printf("%sch%d:%+.6f%s ", pad, i+1, allFaders[i].getCurrent(), pad);
    //int n = faderMap[i]*4+1;
    //Serial.printf("%sch%d:%.1f%s ", pad, n, (float) htons(ADCrawBuffer[n]), pad);
/*/
    int n = faderMap[i]*3;
    Serial.printf("%sch%d:%.1f%s ", pad, n, (float) ADCbuffer[n], pad);
//*/    
  }
  Serial.println();          
}



//================================================================================
static PeriodicTimer  SPItimer;
static EventResponder SPIresponder;
// 2 values per 360° pot, 1 per fader, 1 for overhead
//static const int ADC_TX_COUNT{1 + (NUM_POTS*2 + NUM_FADERS)/8};
static uint16_t TxBuffer[ADC_TX_COUNT]{0}; // transmit zeroes
//static uint16_t ADCrawBuffer[ADC_TX_COUNT * 8];
//static uint16_t ADCbuffer[NUM_POTS*2 + NUM_FADERS];
static uint16_t* pADCraw;
static int ADCtoDo;
static uint32_t now;
uint32_t ADCupdateMicros;

/*
 * EventResponder function, called in ISR when an 
 * asynchronous SPI transaction completes. We can't 
 * do everything in one, because the ADCs have very
 * specific requirements on CS in order to trigger
 * a sample, so we have to do one transaction per set
 * of channels (a set being 2x continuous pots + 1 fader).
 * 
 * At the end of the sequence, we consolidate the data
 * and resume the task, which processes raw readings 
 * into usable values.
 */
static void transferComplete(EventResponderRef evref)
{
  const int _cs   = ADC_CS;

  switch (ADCtoDo)
  {
    default: // should do something sensible here, really
      break;

    case 1 ... NUM_POTS-1: // some left to do - re-start the process
      digitalWrite(_cs, arduino::HIGH);
      ADCtoDo--;
      pADCraw += ADC_TX_COUNT;
      delayNanoseconds(ADC_CS_HIGH_NS); // ensure minimum /CS high time (30ns)
      digitalWrite(_cs, arduino::LOW);
      ADC_SPI.transfer(TxBuffer,pADCraw,sizeof TxBuffer,SPIresponder); // next transfer
      break;

    case 0: // all done
      digitalWrite(_cs, arduino::HIGH);
      ADC_SPI.endTransaction();

      // De-interleave the values from the raw buffer.
      // raw format in bytes is:
      // d d A0H A0L B0H B0L [C0H C0L] d d A1H A1L ... B7H B7L [C7H C7L]
      // Where A, B, C are the ADCs, 0-7 are the channels, 
      // H and L are the MSB and LSB
      {
        int stride = 2 + (NUM_POTS*2 + NUM_FADERS)/4; // stride in bytes
        uint8_t* src = (uint8_t*)(ADCrawBuffer+1); // skip the dummy
        uint16_t* dst = ADCbuffer;

        for (int i=0;i<NUM_POTS;i++) 
        {
          // swap byte order, it comes in big-endian:
          dst[0] = (src[0]<<8) | src[1];
          dst[1] = (src[2]<<8) | src[3];
          dst += 2;

          // process faders, if we have them:
          if (0 != NUM_FADERS)
          {
            dst[0] = (src[4]<<8) | src[5];
            dst++;
          }
          src += stride;
        }
      }

    //-------------------------------------------------------------
    // Deal with digital port expanders.
    // We have two of these, which we need to write if they're
    // "dirty", and read every time
    // fallthrough
    case 90: // U3 pull-ups
      DPex::beginTransaction(); // will always do something

      ADCtoDo = 91;
      if (U3.isDirtyPU())
      {
        U3.assertCS();
        U3.write16async(REG_GPPUA, U3.getGPPU(), SPIresponder);
        ADCtoDo = 92;
        break;
      }

    // fallthrough if U3 didn't need a write
    case 91:
    case 92:
      if (92 == ADCtoDo) // write occurred
      {
        U3.negateCS();    // new transfer needed
        delayNanoseconds(100); // Table 1-4 item 3
      }
      ADCtoDo = 93;
      if (U5.isDirtyPU())
      {
        U5.assertCS();
        U5.write16async(REG_GPPUA, U5.getGPPU(), SPIresponder);
        ADCtoDo = 100;
        break;
      }

    case 100: // U3 GPIO write
      ADCtoDo = 101;
      if (U3.isDirty())
      {
        U3.assertCS();
        U3.write16async(REG_GPIOA, U3.getGPIO(), SPIresponder);
        ADCtoDo = 102;
        break;
      }

    // fallthrough if U3 didn't need a write
    case 101: // U5 GPIO write
    case 102:
      if (102 == ADCtoDo) // write occurred
      {
        U3.negateCS();    // new transfer needed
        delayNanoseconds(100); // Table 1-4 item 3
      }
      ADCtoDo = 103;
      if (U5.isDirty())
      {
        U5.assertCS();
        U5.write16async(REG_GPIOA, U5.getGPIO(), SPIresponder);
        ADCtoDo = 104;
        break;
      }

    // fallthrough if U5 didn't need a write
    case 103: // U3 GPIO read
    case 104:
      if (104 == ADCtoDo) // write occurred
      {
        U5.negateCS();    // new transfer needed
        delayNanoseconds(100); // Table 1-4 item 3
      }
      
      U3.assertCS();
      U3.read16async(REG_GPIOA, SPIresponder);
      ADCtoDo = 105;
      break;

    case 105: // U5 GPIO read
      U3.negateCS();    // new transfer needed
      delayNanoseconds(100); // Table 1-4 item 3
      U3.setGPIO(U3.convertAsyncRead());

      U5.assertCS();
      U5.read16async(REG_GPIOA, SPIresponder);
      ADCtoDo = 106;
      break;

    case 106:
      U5.negateCS();    // new transfer needed
      delayNanoseconds(100); // Table 1-4 item 3
      U5.setGPIO(U5.convertAsyncRead());
      DPEX_SPI.endTransaction();


      ADCtoDo = -1; // extra flag to say we're done
      ADCupdateMicros = micros() - now;

      TaskHandle_t owner = *((TaskHandle_t*) evref.getContext());
      
      // notification allows us to wake the task quickly to
      // process the new data - better than resuming suspended task
      BaseType_t xHigherPriorityTaskWoken;
      vTaskNotifyGiveFromISR(owner, &xHigherPriorityTaskWoken);
      portYIELD_FROM_ISR(xHigherPriorityTaskWoken);

      break;
  }
}

uint32_t missedADCcallbackCount;
static void SPItimerCallback(void)
{
  const int _cs   = ADC_CS;
  const int _sclk = ADC_CLK;

  if (NUM_POTS == ADCtoDo) // we're ready for a new set of readings
  {
      now = micros();

      pADCraw = ADCrawBuffer;
      ADCtoDo--; // prevent re-triggering
      ADC_SPI.beginTransaction(SPISettings(_sclk, arduino::MSBFIRST, SPI_MODE0));
      digitalWrite(_cs, arduino::LOW);
      ADC_SPI.transfer(TxBuffer,pADCraw,sizeof TxBuffer,SPIresponder); // first transfer
  }
  else
  {
    missedADCcallbackCount++;
  }
}

// PeriodicTimer to trigger ADCs to sample analog ports: 
// (16+16*N)*8 clock cycles, so 384 for 2 ADCs, or 512 for 3 ADCs
// At 12MHz this will take 5.3µs per channel, so 42.7µs for all 8
// across 3 ADCs.
void initSPItimer(TaskHandle_t* pHandle)
{
  // Attach the EventResponder function to be triggered when
  // the DMA buffer transfer is done. Note that this is executed 
  // within the SPI async driver's DMA ISR
  SPIresponder.attachImmediate(transferComplete);
  SPIresponder.setContext(pHandle);

  // Trigger SPI transaction sequence at fixed frequency
  SPItimer.begin(SPItimerCallback, POT_READ_INTERVAL_US); // fire the SPI sequence every millisecond
}


//================================================================================
void PotsTask::updateADCs(void) 
{
  uint16_t* buffer = ADCbuffer+1;

  // Given a potMap[] of {4,2,0,6}, we get a buffer of 16 values thus
  // 2A, 6A,  2B, 6B,   1A, 5A,  1B, 5B,   0A, 4A,  0B, 4B,   3A, 7A,  3B, 7B
  for (int i=0;i<NUM_POTS/2;i++) // each ADC hosts 4 pots
  {
    allPots[i+0].update(raw2volts(buffer[potMap[i]*3  ]), raw2volts(buffer[potMap[i]*3+3]));
    notifyPotOwner(i+0);
    allPots[i+4].update(raw2volts(buffer[potMap[i]*3+1]), raw2volts(buffer[potMap[i]*3+4]));
    notifyPotOwner(i+4);
  }

  // now do the faders
  buffer = ADCbuffer;
  for (int i=0;i<NUM_FADERS;i++) 
  {
    allFaders[i].update(raw2volts(buffer[faderMap[i]*3]));
    notifyFaderOwner(i);
  }

  // deal with MIDI retries
  for (int i=0;i<NUM_POTS;i++)
  {
    if (potReqs[i].doSend()) notifyPotOwner(i, true);
    if (faderReqs[i].doSend()) notifyFaderOwner(i, true);
  }
}


// set up continuous pots in a consistent manner
static void CPsetup(ContinuousPot& cp, int range = 10000)
{
  if (10000 == range)
  {
    cp.applyLimits(true);
    cp.setAccel(0.05f, 10.0f);
    cp.setScale(0.2f);
  }
  else
  {
    cp.applyLimits(true);
    cp.setAccel(0.05f, 10.0f);
    cp.setScale(1.0f);
  }
}

//================================================================================
void PotsTask::updateButtons(void) 
{
  for (int i=0;i<BUTTON_WITH_LED_COUNT;i++)
  {
    ButtonWithLED& theButton = *ButtonsWithLEDs[i];
    if (theButton.update().isChangedStatus())
    {
      superTask.buttonChanged(theButton); // tell supervisor task
      if (i>BUTTON_LAST_MAIN) // a strip control?
      {
        int keyNum = i - BWL_KEYSW1_IDX;
        if (keyNum>=0 && keyNum < NUM_POTS) // valid for a strip...
        {
          if (nullptr != stripTasks[keyNum])
            stripTasks[keyNum]->keyChanged(theButton); // ...notify the correct one
          bool buttonActive = theButton.isActive(); 
          midiTask.sendRaw(buttonActive?1.0f:-1.0f, buttonReqs[keyNum], keyNum, CTL_BUTTON, !buttonActive);
        }
      }        
    }
  }

  for (int keyNum = 0; keyNum<NUM_POTS; keyNum++)
  {
    int i = keyNum + BWL_KEYSW1_IDX;
    bool buttonActive = ButtonsWithLEDs[i]->isActive(); 
    if (buttonReqs[keyNum].doSend())
      midiTask.sendRaw(buttonActive?1.0f:-1.0f, buttonReqs[keyNum], keyNum, CTL_BUTTON, !buttonActive);
  }
}

/*
 * ADC task.
 * Wait for power to be valid (due to user or another task),
 * then initialise them and go into a loop waiting for and
 * processing readings
 */
void PotsTask::run(void)
{
  touchTask.waitForReset(13);

  vTaskDelay(20); // allow some time for the ADCs to stabilise

  bank.setChannelSPD(0b11111111);       // bitwise channel selection 
  bank.setDaisyChainsNmb(NmbOfADC);     // Specify number of ADCs in series
  bank.setGlobalRange(ADS_RANGE_6);     // set range for all channels (R1 = +- 1.25 * Vref, R6 = 0 ... 1.25*Vref)
  bank.autoRst();                       // reset auto sequence

  for (int i=0;i<NUM_POTS;i++)
    CPsetup(allPots[i], 127);

  for (int i=0;i<NUM_FADERS;i++)
  {
    allFaders->applyLimits(true);
    allFaders->setMinChange(0.001f);
  }

  // We use a PeriodicTimer to fire off an
  // interrupt / DMA controlled sequence of reads...
  initSPItimer(&handle); // ... initialise that

  while (1)
  {
    ADCtoDo = 8;  // tell timer we're ready for new data...
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY); // ...we're notified when it's available...

    updateADCs();          // ...and process the ADC...
    updateButtons();       // ...and button results 

    if (countBits)
    {
        static int count = 50;
        if (--count <0 )
        {
            count = 50;
            bits ^= 4;
        }
    }
  }
}

PotsTask  potsTask("ADCs", 512, nullptr, 6);
