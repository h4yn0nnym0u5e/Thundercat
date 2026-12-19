#include "header.h"
#define WHICHMEM FLASHMEM

int StripTask::globalBright{18};

void StripTask::setDot(float value, uint32_t colour)
{
  if (0 == bright)
  {
    ring.clear();
  }
  else
  {
    const int firstLED = 12;

    if (value < -1.0f) value = -1.0f;
    if (value > +1.0f) value = +1.0f;

    value = value*(17*18 / 2 - 0.02f); // angle: ±152.8
    if (value < 0.0f)
      value += 360.0f; // 207.2 minimum

    /*
    if (echoOnce)
    {
      ring.debug = true;
      echoOnce = false;
    }
    */

    ring.setArc(18.0f*firstLED - 8.99f, 8*18+8.99f, TFT_BLACK);
    ring.setArc(18.0f*firstLED - 8.99f, value, colour, bright);
    ring.ensurePixelVisible(firstLED,colour);
    if (ring.debug)
      Serial.println();
    ring.debug = false;

    //ring.setPixel(10, keyStatuses[ring.ring]?xWHITE:TFT_BLACK,bright);
  }
}

//-------------------------------------------------------------------------
//         888 d8b                   888                   
//         888 Y8P                   888                   
//         888                       888                   
//     .d88888 888 .d8888b  88888b.  888  8888b.  888  888 
//    d88" 888 888 88K      888 "88b 888     "88b 888  888 
//    888  888 888 "Y8888b. 888  888 888 .d888888 888  888 
//    Y88b 888 888      X88 888 d88P 888 888  888 Y88b 888 
//     "Y88888 888  88888P' 88888P"  888 "Y888888  "Y88888 
//                          888                        888 
//                          888                   Y8b d88P 
//                          888                    "Y88P"  
//
// Functions to deal with scribble display
// Now dealt with in the UI module, according to whichever UI
// class has been loaded. Makes it "easy" to switch the display
// when a touch sensor triggers...
InterTaskRequest::Result StripTask::doPotChange(void* pNothing)
{
    setDotCurrent();

    Trigger trigger{.type    = Trigger::eTriggerType::potValue, 
                    .trigger = { .potValue = pot.getCurrent() }};
    ui.update(trigger);

    return InterTaskRequest::Result::done;
}    


InterTaskRequest::Result StripTask::doFaderChange(void* pNothing)
{
    Trigger trigger{.type    = Trigger::eTriggerType::faderValue, 
                    .trigger = { .faderValue = fader.getCurrent() }};

    if (fabs(trigger.trigger.faderValue - lastFader) > 0.001f)
    {
      ui.update(trigger);
      lastFader = trigger.trigger.faderValue;
    }

    return InterTaskRequest::Result::done;
}    


InterTaskRequest::Result StripTask::doKeyChange(void* pButtonWithLED)
{
    ButtonWithLED& theKey = *(ButtonWithLED*) pButtonWithLED;
    theKey.setBrightness(theKey.isActive()?255:112);

    Trigger trigger{.type    = Trigger::eTriggerType::pButtonWithLED, 
                    .trigger = { .pButtonWithLED = &theKey }};
            
/*
if (theKey.isChangedStatus())
{
  Serial.printf("%08X, %08X, %08X; %s status: %d\n", 
          (uint32_t) &button,
          (uint32_t) pButtonWithLED,
          (uint32_t) &theKey,
          theKey.name(), (int) theKey.getExtendedStatus());
}
//*/
    ui.update(trigger);

    return InterTaskRequest::Result::done;
}

/**
 * Use a change in pot of fader touch to flip the scribble UI.
 * 
 * Note that this implementation requires a very specific set of enum
 * values to work as-is. This is to keep the logic and code simple for
 * the time being; adding options will just need more flags, or
 * more complex code.
 * 
 * We expect neither, one or both of the touches to be active, so
 * we need to cater for four UI settings.
 */
