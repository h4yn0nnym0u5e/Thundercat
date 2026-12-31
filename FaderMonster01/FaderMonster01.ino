
#include "header.h"
#include <usb_names.h>

const char* ManufacturerName{MANUFACTURER_NAME};
const char* ProductName{PRODUCT_NAME};

extern "C" {
struct usb_string_descriptor_struct usb_string_manufacturer_name = {
    2 + MANUFACTURER_NAME_LEN * 2,
    3,
    '!','!','!','!','!',  '!','!','!','!','!' // 10
    ,0
};
struct usb_string_descriptor_struct usb_string_product_name = {
    2 + PRODUCT_NAME_LEN * 2,
    3,
    '!','!','!','!','!',  '!','!','!','!','!',
    '!','!','!','!','!',  '!','!','!','!','!', // 30
    '!','!','!','!','!',  '!','!','!','!','!' 
    ,0
};

} // extern C



#define WHICHMEM FLASHMEM
//================================================================
//                      888    888    d8b                            
//                      888    888    Y8P                            
//                      888    888                                   
//    .d8888b   .d88b.  888888 888888 888 88888b.   .d88b.  .d8888b  
//    88K      d8P  Y8b 888    888    888 888 "88b d88P"88b 88K      
//    "Y8888b. 88888888 888    888    888 888  888 888  888 "Y8888b. 
//         X88 Y8b.     Y88b.  Y88b.  888 888  888 Y88b 888      X88 
//     88888P'  "Y8888   "Y888  "Y888 888 888  888  "Y88888  88888P' 
//                                                      888          
//                                                 Y8b d88P          
//                                                  "Y88P"           
//
// some default settings
static TFTcolours mainColours{TFT_LIGHTGREY, TFT_DARKERGREY, TFT_WHITE};
static StripColours stripColours[8] =
{
    { {xRED,    {0}}, {0}, {{ TFT_RED }}},
    { {xORANGE, {0}}, {0}, {{ TFT_ORANGE2 }}},
    { {xYELLOW, {0}}, {0}, {{ TFT_YELLOW }}},
    { {xGREEN,  {0}}, {0}, {{ TFT_GREEN }}},
    { {xBLUE,   {0}}, {0}, {{ TFT_CYAN }}},
    { {xPURPLE, {0}}, {0}, {{ TFT_BLUE }}},
    { {xPINK,   {0}}, {0}, {{ TFT_MAGENTA }}},
    { {xWHITE,  {0}}, {0}, {{ TFT_VIOLET }}}
  };
static StripControls stripControls[8];  
static MiscControls miscControls;

FaderMonsterSettings faderMonsterSettings{{stripColours,stripControls}, miscControls, mainColours};
FaderMonsterLast faderMonsterLast{{"scene-1.csv"}, {66, -0.777f, +0.777f}};
TFTcolours ColoursRGB{TFT_RED, TFT_GREEN, TFT_BLUE};

static ButtonWithLED* NavButtons[] {
  &buttonWithLED_NAV_UP, &buttonWithLED_NAV_DN,
  &buttonWithLED_NAV_OP, &buttonWithLED_NAV_XY
};

static void setNavColours(int up, int dn, int op, int xy)
{
  NavButtons[0]->setPixel(up<0?xRED:up);
  NavButtons[1]->setPixel(dn<0?xYELLOW:dn);
  NavButtons[2]->setPixel(op<0?xGREEN:op);
  NavButtons[3]->setPixel(xy<0?xCYAN:xy);
}


// Sleazy hack - if for some reason malloc() crashes when allocating
// the TFT DMA buffers, assume we know what's wanted!
// This can happen if FreeRTOS heap is misconfigured - see 
// code related to 'oopsie'!
#define noSTATIC_TFT_BUFFERS
#if defined(STATIC_TFT_BUFFERS)
DMAMEM uint16_t mainbuf[320*240], scribblebuf[240*240];
#endif // defined(STATIC_TFT_BUFFERS)

//================================================================
// one source of truth on where / how to allocate a 
// buffer used for DMA transfer of sprite image data
// to a display
WHICHMEM
uint16_t* allocateDMAbuffer(int w, int h)
{
  [[maybe_unused]]
  size_t sz = w*h               // number of pixels
            * sizeof(uint16_t); // pixels take this space each
Serial.printf("[%u] Allocate %dx%d ", micros(), w, h); Serial.flush();

#if defined(STATIC_TFT_BUFFERS)  
  uint16_t* result = 320==w?mainbuf:scribblebuf;
#else  
  taskENTER_CRITICAL();
  uint16_t* result = (uint16_t*) malloc(sz);
  taskEXIT_CRITICAL();
#endif // defined(STATIC_TFT_BUFFERS)

Serial.printf("@ %08X\n", (uint32_t) result); Serial.flush();

  // Serial.printf("[%u] Allocate %dx%d @ %08X\n", micros(), w, h, (uint32_t) result);
  return result;
}


//================================================================
void cycleLED(elapsedMillis& em, int& colour, int ring, int led)
{
  if (em >= 250)
  {
      em = 0;
      rings.setPixel(ring,led, faderMonsterSettings.stripsConfig.colours[colour].ringLEDs.colour, 10);
      if (++colour >= NUM_POTS)
          colour = 0;
  }
}