WHICHMEM
InterTaskRequest::Result StripTask::doTouchChange(void* pTouchStatus)
{
    TouchStatus& theTouch = *(TouchStatus*) pTouchStatus;
    int touched = flipper.getTarget(); //whichUI;
    if (touched < 0) touched = flipper.getWhich();

    // Distinguish fader and pot touches
    if (pTouchStatus == &potTouch)
    {
      ring.setPixel(10, theTouch?xWHITE:xBLACK,bright);
      if (theTouch.isActive())
        touched |=  SCRIBBLE_UI_ScribblePotPie;
      else
        touched &= ~SCRIBBLE_UI_ScribblePotPie;
    }
    else if (pTouchStatus == &faderTouch)
    {
      uint32_t colour = xBLACK;

      switch (theTouch.getExtendedStatus())
      {
        default:
          break;

        case TouchStatus::eStatus::ON:
        case TouchStatus::eStatus::JUST_OFF:
        case TouchStatus::eStatus::JUST_OFF_LONG:
        case TouchStatus::eStatus::LONG:
          colour = xBLUE;
          break;

        case TouchStatus::eStatus::DOUBLE:
        case TouchStatus::eStatus::SHORT_LONG:
        case TouchStatus::eStatus::LONG_SHORT:
        case TouchStatus::eStatus::LONG_LONG:
        case TouchStatus::eStatus::JUST_LATCHED:
          colour = xGREEN;
          break;

        case TouchStatus::eStatus::LATCHED:
          colour = xYELLOW;
          break;

        case TouchStatus::eStatus::JUST_UNLATCHED:
          colour = xRED;
          break;
      }

      ring.setPixel(10, colour, bright);
      if (theTouch.isActive())
        touched |=  SCRIBBLE_UI_ScribbleFaderBar;
      else
        touched &= ~SCRIBBLE_UI_ScribbleFaderBar;
    }

    switch (touched)
    {
      default: break;
      case SCRIBBLE_UI_ScribbleThreePart:
        if (SCRIBBLE_UI_ScribbleThreePart != flipper.getTarget()) 
          flipper.setTimer(LAZY_FLIP_TIME_MS);
      case SCRIBBLE_UI_ScribbleTwoPart:
      case SCRIBBLE_UI_ScribbleFaderBar:
      case SCRIBBLE_UI_ScribblePotPie:
      {
//        int oldTarget = targetUI;
        flipper.flipTo(touched);
// if (1==num && flipui && oldTarget != targetUI)
//  Serial.printf("[%lu] flip to %d ... \n",micros(), touched);
      }
        break;
    }

    Trigger trigger{.type    = Trigger::eTriggerType::pTouchStatus, 
                    .trigger = { .pTouchStatus = &theTouch }};
    ui.update(trigger);

    return InterTaskRequest::Result::done;
}    


WHICHMEM
InterTaskRequest::Result StripTask::doTFTcolourChange(void* pNothing)
{
  ui.begin(scribble, cfg.scribble, num); // update display
  setDotCurrent(); // and ring
  setKeyColour();

  return InterTaskRequest::Result::done;
}    


WHICHMEM
InterTaskRequest::Result StripTask::doSettingsChange(void* pNothing)
{
  ui.begin(scribble, cfg.scribble, num); // update display
  setDotCurrent(); // and ring
  setKeyColour();

  return InterTaskRequest::Result::done;
}    