//================================================================
TaskHandle_t* handles[]{nullptr, nullptr,    // 0-1
                        &scribbleTask.handle, &mainLCDtask.handle, // 2-3
                        nullptr, nullptr, // 4-5
                        &superTask.handle,  &ringLEDsTask.handle, // 6-7
                        &smartKnobTask.handle, &touchADCtask.handle, // 8-9
                        &touchTask.handle, &potsTask.handle, &midiTask.handle}; // 10-12
WHICHMEM
void printTaskStates(void)
{
  TaskHandle_t handleIdle = xTaskGetIdleTaskHandle();
  handles[0] = &handleIdle;
  handles[1] = &freertos::g_yield_task;
  handles[4] = &StripTask::getStripTask(0).handle;
  handles[5] = &StripTask::getStripTask(3).handle;
  configRUN_TIME_COUNTER_TYPE idlePercent = ulTaskGetIdleRunTimePercent(),
                              idleCount = ulTaskGetIdleRunTimeCounter();
  float pct = idleCount * 100.0f / idlePercent; // 100% of counts to date
  Serial.println();
  for (int i = 0;i < COUNT_OF(handles);i++)
  {
    TaskStatus_t s;
    vTaskGetInfo(*(handles[i]), &s, pdTRUE, eInvalid);
    Serial.printf("Name '%s'; priority: %d; unused stack: %d; runtime %d (%.3f%%)\n",
              s.pcTaskName,
              s.uxCurrentPriority,
              s.usStackHighWaterMark,
              s.ulRunTimeCounter,
              (float) s.ulRunTimeCounter / pct * 100.0f
            );
  }
  Serial.printf("\nMainLCD timeout count: %d\n", mainLCDtask.timeoutCount);
  Serial.printf("\nMissed ADC callback count: %d\n", missedADCcallbackCount);
  Serial.printf("ADC updates take %uµs; DMA channel bits: %08X; Wire1 MCFGR1: %08X\n", 
                ADCupdateMicros,
                dma_channel_allocated_mask,
                LPI2C3_MCFGR1
              );
  freertos::print_ram_usage();
}

SmartKnobReport lastSKreport;
int SKcount;
void printUIstate(void)
{
  /*
  Serial.printf("Touch: %s; SmartKnob: %s, %d (%d @ %d), stack %d; Super: UI %d, target %d, flip %s\n",
                touchTask.sendingMIDI()?"MIDI":"normal",
                smartKnobTask.sendingMIDI()?"MIDI":(superTask.ui.ownsSmartKnob?"UI":"normal"), 
                  smartKnobTask.last_position, lastSKreport.position, SKcount, smartKnobTask.configStackPointer, 
                superTask.whichUI, superTask.targetUI, superTask.flipui?"set":"clear"
    );
    */

    /*
  Serial.printf("Pot touch strip %02X, super %02X; fader touch strip %02X, super %02X\n",
                  touchTask.pendingStripTouch, touchTask.pendingSuperTouch,
                touchADCtask.pendingStripTouch, touchADCtask.pendingSuperTouch);
  for (int i=0;i<NUM_POTS;i++)
    Serial.printf("%2d ", touchTask.keyStatuses[i].peekExtendedStatus());
  Serial.println();    
  for (int i=0;i<NUM_FADERS;i++)
    Serial.printf("%2d ", touchADCtask.keyStatuses[i].peekExtendedStatus());
  Serial.println();    
  */
}
//================================================================

//================================================================
//         888          888                        
//         888          888                        
//         888          888                        
//     .d88888  .d88b.  88888b.  888  888  .d88b.  
//    d88" 888 d8P  Y8b 888 "88b 888  888 d88P"88b 
//    888  888 88888888 888  888 888  888 888  888 
//    Y88b 888 Y8b.     888 d88P Y88b 888 Y88b 888 
//     "Y88888  "Y8888  88888P"   "Y88888  "Y88888 
//                                             888 
//                                        Y8b d88P 
//                                         "Y88P"  
//  
char dbgBuffer[200];
bool dbgWritten;

void  dw(int p, int v) { digitalWrite(p,v); }
void dlus(uint32_t t) { delayMicroseconds(t); }
#define noDBG_SERIAL Serial8

#if defined(DBG_SERIAL)  
void sb(uint8_t b) { DBG_SERIAL.write(b); }
#else
void sb(uint8_t b) {}
#endif // defined(DBG_SERIAL)  

#define WIRE1_HARDWARE LPI2C3_
#define WIRE1_IRQNUM IRQ_LPI2C3
#define WIRE_DUMP(hw) \
  WIRE_ITEM(hw,MSR) 

static void dumpWire1(void)
{
#define WIRE_ITEM(hw,reg) Serial.printf(#hw  #reg ": %08X\n", hw##reg);
  WIRE_DUMP(WIRE1_HARDWARE)
#undef WIRE_ITEM 
  Serial.printf("IRQ priority: %d\n", NVIC_GET_PRIORITY(WIRE1_IRQNUM));
  //Serial.printf("Master1 state: %d; error: %d\n", Master1.state, Master1.error());
}