//-------------------------------------------------------------------------
//    888                      888      
//    888                      888      
//    888                      888      
//    888888  8888b.  .d8888b  888  888 
//    888        "88b 88K      888 .88P 
//    888    .d888888 "Y8888b. 888888K  
//    Y88b.  888  888      X88 888 "88b 
//     "Y888 "Y888888  88888P' 888  888 
//
void StripTask::run(void)
{
  ring.clear();
  ring.setPattern(cfg.ringLEDs.pattern.getPointer()); // null pointer is OK here

  // test of touch latching
  //faderTouch.setLatchTriggers(TouchStatus::eStatus::LONG, TouchStatus::eStatus::LONG);

  // for now, make background and text colours out of foreground:
  cfg.scribble.bg  = TFT_eSPI::alphaBlend( 70, cfg.scribble.fg, TFT_BLACK);
  cfg.scribble.txt = TFT_eSPI::alphaBlend( 80, cfg.scribble.fg, TFT_WHITE);
                                            /* / 255 */
  
  // wait for display init to be finished
  while (!ScribbleTask::tftInitComplete())
    vTaskDelay(5);

  // create sprite buffer in PSRAM
  int w, h;
  scribble.getTFTarea(w,h);
  scribble.createInPSRAM(true);
  taskENTER_CRITICAL();
  scribble.createSprite(w,h);
  taskEXIT_CRITICAL();
                
  // basic settings
  scribble.setSpriteSwapBytes(false);
  scribble.setFreeFont(&FONT_DP);
  scribble.setTextColor(cfg.scribble.txt, cfg.scribble.bg, true);

  // wait for main LCD task to load settings
  for (int i=0;i<30;i++)
  {
    if (mainLCDtask.tftInitComplete())
      break;
    vTaskDelay(10);
  }
  
  setKeyColour(); // may cheat if not yet set by chooser

  // set the initial UI presentation on the display
  switch (num)
  {
    default:
      new(_ui.space) ScribbleThreePart; // placement new
      flipper.flipTo(SCRIBBLE_UI_ScribbleThreePart);
      flipper.doFlip();
      break;
/*
    case 1:
      new(_ui.space) ScribbleFaderBar; 
      break;

    case 3:
      new(_ui.space) ScribbleTestRects; 
      break;

    case 2:
    case 5:
      new(_ui.space) ScribblePotPie; 
      break;

    case 0:
    case 6:
    case 7:
      new(_ui.space) ScribblePotArc; 
      break;
*/      
  }
  ui.begin(scribble, cfg.scribble, num);
  
  // we're responsible solely for the UI - real-time MIDI etc.
  // is dealt with separately by a high-priority task
  while (1)
  {
    bool wait = true;

    // see if we need to change the UI appearance
    if (flipper.getFlip())
    {
      bool flipStillNeeded = false; // usually...
      switch (flipper.getTarget())
      {
        default:
        case SCRIBBLE_UI_ScribbleTestRects: new(_ui.space) ScribbleTestRects; break;
        case SCRIBBLE_UI_ScribbleFaderBar:  new(_ui.space) ScribbleFaderBar;  break;
        case SCRIBBLE_UI_ScribblePotPie:    new(_ui.space) ScribblePotPie;    break;
        case SCRIBBLE_UI_ScribblePotArc:    new(_ui.space) ScribblePotArc;    break;
        case SCRIBBLE_UI_ScribbleTwoPart:   new(_ui.space) ScribbleTwoPart;   break;

        case SCRIBBLE_UI_ScribbleThreePart:
          //if (flipTimer >= LAZY_FLIP_TIME_MS)
          if (flipper.timerExpired())
            new(_ui.space) ScribbleThreePart;
          else
            flipStillNeeded = true;
          break;
      }

      if (!flipStillNeeded)
      {
        flipper.doFlip();
        ui.begin(scribble, cfg.scribble, num);
// if (1==num) Serial.printf("[%lu] done\n", micros());
      }
    }

    [[maybe_unused]] uint32_t pollInterval = ui.poll(); // allow UI to do internally-timed stuff
    switch (ui.state)
    {
        case UIclass::State::reject:
        case UIclass::State::accept:
        case UIclass::State::abandon:
          ui.state = UIclass::State::done;
        case UIclass::State::done: // ready for a new trigger
            // poll for queued requests
            if (InterTaskRequest::Result::inactive == reqQueue.executeRequest(*this, 10))
                wait = false; // already waited 10 ticks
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
                wait = false;
            break;
    }

    // see if brightness needs changing
    if (bright != globalBright)
    {
        bright = globalBright;
        setDotCurrent();
    }

    // Serial.printf("%u: ring task; bits: %02X\n", xTaskGetTickCount(), bits);
    uint8_t mask = bits & (1<<(NUM_POTS - 1 - num));
    ring.setPixel(9,mask?cfg.ringLEDs.colour:TFT_BLACK,bright);

    if (wait) // poll until scribble finishes display write
        vTaskDelay(2);        
  }    
}


// We want multiple copies of this, so actually 
// generate them in setup(), by calling this (just once!):
StripTask* StripTask::tasks[NUM_POTS];
WHICHMEM
void StripTask::CreateTasks(void)
{
    char buffer[5+10+1]; // max configMAX_TASK_NAME_LEN, really
    int keySwIdx = BWL_KEYSW1_IDX;

    for (int i=0;i<COUNT_OF(StripTask::tasks);i++)
    {
        TFT_eSPI& tft = ScribbleTask::getTFT(i); 
        TFT_eSprite& scribble = *(new TFT_eSprite{&tft});

        // create an instance of the StripTask class
        tasks[i] = new StripTask{"<strip>", 512, nullptr, 2,   // base task stuff
                    i, // strip number
                    8, // request queue length - just a guess
                    rings,               // task-specific stuff
                    potsTask.getPot(i), potsTask.getFader(i), 
                    TouchTask::keyStatuses[i], TouchADCtask::keyStatuses[i],
                    scribble,
                    *ButtonsWithLEDs[keySwIdx+i], 
                    faderMonsterSettings.stripsConfig.colours[i]}; 

        // now create the FreeRTOS task to run it
        sprintf(buffer, "Strip%d", i+1);  // give it...
        tasks[i]->create(buffer);       // ...a unique name

        // Tell the pots task that we want to 
        // know about changes on a specific pot
        potsTask.setOwner(tasks[i], i);

        // use pattern on some rings
        if (i>99) // none of them for now!
            tasks[i]->useRingPattern = true;
    }
}