bool enableADCprint;
//================================================================
//                                                        888             
//                                                        888             
//                                                        888             
//    888d888 .d88b.   .d88888 888  888  .d88b.  .d8888b  888888 .d8888b  
//    888P"  d8P  Y8b d88" 888 888  888 d8P  Y8b 88K      888    88K      
//    888    88888888 888  888 888  888 88888888 "Y8888b. 888    "Y8888b. 
//    888    Y8b.     Y88b 888 Y88b 888 Y8b.          X88 Y88b.       X88 
//    888     "Y8888   "Y88888  "Y88888  "Y8888   88888P'  "Y888  88888P' 
//                         888                                            
//                         888                                            
//                         888                                            
//
//! queue a request for the supervisor task to process a main LCD touch
WHICHMEM
InterTaskRequest& SuperTask::updateMainTouch(InterTaskRequest& req, GTPoint& touchPoint, TickType_t timeout)
{
  requestPayload payload{&SuperTask::doUpdateMainTouch, &touchPoint};
  RequestQueue<SuperTask, requestPayload>::queueEntry entry{&req,payload};

  reqQueue.request(entry, timeout);

  return req;
}

//! start UI executing a main LCD touch message
WHICHMEM
InterTaskRequest::Result SuperTask::doUpdateMainTouch(void* pGTPoint)
{
  GTPoint& lastTouch = *((GTPoint*) pGTPoint);
  Trigger trigger{.type    = Trigger::eTriggerType::touchPoint, 
                  .trigger = { .touchPoint = lastTouch }};

  ui.update(trigger);
  //Serial.printf("[%d]: %d, %d (%d)\n", touchTask.lastTouchTime, lastTouch.x, lastTouch.y, lastTouch.reserved);
 
  return InterTaskRequest::Result::done;
}

//! start UI executing a control touch message
WHICHMEM
InterTaskRequest::Result SuperTask::doTouchChange(void* pTouch)
{
  Trigger trigger{.type    = Trigger::eTriggerType::pTouchStatus, 
                  .trigger = { .pTouchStatus = (TouchStatus*) pTouch }};

  ui.update(trigger);
 
  return InterTaskRequest::Result::done;
}

//! start UI executing a button change message
WHICHMEM
InterTaskRequest::Result SuperTask::doButtonChange(void* pButtonWithLED)
{
  Trigger trigger{.type    = Trigger::eTriggerType::pButtonWithLED, 
                  .trigger = { .pButtonWithLED = (ButtonWithLED*) pButtonWithLED }};

  ui.update(trigger);
 
//  ButtonWithLED& but = *((ButtonWithLED*) pButtonWithLED);
//  if (but.isChangedStatus())
//    Serial.printf("%s status: %d\n", but.name(), (int) but.peekExtendedStatus());

  return InterTaskRequest::Result::done;
}

//----------------------------------------------------------------
/**
 * Queue a request for the supervisor task to process a SmartKnob report.
 * This is guaranteed to have changed from the previous value.
 */
//!
WHICHMEM
InterTaskRequest& SuperTask::sendSmartKnobReport(InterTaskRequest& req, SmartKnobReport& SKreport, TickType_t timeout)
{
  requestPayload payload{&SuperTask::doProcessSmartKnob, &SKreport};
  RequestQueue<SuperTask, requestPayload>::queueEntry entry{&req,payload};

  reqQueue.request(entry, timeout);

  return req;
}

//! execute a SmartKnob change message
WHICHMEM
InterTaskRequest::Result SuperTask::doProcessSmartKnob(void* pSKreport)
{
  SmartKnobReport& skReport = *((SmartKnobReport*) pSKreport);
lastSKreport = skReport;
SKcount++;

  if (ui.ownsSmartKnob)
  {
    Trigger trigger{.type    = Trigger::eTriggerType::SKreport, 
                    .trigger = { .SKreport = skReport }};

    ui.update(trigger);
  }
  else
  {
      if (skReport.isInteger)
      {
        if (skReport.max != 255) // don't use fine values for flipping UI
        {
// Serial.printf("[%lu] : Position: %d\n", skReport.ms, skReport.position);
// Serial.printf("[%lu] SK: ", millis());
          flipper.flipTo(skReport.position % MAIN_UI_MainFlipLimit);
        }
      }
      //else
      //  Serial.printf("[%lu] : Position: %.3f\n", skReport.ms, skReport.sub_position);
  }

  return InterTaskRequest::Result::done;
}

//================================================================
//                                                     888888b.            888    888                     
//                                                     888  "88b           888    888                     
//                                                     888  .88P           888    888                     
//    88888b.   .d88b.  888  888  888  .d88b.  888d888 8888888K.  888  888 888888 888888 .d88b.  88888b.  
//    888 "88b d88""88b 888  888  888 d8P  Y8b 888P"   888  "Y88b 888  888 888    888   d88""88b 888 "88b 
//    888  888 888  888 888  888  888 88888888 888     888    888 888  888 888    888   888  888 888  888 
//    888 d88P Y88..88P Y88b 888 d88P Y8b.     888     888   d88P Y88b 888 Y88b.  Y88b. Y88..88P 888  888 
//    88888P"   "Y88P"   "Y8888888P"   "Y8888  888     8888888P"   "Y88888  "Y888  "Y888 "Y88P"  888  888 
//    888                                                                                                 
//    888                                                                                                 
//    888                                                                                                 
//
TouchStatus powerButton;
static bool hadLongPress = false, canPowerOff = false;

WHICHMEM
void pollPowerButton(void)
{
  powerButton = !GET_BIT(SOFT_POWER);
  bool isChanged = powerButton.isChangedStatus();
  TouchStatus::eStatus e = powerButton.getExtendedStatus();

  if (isChanged)
  {
//Serial.printf("Power button status is %d\n", e);

    switch (e)
    {
      default:
        break;

      case TouchStatus::eStatus::JUST_UNLATCHED:
        if (canPowerOff)
        {
          hadLongPress = true;
          SET_BIT(POWER_LED,0); // clear power LED B.1 output
          Serial.print("Release to power off");
        }
        break;

      case TouchStatus::eStatus::JUST_OFF:
        superTask.flipper.flipTo();
        break;

      case TouchStatus::eStatus::OFF: // released after power-up etc.
        if (hadLongPress)
        {
          superTask.requestPowerOff();
          hadLongPress = false; // do it once only!
        }
        break;
    }
  }

  // not entirely certain if button comes up 
  // in "off" state, so we have to poll this 
  if (!canPowerOff && TouchStatus::eStatus::LATCHED == e)
  {
    canPowerOff = true;
    SET_BIT(POWER_LED,1); // set power LED B.1 output
  }
}

void SuperTask::powerOff(void)
{
  Serial.print(" ... ");
  vTaskDelay(250);

  Serial.print("regulators ... ");
  digitalWriteFast(REG_EN, arduino::LOW); // regulators off
  vTaskDelay(50);

  Serial.print("6V ... ");
  digitalWriteFast(EN_6V, arduino::LOW); // 6V supply off
  vTaskDelay(1);

  Serial.print("shutdown! ");
  
  elapsedMillis em = 0;
  int state = 0;
  for (int i=0;i<10;i++) // have seen it need 4 tries :(
  {
    state = 0;
    em = 0;
    while (state>=0)
    {
      switch (state)
      {
        case 3:
        case 0:
          Serial.print('\'');
          SET_BIT(TOGGLE_POWER, 1); // shutdown!
          state++;
          break;
        
        case 1:
          if (em > 30) // still alive ?!
          {
            Serial.print(" #");
            state++;
          }
          break;
          
        case 4:
          state = -10;
        case 2:   
          Serial.print('.');
          SET_BIT(TOGGLE_POWER, 0); // try again
          state++;
          break;
      }
      vTaskDelay(3);
    }
  }
  
/*
          SET_BIT(TOGGLE_POWER, 1); // shutdown!
          for (int i=0;i<100;i++)
          {
            Serial.print('.');
            vTaskDelay(10);
          }
*/           
}


void SuperTask::rearmPowerButton(void)
{
  powerButton.setLatch(true);
  canPowerOff = false; // next poll will turn LED back on
  powerOffRequested = false;
}

//                           d8b          888      .d8888b.  8888888b.  
//                           Y8P          888     d88P  Y88b 888  "Y88b 
//                                        888     888    888 888    888 
//    88888b.d88b.   8888b.  888 88888b.  888     888        888    888 
//    888 "888 "88b     "88b 888 888 "88b 888     888        888    888 
//    888  888  888 .d888888 888 888  888 888     888    888 888    888 
//    888  888  888 888  888 888 888  888 888     Y88b  d88P 888  .d88P 
//    888  888  888 "Y888888 888 888  888 88888888 "Y8888P"  8888888P"  
// 
/**
 * Tell relevant tasks they should send output to MIDI task.
 * This is called on UI switch, and the begin() method should request
 * the tasks to make any required changes. As they don't know when they
 * exit, we have to deal with that here.
 */
WHICHMEM
bool SuperTask::sendMIDI(bool b)
{
  bool result = sendingMIDI();

  FaderMonsterTask::sendMIDI(b); // keep our own record
  touchTask.sendMIDI(b);
  smartKnobTask.sendMIDI(b);

  if (result && !b) // stopping MIDI
  {
    //smartKnobTask.popConfig(generalRequest); // UI will have pushed to "pitch bend"
Serial.println("pop");
  }

  return sendingMIDI();
} 


/**
 * Process the supervisor task's UI (main LCD).
 * \return true if extra delay might be wanted, e.g. if screen update was requested
 */
WHICHMEM
bool SuperTask::processUI(void)
{
  bool wait = true;

  // test of changing UI classes on the fly
  if (flipper.getFlip() // set by power button brief press, call to flipTo(n), pushUI() or popUI()
   && !ui.isPushResult()) // can't flip yet, we have a pending result to use
  {
    flipper.doFlip(); // this is kinda important! Sets new UI number from target

    bool stopSendingMIDI = touchTask.sendingMIDI(); // see if UI is sending MIDI now
    bool setDefaultNavs = true;

    touchADCtask.tuningPedal = false; // assume this
    switch (flipper.getWhich())
    {
      case MAIN_UI_MainFlipLimit:
      default:
        flipper.flipTo(0,true);
        flipper.doFlip();
        // fall through

      case MAIN_UI_MainColourPicker:
        new(_ui.space) MainColourPicker; // placement new
        break;
//*
      case MAIN_UI_MainTestRects:
        new(_ui.space) MainTestRects; 
        break;
//*/
      case MAIN_UI_MainSceneFiler:
        sprintf(headerText,"Select: ");
        new(_ui.space) MainSceneFiler; 
        break;

      case MAIN_UI_MainQwerty:
        if (0 == headerText[0])
          sprintf(headerText,"Enter Stuff!");
        new(_ui.space) MainQwerty; 
        break;

      case MAIN_UI_MainConfirm:
        if (0 == headerText[0])
          sprintf(headerText,"Confirm Stuff!");
        new(_ui.space) MainConfirm;
        setNavColours(xGREY, xGREEN, xRED, xGREY);
        setDefaultNavs = false;
        break;

      case MAIN_UI_MainExprTune:
        new(_ui.space) MainExprTune; 
        touchADCtask.tuningPedal = true;
        break;

      case MAIN_UI_MainSceneLoad:
        new(_ui.space) MainSceneLoad; 
        break;

      case MAIN_UI_MainMIDIsettings:
        new(_ui.space) MainMIDIsettings; 
        break;

      case MAIN_UI_MainXYcontrol:
        new(_ui.space) MainXYcontrol; // begin() will start sending MIDI...
        stopSendingMIDI = false;      // ...don't stop it!
        if (flipper.couldPop())
          setNavColours(xGREY, xGREY, -1, xGREY); 
        else
          setNavColours(-1, -1, xGREY, xGREY); 
        setDefaultNavs = false;
        break;
    }
// Serial.printf("[%u] Begin UI %d\n", micros(), whichUI);
    ui.begin(mainLCDtask.getSprite(), faderMonsterSettings.mainColours);
    if (stopSendingMIDI)
      sendMIDI(false);
    if (setDefaultNavs)
      setNavColours(-1, -1, xGREY, -1);
  }

  // we're responsible solely for the UI - real-time MIDI etc.
  // is dealt with separately by a high-priority task
  [[maybe_unused]] uint32_t pollInterval = ui.poll(); // allow UI to do internally-timed stuff
//static UIclass::State lastState{-1}; if (ui.state != lastState)  { Serial.println((int) ui.state); lastState = ui.state; }
  switch (ui.state)
  {     
      case UIclass::State::accept:
      case UIclass::State::abandon:
/*
Serial.printf("%s '%s'\n", 
              UIclass::State::accept == ui.state ? "Accepted" : "Abandoned", 
              enteredText);
*/
        if (powerOffRequested)
        { 
          if (UIclass::UIshared::Reason::powerOff == UIclass::uiShared.reason)
            powerOff();
          else
            rearmPowerButton();            
        }
        // fall through
      case UIclass::State::reject: // UI didn't use it - can we?
      {
        Trigger theTrigger = ui.getCurrentTrigger();
        switch (theTrigger.type)
        {
          default:
            break;

          case Trigger::eTriggerType::pButtonWithLED:
          {
            ButtonWithLED& but = *theTrigger.trigger.pButtonWithLED;
//Serial.printf("button %d triggered; ", but.index);
            // react to a new press (it feels slow otherwise)
            // may need a clever strategy for long or double-presses
            if (but.isChangedStatus() && TouchStatus::eStatus::ON == but.getExtendedStatus())
            {
//Serial.printf("Button %d changed and ON; ui #%d; UI %s SmartKnob\n", but.index, flipper.getWhich(), ui.ownsSmartKnob?"owns":"does not own");
              switch (but.index)
              {
                default:
                  break;

                case BWL_NAV_OP_IDX:
                  if (flipper.getWhich() == MAIN_UI_MainXYcontrol && flipper.popUI())
                    sendMIDI(false);
                  break;

                case BWL_NAV_XY_IDX:
                  if (flipper.getWhich() != MAIN_UI_MainXYcontrol)
                    flipper.pushUI(MAIN_UI_MainXYcontrol);
                  break;

/*
 This is a bit rubbish. If we flip directly then tell the SmartKnob, 
 we get stale reports and a lot of flickering, often ending up on 
 the wrong UI screen. So for now we just force the SmartKnob position,
 expecting the new position to appear after a few stale reports. This 
 works, but it's very far from elegant...
*/                  
                case BWL_NAV_DN_IDX:
                  if (flipper.getWhich() < MAIN_UI_MainFlipLimit)
                  {
// Serial.printf("[%lu] DN: ", millis());
                    flipper.flipTo((flipper.getWhich() + MAIN_UI_MainFlipLimit - 1) % MAIN_UI_MainFlipLimit);
                  }
                  break;

                case BWL_NAV_UP_IDX:
                  if (flipper.getWhich() < MAIN_UI_MainFlipLimit)
                  {
// Serial.printf("[%lu] UP: ", millis());
                    flipper.flipTo((flipper.getWhich() + 1) % MAIN_UI_MainFlipLimit);
                  }
                  break;
              }
            }
//Serial.println();
          }
            break;
        }
      }
        ui.state = UIclass::State::done;
        // fall through
      case UIclass::State::done: // ready for a new trigger
        // poll for queued requests
        if (InterTaskRequest::Result::inactive == reqQueue.executeRequest(*this, 0))
            wait = true;
        break;

      case UIclass::State::none: // should never happen
      case UIclass::State::next: // can do next phase, if any
        ui.update({Trigger::eTriggerType::nextPhase});
        wait = false; // have probably changed state - loop quickly
        break;

      case UIclass::State::push:
        if (ui.writeToDisplay().isInactive()  // will change state for us, or not
         && UIclass::State::push != ui.state) // if not, was already busy
            wait = false; // active - wait for display task to finish
        break;

      case UIclass::State::busy:
        if (ui.writeFinished())
        {
//Serial.println("push done");
            wait = false;
        }
        break;
  }
  return wait;
}


//    888                            8888888888       
//    888                            888              
//    888                            888              
//    888  .d88b.   .d88b.  88888b.  8888888 88888b.  
//    888 d88""88b d88""88b 888 "88b 888     888 "88b 
//    888 888  888 888  888 888  888 888     888  888 
//    888 Y88..88P Y88..88P 888 d88P 888     888  888 
//    888  "Y88P"   "Y88P"  88888P"  888     888  888 
//                          888                       
//                          888                       
//                          888                       
//
extern FlexIOSPI SPIflex;
static char fileName[MAX_FILE_PATH+1];
uint8_t bits;
bool countBits;
int ADCcount;

WHICHMEM
void SuperTask::copyName(char* name)
{
    if (name != fileName)
        Settings::safe_strncpy(fileName, name, sizeof fileName - 1);
}


WHICHMEM
void SuperTask::loadSettings(char* name)
{
    copyName(name);
    mainLCDtask.loadSettings(saveSettingsRequest, fileName);
    doneFlags &= ~((1<<(NUM_POTS+1))-1); // clear the bottom 9 "done" flags
}


WHICHMEM
void SuperTask::saveSettings(char* name)
{
    copyName(name);
    mainLCDtask.saveSettings(saveSettingsRequest, fileName);
}
    

WHICHMEM
void SuperTask::renameSettings(FileMatch& fromTo)
{
    mainLCDtask.renameSettings(saveSettingsRequest, fromTo);
}


WHICHMEM
void SuperTask::deleteSettings(char* name)
{
    copyName(name);
    mainLCDtask.deleteSettings(saveSettingsRequest, fileName);
}


WHICHMEM
void SuperTask::loopFn(void)
{
  { // debug print of ADCs
    static elapsedMillis em;
    if (em >= 250)
    {
      em = 0;
      if (enableADCprint)
        PotsTask::printADCs();
    }
  }

  if (dbgWritten) // other task requested Serial output
  {
    dbgWritten = false;
    Serial.print(dbgBuffer);
  }

  // deal with power button
  pollPowerButton();
  if (powerOffRequested && MAIN_UI_MainConfirm != flipper.getWhich())
  {
    // always confirm for now; should be dependent on changed settings
    strcpy(headerText, "Power off?");
    strcpy(enteredText, "power off");
    UIclass::uiShared.setup(UIclass::UIshared::Reason::powerOff);
    flipper.pushUI(MAIN_UI_MainConfirm);
  }

  if (processUI())
    vTaskDelay(2);

  // deal with a string of commands all in one go,
  // unless an unrecognised command is given
  while (1)
  {
    bool exitWhile = false;
    int ch = Serial.read();
    switch (ch)
    {
      default:
        exitWhile = true;
        break; 

      case '0':
        StripTask::globalBright = -1;
        Serial.println("brightness: max");
        break; 

      case '1' ... '9':
        StripTask::globalBright = 9.0f * powf(1.45f,ch - '1'); // 9 to 175, geometric scale
        Serial.printf("brightness: %d (level %d, %.1f%%)\n", StripTask::globalBright, ch - '0', (float) StripTask::globalBright / 2.55f);
        break;        

      case 'c':
        if (InterTaskRequest::Result::failed == touchTask.requestCalibration(touchCalibrationRequest))
        {
          if (touchCalibrationRequest.isBusy())
            Serial.println("Calibration request pending!");
          else
            Serial.println("Calibration request failed (queue full?)");
        }          
        break;

      case 'q':
        {
          if (0 != touchTask.messagesWaiting())
            Serial.println("Touch task queue has item(s) pending");
          else
            Serial.println("Touch task queue is empty");
        }
        break;

      case 'x':
        touchCalibrationRequest.setInactive();
        break;

      case ' ':
        Serial.println();
        break;

      case 'd':
        {
          char ch2 = Serial.read();
          switch (ch2)
          {
            default:
              break;

            case 'i':
              dumpWire1();
              break;
          }
        }
      /*
        {
          DMAChannel& dma = SPIflex.getDMArx(); // only with debug change...
          Serial.printf("CSR: %08X\n", dma.TCD->CSR);
          Serial.printf("CR:  %08X\n", DMA_CR);
          Serial.printf("ES:  %08X\n", DMA_ES);
        }
          */
        break;

      case 'g':
        Serial.println();
        mainLCDtask.pauseOutput = false;
        mainLCDtask.stallCount++;
        break;

      case 'z':
        //mainLCDtask.zapScreen = true;
        PotsTask::potsToRaw();
        break;

      case 'p':
        enableADCprint = !enableADCprint;
        break;

      case 'j':
      {
        char n = Serial.read();
        if (n>0)
        {
          bool x = 'x' == n; // x for eXpression
          touchADCtask.expressionPedal.setExprMode(x);
          Serial.printf("Pedal set to %s mode\n", x?"expression":"switch");
        }
      }
        break;

      case 'e':
        if (0 == touchADCtask.enablePedalPrint)
          touchADCtask.enablePedalPrint = 100;
        else
          touchADCtask.enablePedalPrint = 0;
        break;

      case 's': // save scene
      {
        char num[4]; 
        int i;

        for (i=0;i<3;i++)
        {
          num[i] = Serial.read();
          if (num[i] < 32)
            break;
        }
        num[i] = 0; // terminate

        if ('!' == num[0])
          Settings::save(Serial, faderMonsterLast);
        else if (num[0] > 0)
        {
          sprintf(fileName, "s/scene-%s.csv", num);
          mainLCDtask.saveSettings(saveSettingsRequest, fileName);
        }
        else
          Settings::save(Serial, faderMonsterSettings);
      }
        break;

      case 'k': // set SmartKnob config
      {
        char n = Serial.read();

        switch (n)
        {
          case '0' ... '4':
            smartKnobTask.whichConfig = n - '0'; // hackety hack hack hack!
            smartKnobTask.setConfig(generalRequest, SmartKnobTask::configs[n-'0']);
            break;

          default:
            Serial.printf("Config %d\n", 
                          smartKnobTask.getConfig() // LED colour
                        );
        }
      }
        break;

      case 'l': // load scene
      {
        char num[4]; 
        int i;

        for (i=0;i<3;i++)
        {
          num[i] = Serial.read();
          if (num[i] < 32)
            break;
        }
        num[i] = 0; // terminate

        // request load and wait for it to complete
        sprintf(fileName, "s/scene-%s.csv", num);
        loadSettings(fileName);
      }
        break;

      case 't':
        printTaskStates();
        break;

      case 'u':
        printUIstate();
        break;

      case '.':
        countBits = !countBits;
        if (!countBits) bits = 0;
        break;

      case 'a':
        {
          int n = Serial.read();
          switch (n)
          {
            default:
              break;

            case '0':
            case '2':
            case '3':
            case '4':
            case '5':
              n = 1<<(n-'0');
              analogReadAveraging(n);
              Serial.printf("Analogue averaging set to %d\n", n);
              break;
          }
        } 
        ADCcount = 0;
        break;       
    }
    if (exitWhile)
      break;
  }

  if (touchCalibrationRequest.isFinished())
  {
    Serial.printf("Touch calibration %s after %uus; execution time was %uus\n",
            InterTaskRequest::Result::failed == touchCalibrationRequest.status
                ?"failed"
                :"done",
            touchCalibrationRequest.overallTime(),
            touchCalibrationRequest.executionTime());
    touchCalibrationRequest.setInactive();            
  }

  if (saveSettingsRequest.isFinished())
  {
    if (0 == (doneFlags & 0x1FF)) // only just loaded
    {
      Serial.printf("%s settings to '%s' %s after %uus; execution time was %uus\n",
              mainLCDtask.opIsSave?"Save":"Load",
              fileName,
              InterTaskRequest::Result::failed == saveSettingsRequest.status
                  ?"failed"
                  :"done",
              saveSettingsRequest.overallTime(),
              saveSettingsRequest.executionTime());
      if (mainLCDtask.opIsSave)
        doneFlags = UINT32_MAX; // all done
      else        
        doneFlags |= 0x100; // done the file load
    }
    else 
    {
      int i = random(NUM_POTS);
      uint8_t flag = 1<<i;
      if (0 == (doneFlags & flag))
      {
        if (InterTaskRequest::Result::failed != StripTask::getStripTask(i).tftColourChanged())
          doneFlags |= flag;
        Serial.printf("%d ... ", i);
      }      
      if (UINT32_MAX == doneFlags)
        Serial.println();
    }

    if (UINT32_MAX == doneFlags)
      saveSettingsRequest.setInactive();            
  }

  if (generalRequest.isFinished())
  {
    if (generalRequest.isFailed())
      Serial.printf("General-purpose request failed!\n");
    generalRequest.setInactive();            
  }
}


SuperTask superTask{"Super", 512, nullptr, 2, 
                    8 /* plenty of requests (?) */};

void SuperTask::run(void)
{
  Serial.printf("[%d]: started supervisor task\n", micros());

  // set up power button as a latching one; we only really care about the latch clear
  powerButton.setLatchTriggers(TouchStatus::eStatus::LONG_LONG, TouchStatus::eStatus::LONG);
  powerButton.setLatch(true); // start with it latched

  for (int i=0;i<200 && !mainLCDtask.tftInitComplete(); i++)
    vTaskDelay(10);

  // set the initial UI presentation on the display
  Serial.println("Init supervisor UI");
  new(_ui.space) MainColourPicker; // placement new
  ui.begin(mainLCDtask.getSprite(), faderMonsterSettings.mainColours);
  setNavColours(-1, -1, xGREY, -1);

  buttonWithLED_MAIN_FN.setPixel(xPURPLE);
  buttonWithLED_REAR_FN.setPixel(xPINK);

  isRunning = true;
  
  while (1)
  {
    static elapsedMillis em = 0;
    loopFn(); // includes some delay, unless UI is being drawn

    if (em >= 20)
    {
      em = 0;
      //if (countBits)
      //  bits++;
    }
  }
}

//================================================================
//                      888                      
//                      888                      
//                      888                      
//    .d8888b   .d88b.  888888 888  888 88888b.  
//    88K      d8P  Y8b 888    888  888 888 "88b 
//    "Y8888b. 88888888 888    888  888 888  888 
//         X88 Y8b.     Y88b.  Y88b 888 888 d88P 
//     88888P'  "Y8888   "Y888  "Y88888 88888P"  
//                                      888      
//                                      888      
//                                      888      
//
static void getSerialNumber(const usb_string_descriptor_struct&, char*);
WHICHMEM
void setup() 
{
  /*
  while (!Serial)
    ;
  Serial.println("\n#################################################");
#define DUMP(x) Serial.printf(#x ": %08X\n", (uint32_t) x)
  DUMP(&_estack);
  DUMP(&_ebss);
  DUMP(&_heap_start);
  DUMP(&_heap_end);
  DUMP(_g_current_heap_end);
#if defined(configTEENSY_HEAP_ALLOCATION)
  DUMP(_g_heap_start);
  DUMP(_g_heap_max);
#endif // defined(configTEENSY_HEAP_ALLOCATION)
  Serial.flush();
  Serial.println("#################################################");
//*/

  //------- early port expander stuff ------------------
  // some startup things are on the port expanders
  // do this before 6V, as it seems to power straight off sometimes!
  initDPEX();
  SET_BIT_NOW(ADCS_RESET, true);
  
  //--------- debug: shouldn't need Serial -------------
  // setup() never exits, so add braces to avoid eating stack
  {
    bool togl = true;
    while (!Serial) // flash power button LED until Serial connects
    {
      SET_BIT_NOW(POWER_LED, togl);
      togl = !togl;
      delay(100);
    }
    SET_BIT_NOW(POWER_LED, 0);
  }
    

  Serial.print("\n\n*************************************************************");
  Serial.printf("\n[%lu] Serial connected\n" __FILE_NAME__ "; Teensyduino %.2f; " __DATE__ " " __TIME__ "\n", micros(), (float) TEENSYDUINO / 100.0f);
  {
    superTask.oopsie = 2 != configTEENSY_HEAP_ALLOCATION;
    const char* stars = superTask.oopsie ? "!!!!!!!!!!!!!!!!" : "**";
    const char* hdr = superTask.oopsie ? "\n!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n" : "";
    Serial.printf("%s%s configTEENSY_HEAP_ALLOCATION = %d %s%s\n", hdr, stars, configTEENSY_HEAP_ALLOCATION, stars, hdr);
  }
  printSketchInfo();
  {
    char buf[30];
    getSerialNumber(usb_string_manufacturer_name, buf);
    Serial.print(buf);
    getSerialNumber(usb_string_product_name, buf);
    Serial.printf(" %s\n", buf);

    getSerialNumber(usb_string_serial_number, buf);
    Serial.printf("Teensy serial number is: %s\n", buf);

    printLibraryInfo();
  }

  //------- debug pins for scope -----------------------
  //*
  pinMode(DBG1, arduino::OUTPUT);
  pinMode(DBG2, arduino::OUTPUT);
#if defined(DBG_SERIAL)  
  DBG_SERIAL.begin(2'000'000);
  pinMode(34,arduino::INPUT);
#endif // defined(DBG_SERIAL)  
  pinMode(DBG3, arduino::OUTPUT);
  //*/--------------------------------------------------

  //------ MIDI serial ---------------------------------
  // Initialise here because the Rx pin is used for something else
#if !defined(DBG_SERIAL)
  MIDIbegin();
#endif // defined(DBG_SERIAL)

  //------------- power sequencing ---------------------
  // ensure regulators don't start when 6V is enabled...
  pinMode(REG_EN, arduino::OUTPUT);
  digitalWriteFast(REG_EN, arduino::LOW);

  // ...now enable 6V...
  pinMode(EN_6V, arduino::OUTPUT);
  digitalWriteFast(EN_6V, arduino::LOW); // first disable
  delay(5); // wait for it to stabilise (?)
  digitalWriteFast(EN_6V, arduino::HIGH); // then enable
  delay(25); // wait for it to stabilise (?)

  // ...and regulators
  pinMode(REG_EN, arduino::OUTPUT);
  digitalWriteFast(REG_EN, arduino::HIGH);
  delay(25); // wait for them to stabilise (?)
  //----------------------------------------------------

  // apply reset pulse to ADCs
  ADCsReset();

  // don't do this: the GT911 needs a specific sequence!
  // scribbleReset();

  //-------- switch display backlights off -------------
  pinMode(SCRIBBLE_BL, arduino::OUTPUT);
  digitalWriteFast(SCRIBBLE_BL, arduino::LOW);
  pinMode(MAINLCD_BL, arduino::OUTPUT);
  digitalWriteFast(MAINLCD_BL, arduino::LOW);
  

  //------------ create tasks --------------------------
  // hardware "server" tasks - independent of one another
  touchTask.create(); // creates task - doesn't start it
  touchADCtask.create();
  ringLEDsTask.create();
  scribbleTask.create();
  mainLCDtask.create();
  smartKnobTask.create();
  potsTask.create(); // need to be before...

  // "client" tasks
  StripTask::CreateTasks(); // ...the strip...
#if !defined(DBG_SERIAL)
  midiTask.create(); // ...and MIDI tasks
#endif // !defined(DBG_SERIAL)
  superTask.create();

  vTaskStartScheduler(); // start all tasks - the mayhem begins!
}


WHICHMEM
static void getSerialNumber(const usb_string_descriptor_struct& desc, char* sernum)
{
  const size_t len = desc.bLength/2-1;
  for (size_t i = 0; i < len; i++)
    sernum[i] = desc.wString[i];
  sernum[len] = 0;    
}

//================================================================
void loop() {} // keep Arduino happy

// Run a FaderMonsterTask
WHICHMEM
void taskRoot(void* pFaderMonsterTask)
{
  FaderMonsterTask& theTask = *((FaderMonsterTask*) pFaderMonsterTask);
  theTask.run();
}

extern "C" {
// copy strings into USB wide strings before USB starts:
void startup_middle_hook() __attribute__((noinline, section(".flashmem")));
void startup_middle_hook() {
  for (int i=0;i<MANUFACTURER_NAME_LEN && 0 != usb_string_manufacturer_name.wString[i];i++) 
    usb_string_manufacturer_name.wString[i] = ManufacturerName[i];
  for (int i=0;i<PRODUCT_NAME_LEN && 0 != usb_string_product_name.wString[i];i++) 
    usb_string_product_name.wString[i] = ProductName[i];
}
}