#include "header.h"

#define WHICHMEM FLASHMEM

//------------------------------------------------------------------
// create a static string (character array) in Flash
#define PROGSTRING(pfx,n,s) PROGMEM static const char pfx##n[]{s};

#define MIDI_SOURCES \
    MIDI_SOURCE(0, "Pot") \
    MIDI_SOURCE(1, "Fader") \
    MIDI_SOURCE(2, "Button") \
    MIDI_SOURCE(3, "Pedal") \
    MIDI_SOURCE(4, "SmartKnob") \
    MIDI_SOURCE(5, "Touch X") \
    MIDI_SOURCE(6, "Touch Y") 

#define MIDI_SOURCE(n,s) PROGSTRING(midisrc_,n,s)
MIDI_SOURCES
#undef MIDI_SOURCE

#define MIDI_SOURCE(n,s) midisrc_##n,
static const char* const MIDIsourceNames[] PROGMEM = 
{
MIDI_SOURCES
};
#undef MIDI_SOURCE
//------------------------------------------------------------------
#define MIDI_CONTROL(enm,txt,num) PROGSTRING(midictl_,num,#txt)
MIDI_CONTROLS
#undef MIDI_CONTROL    


#define MIDI_CONTROL(enm,txt,num) midictl_##num,
const char* const MIDIcontrolNames[] PROGMEM =
{
    MIDI_CONTROLS
};
#undef MIDI_CONTROL    
//------------------------------------------------------------------

DMAMEM PB_SmartKnobConfig UIsmartConfig;

/**
 * Shared UI structure, used when flipping 
 * between UI classes
 */
/* static */ UIclass::UIshared UIclass::uiShared; // defaults in class declaration
//==================================================================
//
//     .d888 888 d8b                                             
//    d88P"  888 Y8P                                             
//    888    888                                                 
//    888888 888 888 88888b.  88888b.   .d88b.  888d888 .d8888b  
//    888    888 888 888 "88b 888 "88b d8P  Y8b 888P"   88K      
//    888    888 888 888  888 888  888 88888888 888     "Y8888b. 
//    888    888 888 888 d88P 888 d88P Y8b.     888          X88 
//    888    888 888 88888P"  88888P"   "Y8888  888      88888P' 
//                   888      888                                
//                   888      888                                
//                   888      888                                
//
WHICHMEM
void UIsimpleFlipper::flipTo(int ui /* -1 */, bool force /* false */)
{
    // make a valid UI number
    if (ui < 0)
        ui = whichUI+1;
    ui = ui % UI_COUNT;

    // flip if needed
    if (ui != whichUI) // asking to change
    { 
        if (flipUI(force)) targetUI = ui;
    } 
    else // asking to stay the same, so...
    {
        flipui = false; // ...cancel any pending flippage!
        targetUI = -1;  // any subsequent flip is a new target
    }
}

WHICHMEM
void UIstackedFlipper::pushUI(int ui)
{
  if (UIstackIndex < MAIN_UI_STACK_SIZE)
  {
    stack[UIstackIndex] = {whichUI};
    UIstackIndex++;
    flipTo(ui, true);
// Serial.printf("[%u] UI push %d\n", micros(), targetUI);
  }
}


WHICHMEM
bool UIstackedFlipper::popUI(void)
{
  bool result = false;
  if (UIstackIndex > 0)
  {
    UIstackIndex--;
    flipTo(stack[UIstackIndex].uiNum, true);
// Serial.printf("[%u] UI pop %d\n", micros(), targetUI);
    result = true;
  }

  return result;
}
//==========================================================================
//
//    888     888 8888888         888                            
//    888     888   888           888                            
//    888     888   888           888                            
//    888     888   888   .d8888b 888  8888b.  .d8888b  .d8888b  
//    888     888   888  d88P"    888     "88b 88K      88K      
//    888     888   888  888      888 .d888888 "Y8888b. "Y8888b. 
//    Y88b. .d88P   888  Y88b.    888 888  888      X88      X88 
//     "Y88888P"  8888888 "Y8888P 888 "Y888888  88888P'  88888P' 
// 
WHICHMEM
void UIclass::drawHeader(const char* txt, int r /* -1 */)
{
    // draw heading
    if (r <= 0)
    { 
        pSprite->fillRect(0,0,pSprite->width(), TITLE_HEIGHT, TFT_BLACK);
        drawHeaderText(txt);
    }
    else
    { 
        pSprite->fillRoundRect(0,0,pSprite->getViewportWidth(), TITLE_HEIGHT, r, TFT_BLACK);
        pSprite->fillRect(0,TITLE_HEIGHT-r,pSprite->getViewportWidth(), r, TFT_BLACK);
        drawHeaderText(txt, 2+r*3/4);
    }

}

WHICHMEM
void UIclass::drawHeaderText(const char* txt, int x, int y)
{
    FontSetter::loadFont(*pSprite, FontSetter::TITLE_BAR);
    pSprite->setTextColor(colours.fg, TFT_BLACK, true);
    pSprite->setTextDatum(TL_DATUM);
    pSprite->drawString(txt,x,y);
} 

WHICHMEM
void UIclass::shadeArea(int x, int y, int w, int h, uint16_t colour, uint8_t start, uint8_t end, bool vertical)
{
    // uint16_t alphaBlend(uint8_t alpha, uint16_t fgc, uint16_t bgc); // alpha=0 => all bgc
    float alpha = start, delta = end-start;
    if (vertical)
    {
        delta /= h;
        while (h)
        {
            uint8_t b = (uint8_t) alpha;
            for (int i=0;i<w;i++)
            {
                uint16_t newColour = TFT_eSPI::alphaBlend(b, colour, pSprite->readPixel(x+i,y));
                pSprite->drawPixel(x+i,y,newColour);
            }
            h--;
            y++;
            alpha += delta;
        }
    }
    else
    {
        delta /= w;
        while (w)
        {
            uint8_t b = (uint8_t) alpha;
            for (int i=0;i<h;i++)
            {
                uint16_t newColour = TFT_eSPI::alphaBlend(b, colour, pSprite->readPixel(x,y+i));
                pSprite->drawPixel(x,y+i,newColour);
            }
            w--;
            x++;
            alpha += delta;
        }
    }
}


WHICHMEM
void UIclass::shadeXY(int x, int y, int w, int h, uint16_t colour0, uint16_t colourX, uint16_t colourY)
{
    int xr = x+w-1;
    // start by drawing left and right end gradients
    pSprite->fillRectVGradient(x,0,1,h, colourY, colour0);
    uint16_t colourMax = colourX + colourY; // this may fail spectacularly!
    pSprite->fillRectVGradient(xr,0,1,h, colourMax, colourX);

    int yo = 0;
    while (yo < h)
    {
        // get left and right colours of next line
        uint16_t colourL = pSprite->readPixel(x, y+yo),
                 colourR = pSprite->readPixel(xr,y+yo);

        // expand height until we find a different colour                 
        int yh = 1;
        while (colourL == pSprite->readPixel(x, y+yo+yh)
            && colourR == pSprite->readPixel(xr,y+yo+yh)
            && yo+yh < h) 
            yh++;
        
        // fill a band of gradient
        pSprite->fillRectHGradient(x,y+yo,w,yh, colourL, colourR);

        yo += yh;
    }
}

WHICHMEM
static void _arrowH(TFT_eSprite* pSprite, int xs, int ys, int w, uint16_t colour)
{
    int HEAD_LEN{15}, HEAD_H2{5};
    if (w >= 0)
    {
        pSprite->fillRect(xs,ys-1,w-HEAD_LEN+1,3,colour);
        pSprite->fillTriangle(xs+w-HEAD_LEN,ys+HEAD_H2,xs+w,ys,xs+w-HEAD_LEN,ys-HEAD_H2, colour);
    }
    else
    {
        pSprite->fillRect(xs+HEAD_LEN-1,ys-1,w-HEAD_LEN+1,3,colour);
        pSprite->fillTriangle(xs,ys+HEAD_H2,xs+HEAD_LEN,ys,xs+HEAD_LEN,ys-HEAD_H2, colour);
    }
}

WHICHMEM
void UIclass::arrowH(int xs, int ys, int w, uint16_t colour) { _arrowH(pSprite, xs,ys,w,colour); }

/**
 * Return true if trigger is a touch at a new point, or an un-touch,
 * or the previous trigger wasn't a touch (but maybe we need to 
 * account for touches separately, if we want to update due to
 * multiple simultaneous triggers?)
 */
WHICHMEM
bool UIclass::isNewTouch(Trigger trigger)
{
    bool result = false;

    if (Trigger::eTriggerType::touchPoint == trigger.type)
    {
        if (Trigger::eTriggerType::touchPoint == currentTrigger.type)
        {
            if (trigger.trigger.touchPoint.x !=  currentTrigger.trigger.touchPoint.x
             || trigger.trigger.touchPoint.y !=  currentTrigger.trigger.touchPoint.y
             || trigger.trigger.touchPoint.reserved !=  currentTrigger.trigger.touchPoint.reserved
               )
                result = true;
        }
        else
            result = true;
    }

    return result;
}

WHICHMEM
uint16_t* UIclass::makeCmap(uint16_t* cmap, uint16_t fg, uint16_t bg)
{
    for (int i=0;i<16;i++)
        cmap[i] = TFT_eSPI::alphaBlend(i*16,fg,bg); // alphaBlend() is now 'static'!

    return cmap;
}


/**
 * Draw a button with text label.
 * pushImage seems to have issues with a Viewport,
 * so for now we have to use absolute screen co-ordinates.
 */
WHICHMEM
void UIclass::drawButton(int x, int y,
                const image_4bit_info& img, const uint16_t* cmap,
                const char* txt, int xoff, int yoff)
{
    if (nullptr != cmap) // check user hasn't forgotten!
        pSprite->pushImage(x,y, img.width,img.height, (uint8_t*) img.data, 0,false, (uint16_t*) cmap);
    if (nullptr != txt)
        pSprite->drawString(txt,x+xoff,y+yoff);
}                

WHICHMEM
void UIclass::drawArc(float s, float e, uint16_t fg, uint16_t bg)
{
  pSprite->drawArc(120, 120+ARC_OFF, 104, 76, s+sa, e+sa, fg, bg);
}

WHICHMEM
void UIclass::drawTouchEllipse(int thickness)
{
  int cx=120,cy=210,rx=24,ry=16;

  switch (thickness)
  {
    case -2:
        pSprite->fillEllipse(cx,cy,rx,ry,colours.bg);
        break;

    case -1:
        pSprite->fillEllipse(cx,cy,rx,ry,colours.fg);
        break;

    default:
    {
        pSprite->fillEllipse(cx,cy,rx,ry,colours.fg);
        pSprite->fillEllipse(cx,cy,rx-thickness,ry-thickness,colours.bg);
    }
        break;
  }
}

WHICHMEM
void UIclass::drawTouch(TouchStatus::eStatus estatus)
{
    switch (estatus)
    {
        default:
            drawTouchEllipse();
            break;

        case TouchStatus::eStatus::ON:
            drawTouchEllipse(3);
            break;

        case TouchStatus::eStatus::OFF:
        case TouchStatus::eStatus::JUST_OFF:
        case TouchStatus::eStatus::JUST_OFF_LONG:
            drawTouchEllipse(-2);
            break;
    }
}

/**
 * Draw a pot arc.
 * \return true if change was worth drawing
 */
// 
WHICHMEM
bool UIclass::setArc(float newPot,      //!< new pot value; ±1.0
                     float& lastPot)    //!< previous pot value; updated to new value after call
{
    bool result = false;
    const float CHANGE_THRESHOLD = CHGTHR_DP;
    if (fabs(newPot - lastPot) > CHANGE_THRESHOLD)
    {
        if (POT_NOT_SET == lastPot)
        {
            // initial background and black arc
            pSprite->setViewport(0,ARC_OFF, pSprite->width(),pSprite->height() - ARC_OFF);
            pSprite->fillScreen(colours.bg);
            pSprite->resetViewport();
            drawArc(0.0f, ea-sa, TFT_BLACK, colours.bg);
            lastPot = -1.0f;
        }

        if (newPot < lastPot)
            drawArc(toAngle(newPot),  toAngle(lastPot), TFT_BLACK, colours.bg);
        else
            drawArc(toAngle(lastPot), toAngle(newPot), colours.fg, colours.bg);

        lastPot = newPot;
        
        result = pSprite->isDirty();
    }

    return result;
}


//==========================================================================
// update sprite with text 
// assumes viewport has been set appropriately
// returns true if the text is different from the previous
WHICHMEM
bool UIclass::setText(char* buf, char* lastString, size_t sizeofLastString, bool setFont)
{
    bool result = strncmp(buf, lastString, sizeofLastString) != 0;
    if (result)
    {
        setText(buf, setFont);

        strncpy(lastString, buf, sizeofLastString);
        lastString[sizeofLastString - 1] = 0; // force termination
    }

    return result;
}

// update sprite with text 
// assumes viewport has been set appropriately
WHICHMEM
void UIclass::setText(char* buf, bool setFont)
{
    int w = pSprite->getViewportWidth(),
        h = pSprite->getViewportHeight(),
        d = pSprite->getTextDatum();
    pSprite->fillRect(0,0,w,h,colours.bg); //fillSprite(bkgnds[i]);

    if (setFont)
    {
        FontSetter::setFreeFont(*pSprite,&FONT_DP);
        pSprite->setTextColor(colours.txt);
    }
    // when drawing numbers with a leading space or minus sign,
    // ensure the first digit always appears at the same location
    int spaceOffset = buf[0] == ' '
                                ?(pSprite->textWidth("-0") - pSprite->textWidth(" 0"))
                                :0;
    if (TC_DATUM == d)
        spaceOffset = w/2;
    pSprite->drawString(buf, spaceOffset, 0);
}

// update sprite with a float value in the centre of the display
// returns true if the text is different from the previous
WHICHMEM
bool UIclass::setFloat(float potPos, char* lastString, size_t sizeofLastString)
{
  bool result;
  if (potPos < 0.0f && potPos > -CHGTHR_DP / 100.0f) potPos = 0.0f; // don't show -0.000
  //sprintf(buf,FMT_DP,potPos);

  //return setText(buf, lastString, sizeofLastString);
  Textifier t{lastString, sizeofLastString};
  if ((result = t.f(potPos, FMT_DP).toTarget()))
    setText(t.get());

  return result;
}


WHICHMEM
bool UIclass::setTouch(TouchStatus* pTouch, TouchStatus::eStatus& lastTouch)
{
    TouchStatus::eStatus estatus = TouchStatus::eStatus::OFF;
    if (nullptr != pTouch) 
        estatus = pTouch->getExtendedStatus();
    bool changed = lastTouch != estatus;

    if (changed)
    {
        drawTouch(estatus);
        lastTouch = estatus;
    }

    return changed;
}


WHICHMEM
void UIclass::debugPrint(void)
{
    const char* us[]{"done","idle","push","busy"};
    const char* rs[] = {"inactive", "pending", "running", "done", "failed", "qfull"};
    Serial.printf("\nPhase %c; state %s; request %s; waiting %d ", 
                    ('0' + (int) phase),
                    us[(int) state],
                rs[(int) updateReq.status],
                mainLCDtask.messagesWaiting() );
}

//==========================================================================
// Send request to screen task to update display
// Note the updateDirty() methods check for the sprite being dirty, so we
// don't have to do that - the request will just come back "done". 
//
// It's assumed our state on entry is "push"; if we can't because the request
// is active, we stay in that state; otherwise we adopt a new state
// depending on whether we can do the next phase or not.
//
//! \return reference to request object; its status tells you if this worked
// failed            : there's already a pending write - must call again
// pending / running : write pending or already in progress
// done              : nothing to do, or done REALLY fast!
WHICHMEM
InterTaskRequest& UIclass::writeToScribble(void)
{
    InterTaskRequest* result = &autoFail;

    if (updateReq.isInactive())
    {
        result = &updateReq;
        scribbleTask.updateDirty(updateReq, *pSprite, 0);

        if (result->isFailed())  // main LCD queue full: will re-try
        {
            //Serial.printf("scribble write failed (%c -> %c)\n", before, after);
            vTaskDelay(1);
        }
        else
        {
            if (result->isInactive())
                state = UIclass::State::next;
            else        
                state = UIclass::State::busy;
        }
    }
        
    return *result;
}

WHICHMEM
InterTaskRequest& UIclass::writeToMainLCD(void)
{
    InterTaskRequest* result = &autoFail;

    if (updateReq.isInactive())
    {
        result = &updateReq;
        mainLCDtask.updateDirty(updateReq, *pSprite, 0);

        if (result->isFailed())  // main LCD queue full: will re-try
        {
            //Serial.printf("mainLCD write failed (%c -> %c)\n", before, after);
            vTaskDelay(1);
        }
        else
        {
            if (result->isInactive())
                state = UIclass::State::next;
            else        
                state = UIclass::State::busy;
        }
    }

    return *result;
}

WHICHMEM
bool UIclass::writeFinished(void)
{
    bool result = false;
    if (updateReq.isInactive()) // finished?
    {
        result = true;                  // yes...
        state = UIclass::State::next;   // ...ready to do the next operation
    }

    return result;
}


/*
    Used SmartKnob colours
      0 - red    : coarse / strong / 0-31
    200 - pruple : unbounded / no detents
     45 - yellow : return-to-centre
     25 - orange : fine / detents / 0-255
     90 - green  : coarse / weak / 0-31

    Custom
    140 - cyan   : fine / detents / 0-127  

*/ 
/**
 * Set SmartKnob into a "fine-tune CC" mode.
 * (or other 0-127 value )
 */
WHICHMEM
void UIclass::setSmartKnobFine(const char* legend, int initValue)
{

    UIsmartConfig = SmartKnobTask::configs[3]; // hacky hack...
    UIsmartConfig.position = initValue;
    UIsmartConfig.max_position = 127;
    UIsmartConfig.position_width_radians = 2.0 * PI / 180;
    strcpy(UIsmartConfig.text, legend);
    UIsmartConfig.led_hue = 140; //cyan

    pushSmartKnob();
}

/**
 * Set SmartKnob into a "pitch bend" mode.
 * (or other ±1.0 value )
 */
WHICHMEM
void UIclass::setSmartKnobBend(const char* legend)
{

    UIsmartConfig = SmartKnobTask::configs[2]; // hacky hack...
    strcpy(UIsmartConfig.text, legend);
    // UIsmartConfig.led_hue = 45; // yellow

    pushSmartKnob();
}

WHICHMEM
void UIclass::pushSmartKnob(void)
{
    smartKnobTask.pushConfig(skReq, UIsmartConfig);
    ownsSmartKnob = true;
}

WHICHMEM
void UIclass::popSmartKnob(void)
{
    smartKnobTask.popConfig(skReq);
    ownsSmartKnob = false;
}

WHICHMEM
void UIclass::setSmartKnobValue(int value)
{
    UIsmartConfig.position = value;
    smartKnobTask.setConfig(skReq, UIsmartConfig);
}
//==========================================================================
InterTaskRequest UIclass::autoFail{InterTaskRequest::Result::failed};
//==========================================================================
WHICHMEM
bool UIbulgyTop::draw(TFT_eSprite* pSprite)
{
    // do the geometry:
    float r = (float) w*w / bulge / 8.0f + (float) bulge / 2.0f;
    float thetaDeg = asinf((float) w / 2.0f / r) * 180.0f / PI; // half angle
    int x0 = w/2;
    int y0 = h + bulge - r;

    pSprite->drawSmoothArc(x0,y0,r,r-bulge,360.0f - thetaDeg, thetaDeg, colours.fg, TFT_BLACK);
    pSprite->fillRect(x,y,w,h,colours.fg);
    
    return true;
}


WHICHMEM
bool UIpieSlice::draw(TFT_eSprite* pSprite)
{
    bool result = false;

    if (VALUE_NOT_SET == lastValue || fabs(value - lastValue) >= MIN_DRAW_CHANGE)
    {
        int r = w/2;
        float maxAngle = zeroPos>0
                            ?(360.0f - 2*zeroPos)
                            :-zeroPos;
        float startAngle = zeroPos>0
                            ?zeroPos
                            :180.0f; 
        pSprite->fillSmoothCircle(x+r,y+r,r,TFT_BLACK);
        pSprite->fillSmoothCircle(x+r,y+r,r-2,colours.bg,TFT_BLACK);
        if (zeroPos > 0)
        {
            float endAngle = zeroPos+(value + 1.0f)/2.0f*(maxAngle);
            if (endAngle <= startAngle+MIN_ARC_DRAW) endAngle = startAngle+MIN_ARC_DRAW;
            pSprite->drawSmoothArc(x+r,y+r, r-2,0, startAngle,endAngle, colours.fg,colours.bg);
        }
        else
        {
            if (value >= 0.0f)
                pSprite->drawSmoothArc(x+r,y+r, r-2,0, startAngle, 180.0f+value*maxAngle, colours.fg,colours.bg);
            else
                pSprite->drawSmoothArc(x+r,y+r, r-2,0, 180.0f+value*maxAngle, startAngle, colours.fg,colours.bg);
        }

        lastValue = value;
        result = true;
    }

    return result;
}


WHICHMEM
bool UIvBar::draw(TFT_eSprite* pSprite)
{
    bool result = false;
    const int p=2, p2=p*2;

    if (VALUE_NOT_SET == lastValue)
    {
        pSprite->fillRoundRect(x,y,w,h,5, TFT_BLACK);
        pSprite->fillRoundRect(x+p,y+p,w-p2,h-p2,5, colours.bg);
        lastValue = -1.0f;
        barH = 0;
        result = true;
    }

    int newBarH = (value+1.0f) / 2.0f * (h-p2); // where we want bar to get to
    if (abs(newBarH - barH) > 0)
    {
        if (newBarH > barH)
        {
            pSprite->setViewport(x+p,y+p+h-p2-newBarH,w-p2,newBarH-barH,false);
            pSprite->fillRoundRect(x+p,y+p,w-p2,h-p2,5, colours.fg);

        }
        else
        {
            pSprite->setViewport(x+p,y+p+h-p2-barH,w-p2,barH-newBarH,false);
            pSprite->fillRoundRect(x+p,y+p,w-p2,h-p2,5, colours.bg);
        }
        pSprite->resetViewport();

        lastValue = value;
        barH = newBarH;
        result = true;
    }

    return result;
}


WHICHMEM
bool UIbutRect::draw(TFT_eSprite* pSprite)
{
    bool result = false;

    if (VALUE_NOT_SET == lastValue)
    {
        pSprite->fillRoundRect(x,y,w,h,3, TFT_BLACK);
        lastValue = -1.0f;
        result = true;
    }

    bool newState = value > THRESHOLD, oldState = lastValue > THRESHOLD;

    if (newState != oldState || result)
    {
        pSprite->fillRoundRect(x+border,y+border,w-border*2,h-border*2,3,
                               newState?colours.fg:colours.bg);

        lastValue = value;
        result = true;
    }

    return result;
}


WHICHMEM
bool UItext::draw(TFT_eSprite* pSprite)
{
    setFont(pSprite);
    pSprite->setTextDatum(datum);
    pSprite->setViewport(x,y,w,h);
    pSprite->setTextColor(colours.txt, colours.bg, true);
    pSprite->setTextPadding(currentWidth+4); // seems to lie!
    pSprite->setTextWrap(false);

    int32_t xo = 0, yo = 0;
    switch (datum)
    {
        default: break;
        case MC_DATUM: xo += w/2; yo += h/2; break;
        case ML_DATUM:            yo += h/2; break;
    }
    pSprite->drawString(text,xo,yo);

    pSprite->resetViewport();
    currentWidth = pSprite->textWidth(text); // ready to overwrite next time

    return true;
}
//==================================================================
//    888               888    888                     
//    888               888    888                     
//    888               888    888                     
//    88888b.  888  888 888888 888888 .d88b.  88888b.  
//    888 "88b 888  888 888    888   d88""88b 888 "88b 
//    888  888 888  888 888    888   888  888 888  888 
//    888 d88P Y88b 888 Y88b.  Y88b. Y88..88P 888  888 
//    88888P"   "Y88888  "Y888  "Y888 "Y88P"  888  888 
//
/**
 * Draw button with rounded rectangular outline
 * \return true if it was changed
 */  
WHICHMEM
bool UIbutton::draw(TFT_eSprite* pSprite)
{
    bool result = false;
    if (needsDrawing())
    {
        int bg = colours.bg, txt = colours.txt;
        if (setHit == state)
        {
            bg = colours.txt;
            txt = colours.bg;
            state = drawnHit;
        }
        else
            state = drawnNormal;

        pSprite->fillRoundRect(x,y,w,h,5,colours.fg);
        pSprite->fillRoundRect(x+2,y+2,w-4,h-4,4,bg);
        drawLabel(pSprite, CC_DATUM, x+w/2+labXoff,y+h/2+labYoff, txt, bg);
        /*
        if (nullptr != label)
        {
            FontSetter::setFreeFont(*pSprite,font);
            pSprite->setTextDatum(CC_DATUM); 
            pSprite->setTextColor(txt, bg);
            pSprite->drawString(label,x+w/2+labXoff,y+h/2+labYoff);
        }
            */

        result = true;
    }
    return result;
}

WHICHMEM
bool UIelement::isIn(GTPoint& pt)
{
    bool result = pt.x >= x && pt.x <= x+w
               && pt.y >= y && pt.y <= y+h;

    lifted = result && 255 == pt.reserved; // "in" the element, but actually touch has ended

    return result;
}


WHICHMEM
bool UIbutton::isIn(GTPoint& pt)
{
    bool result = UIelement::isIn(pt);

    result = setLifted(result, pt);

    return result;
}

/**
 * Draw button with graphic background
 * \return true if it was changed
 */  
WHICHMEM
bool UIgraphicButton::draw(TFT_eSprite* pSprite)
{
    bool result = false;
    if (needsDrawing())
    {
        int fg = colours.fg, txt = colours.txt;
        if (setHit == state)
        {
            fg = colours.txt;
            txt = colours.fg;
            state = drawnHit;
        }
        else
        {
            state = drawnNormal;
        }

        // graphic
        uint16_t cmap[16];
        UIclass::makeCmap(cmap,fg,colours.bg);
        pSprite->pushImage(x,y, pGraphic->width,pGraphic->height, (uint8_t*) pGraphic->data, 0,false, (uint16_t*) cmap);

        drawLabel(pSprite, CC_DATUM,  
                  x + pGraphic->width/2  + labXoff,
                  y + pGraphic->height/2 + labYoff, 
                  txt, cmap[15]);

        result = true;
    }
    return result;
}

/**
 * Draw button with vertical gradient background
 * \return true if it was changed
 */  
WHICHMEM
bool UIvGradButton::draw(TFT_eSprite* pSprite)
{
    bool result = false;
    if (needsDrawing())
    {
        int bg = colours.bg, fg = colours.fg;
        if (setHit == state)
        {
            bg = colours.fg;
            fg = colours.bg;
            state = drawnHit;
        }
        else
            state = drawnNormal;

        pSprite->fillRectVGradient(x,y,w,h,fg,bg);

        drawLabel(pSprite, CC_DATUM, x+w/2+labXoff,y+h/2+labYoff, colours.txt);

        result = true;
    }
    return result;
}

/**
 * Draw button with vertical gradient background
 * \return true if it was changed
 */  
WHICHMEM
bool UIradioButton::draw(TFT_eSprite* pSprite)
{
    bool result = false;

    if (needsDrawing())
    {
        uint16_t cmap[16];

        switch (state)
        {
            case setHit:
            case setLatched:
                UIclass::makeCmap(cmap,selectedColour,colours.bg);
                cmap[15] = colours.txt;
                cmap[14] = TFT_eSPI::alphaBlend(128, colours.txt, selectedColour);
                state = drawnLatched; // radio buttons can only be latched
                break;

            default:                
                UIclass::makeCmap(cmap,colours.fg,colours.bg);
                state = drawnNormal;
                break;
        }
// Serial.printf("Draw '%s' in %s state\n", label, drawnNormal == state?"normal":(drawnHit == state?"hit":"latched"));
        pSprite->pushImage(x,y+(h-pGraphic->height)/2, pGraphic->width,pGraphic->height, (uint8_t*) pGraphic->data, 0,false, (uint16_t*) cmap);

        drawLabel(pSprite, CL_DATUM, x+labXoff,y+h/2+labYoff, colours.txt, colours.bg);

        //pSprite->drawRect(x,y,w,h,TFT_BLACK); // just for debug

        result = true;
    }
    return result;    
}

/**
 * Process a touch to see if it's selected a different radio button in a set.
 * If so, the button states will be set ready for the re-draw.
 * \return true if radio button set has changed
 */
WHICHMEM
bool UIradioButton::processTouch(UIradioButton* buttons, int count, GTPoint& touch)
{
    bool result = false;
    int which = -1;

    for (int i=0;i<count && which < 0;i++)
    {
        if (buttons[i].isIn(touch) // in...
        && !buttons[i].isActive()) // ...but not the current one
                which = i;
    }

    if (which >= 0) // active button has changed
        result = UIradioButton::setActive(buttons, count, which);
    return result;
}

/**
 * Set a specific entry in a set of radio buttons to active
 * \return true if it wasn't active before
 */
WHICHMEM
bool UIradioButton::setActive(UIradioButton* buttons,   //!< array of buttons to update
                              int count,                //!< number of buttons in array
                              int which)                //!< button to set active, or -1 for all inactive
{
    bool result = false;

    // should be just one active, but let's be defensive
    // set all active buttons to normal
    for (int j=0;j<count;j++)
    {
        if (j != which && buttons[j].isActive())
        {
            buttons[j].setInactive();
            result = true;
        }
    }

    if (which >= 0)
    {
        if (!buttons[which].isActive()) // new active button
        {
            buttons[which].setActive();
            result = true;
        }
    }

    return result;
}


WHICHMEM
UIclass::State UIradioButton::processDraw(TFT_eSprite* pSprite, UIradioButton* buttons, int count)
{
    UIclass::State result = UIclass::State::done; // assume nothing to do

    for (int i=0;i<count && result != UIclass::State::push;i++)
        if (buttons[i].draw(pSprite)) 
        {
            buttons[i].latch();
            result = UIclass::State::push;
        }

    return result;        
}

/**
 * Is touch point in visible area of image?
 * \return true if point is at or above threshold, usually 1 (zero being transparent)
 */
WHICHMEM
bool UIgraphicButton::isIn(GTPoint& p, int threshold)
{
    bool result = false;
    int xrel = p.x - x, yrel = p.y - y;
    const image_4bit_info& img = *pGraphic;

    if (xrel >= 0 && xrel < img.width 
     && yrel >= 0 && yrel < img.height) // must be inside the graphic!
    {
        int offset = xrel+yrel*img.width; // how far into the image the pixel is...
        int pixel = img.data[offset / 2]; // ...it's a 4-bit image
        pixel = (offset & 1)?(pixel&0x0F):(pixel>>4);
        result = pixel >= threshold;
    }
    lifted = result && 255 == p.reserved; // "in" the element, but actually touch has ended
    result = setLifted(result, p);

    return result;
}

//==================================================================
//             888 d8b      888                  
//             888 Y8P      888                  
//             888          888                  
//    .d8888b  888 888  .d88888  .d88b.  888d888 
//    88K      888 888 d88" 888 d8P  Y8b 888P"   
//    "Y8888b. 888 888 888  888 88888888 888     
//         X88 888 888 Y88b 888 Y8b.     888     
//     88888P' 888 888  "Y88888  "Y8888  888     
// 
WHICHMEM
bool UIslider::draw(TFT_eSprite* pSprite)
{
    bool result = false;
    if (needsDrawing())
    {
        uint16_t fg  = colours.fg, 
                 bg  = colours.bg, 
                 txt = colours.txt ; // txt used for knob and unfilled border

        if (notDrawn == state || setBlank == state) // first draw - whole area
        {
            setViewport(pSprite, x,y,w,h); // datum is still top left
        }
        else
        {
            // set viewport and erase old knob
            if (vertical)
            {
                int py = y+h - max(value, oldValue) - kh;
                setViewport(pSprite, x,py,w,abs(value - oldValue)+kh); // datum is still top left
            }
            else
            {
                int px = min(value, oldValue) - kw;
                setViewport(pSprite, px,y,abs(value - oldValue)+kw,kh); // datum is still top left
            }
        }

        // draw all features: may be clipped by viewport
        pSprite->fillRect(x,y,w,h,bg);  // brute force! clear everything
        if (setBlank != state)
        {
            drawLevel(pSprite, value, fg);  // draw new level
            drawOutline(pSprite, txt);      // draw outline
            drawKnob(pSprite,value,txt);    // draw new knob
            state = drawnNormal;
        }
        else
            state = drawnBlank;

        pSprite->resetViewport();
        result = true;
    }

    return result;
}

WHICHMEM
bool UIslider::isIn(GTPoint& pt)
{
    bool result = pt.x >= x && pt.x <= x+w
               && pt.y >= y && pt.y <= y+h
               && drawnBlank != state;

    return result;
}

//==================================================================
//                                      888 888                  
//                                      888 888                  
//                                      888 888                  
//    .d8888b   .d8888b 888d888 .d88b.  888 888  .d88b.  888d888 
//    88K      d88P"    888P"  d88""88b 888 888 d8P  Y8b 888P"   
//    "Y8888b. 888      888    888  888 888 888 88888888 888     
//         X88 Y88b.    888    Y88..88P 888 888 Y8b.     888     
//     88888P'  "Y8888P 888     "Y88P"  888 888  "Y8888  888     
//
WHICHMEM
void UIscroller::begin(TFT_eSprite& _anSpr, int& initPos)
{
    anSpr = &_anSpr;
    setFont(anSpr); // assumes font has been selected, but safe if not
    anSpr->fillRect(0,0,w,ah,colours.bg);
    anSpr->setTextColor(colours.txt, colours.bg, true);

    // initialise to blanks
    for (int i=0;i<lc;i++)
        *getPelement(i) = 0;

    // fill in initial view
    scrollPos = initPos; // scroll position is the centre element
//Serial.print("begin ... ");    
    int error = getScrollError();   // may be off a bit
    scrollPos += error;             // make it on the nose
    setScrollpos(scrollPos, true);  // force-draw all elements in the right place

    // did we attempt to scroll past the last item, e.g. after
    // deleting a file? If so, scroll back to last item
    if (lastItem >= 0 && scrollPos/lh > lastItem)
    {
        scrollPos = lastItem*lh;
        setScrollpos(scrollPos);
    }

    initPos = scrollPos;
}

/**
 * Draw animation sprite into the rendering sprite
 */
WHICHMEM
bool UIscroller::draw(TFT_eSprite* pSprite)
{
    // animation sprite has extra lines top and bottom
    // to allow for partially-visible lines
    int topLine = scrollPos % ah;
    int botLine = topLine + h;
    if (botLine <= ah) // can just blast animation sprite to screen
    {
        pSprite->setViewport(x, y, w, h); // datum is still screen top left
        anSpr->pushToSprite(pSprite, 0, -topLine);
    }
    else
    {
        int partH = ah - topLine;
        pSprite->setViewport(x, y, w, partH); 
        anSpr->pushToSprite(pSprite, 0, -topLine);
        pSprite->setViewport(x, y + partH, w, h - partH);
        anSpr->pushToSprite(pSprite, 0, 0);
    }

    pSprite->resetViewport();

    return true;
}


/**
 * Set a new scroll position
 * \return true if a re-draw is needed
 */
WHICHMEM
ScrollerResult UIscroller::setScrollpos(int px, //!< new position in pixels
                                        bool force /* false */) //!< update every element
{
    ScrollerResult result = ok;
    bool gotLast = false;

    if (px != scrollPos || force)
    {
        int delta = px >= scrollPos ? 1 : -1; // force sets 1
        int rowThen = px / lh 
                    + delta * (lc/2+1); // top or bottom row of new area

        // get elements and re-draw for all changes - may 
        // be none if we've only scrolled by a few pixels
        for (int i=0;i<lc+2;i++)
        {
            result = getElement(rowThen); // fill new text into buffer...
            if (isDifferent(result)       // ...and if it's changed ...
             || force)                    // ...or we're forced to draw all...
                drawElement(rowThen);     // ...draw it
            else
                break; // same, infer the rest haven't changed

            if (last == result)
            {
                lastItem = rowThen;
                gotLast = true;
            }
            rowThen -= delta;
        }

        scrollPos = px;
        if (gotLast)
            result = last;
    }

    return result;
}

/**
 * Draw a string into the animation sprite
 */
WHICHMEM
bool UIscroller::drawElement(int e)
{
    bool result = false;

    anSpr->setTextPadding(w);
    if (e >= -(lc/2+1))
    {
        int row = toRow(e);
        anSpr->drawString(getPelement(e),3,3+lh*row);
//char* buffer = getPelement(row);
//Serial.printf("Render '%s' from %08X to %d\n", buffer, (uint32_t) buffer, 3+lh*row);
        result = true;
    }

    return result;
}

WHICHMEM
void UIscroller::shadeEnds(UIclass& uiClass, uint16_t colour, uint8_t start, uint8_t end, int eh)
{
    if (-1 == eh) eh = lh;
    uiClass.shadeArea(x,y,     w,eh, colour,end,start);
    uiClass.shadeArea(x,y+h-eh,w,eh, colour,start,end);
}
//==================================================================
//
//                              d8b 888      888      888          
//                              Y8P 888      888      888          
//                                  888      888      888          
//    .d8888b   .d8888b 888d888 888 88888b.  88888b.  888  .d88b.  
//    88K      d88P"    888P"   888 888 "88b 888 "88b 888 d8P  Y8b 
//    "Y8888b. 888      888     888 888  888 888  888 888 88888888 
//         X88 Y88b.    888     888 888 d88P 888 d88P 888 Y8b.     
//     88888P'  "Y8888P 888     888 88888P"  88888P"  888  "Y8888  
//
//==================================================================
//
//    8888888b.          888           d8888                 
//    888   Y88b         888          d88888                 
//    888    888         888         d88P888                 
//    888   d88P .d88b.  888888     d88P 888 888d888 .d8888b 
//    8888888P" d88""88b 888       d88P  888 888P"  d88P"    
//    888       888  888 888      d88P   888 888    888      
//    888       Y88..88P Y88b.   d8888888888 888    Y88b.    
//    888        "Y88P"   "Y888 d88P     888 888     "Y8888P 
//
WHICHMEM
bool ScribblePotArc::setScribbleText(bool force /* false */)
{
    bool result;
    Textifier t{scribbleText, MAX_TEXT_LEN};
    StripControls& ctls = getStripControls();

    // only show the name if it's not "<unnamed>"
    if (0 != strcmp("<unnamed>", ctls.pot.name))
        t.s(ctls.pot.name).s(": ");

    t.i(ctls.pot.channel+1)
     .s(": ").cc(ctls.pot.controlType, ctls.pot.controlNum);

    result = t.toTarget();

    if (result || force)
    {
        FontSetter::loadFont(*pSprite, FontSetter::TITLE_BAR);
        pSprite->setTextColor(colours.txt, TFT_BLACK, true);
        pSprite->setTextDatum(TL_DATUM);
        pSprite->setTextPadding(pSprite->width());
        pSprite->setTextWrap(false, false);
        pSprite->drawString(t.get(), 0,0);
        pSprite->setTextPadding(0);
    }

    return result;
} 


WHICHMEM
UIclass::State ScribblePotArc::begin(TFT_eSprite& sprite, colours_t c, int _which)
{
    UIclass::begin(sprite, c, _which);
    //pSprite->fillScreen(colours.bg); // setArc() will do this
    currentTrigger.trigger.potValue = POT_NOT_SET == lastPot
                                    ?-1.0f
                                    :lastPot;
    lastPot = POT_NOT_SET;
    lastText[0] = 0;
    setArc(currentTrigger.trigger.potValue);
    setArcLabel();

    currentTrigger.trigger.pTouchStatus = nullptr;
    setTouch();

    setScribbleText(true);

    return (state = State::push); // need to update display
}

// update the sprite with new pixels
// \return true if sprite has changed
WHICHMEM
UIclass::State ScribblePotArc::update(Trigger trigger)
{
    State result = State::push; 

    switch (trigger.type)
    {
        default: // we don't react to that trigger type
            result = reject(trigger);
            break;

        //----------------------------------------------------------------------
        // Valid starting triggers
        //----------------------------------------------------------------------
        case Trigger::eTriggerType::potValue: // draw pot value change
            currentTrigger = trigger; // keep the trigger and value(s)
            phase = drawingArc;
            if (!setArc(currentTrigger.trigger.potValue))
                result = State::next;
            break;
/*
        case Trigger::eTriggerType::faderValue: // draw pot value change
            currentTrigger = trigger; // keep the trigger and value(s)
            phase = drawingArc;
            if (!setArc(currentTrigger.trigger.faderValue))
                result = State::next;
            break;
//*/
        case Trigger::eTriggerType::pTouchStatus: // draw button value change
            currentTrigger = trigger; // keep the trigger and value(s)
            phase = drawingTouch;
            if (!setTouch())
                result = State::done;
            break;

        case Trigger::eTriggerType::settings: // draw settings change
            currentTrigger = trigger; // keep the trigger and value(s)
            // only interested in changes relating to the pot settings
            phase = drawingTitle;
            if (!setScribbleText())
                result = State::next;
            break;


        //----------------------------------------------------------------------
        // result defaults to push, i.e. something has been drawn to the sprite:
        case Trigger::eTriggerType::nextPhase:
            switch (phase)
            {
                case drawingNumber: // nothing to do after this
                default:    // nothing pending
                    result = State::done;
                    break;

                case drawingTitle:
                case drawingArc:
                    phase = drawingNumber;
                    if (!setArcLabel())
                        result = State::done;
                    break;
            }
            break;
    }

    state = result; // hang on to result for later

    return result;
}

//==================================================================
//
//                      888    8888888b.  d8b          
//                      888    888   Y88b Y8P          
//                      888    888    888              
//    88888b.   .d88b.  888888 888   d88P 888  .d88b.  
//    888 "88b d88""88b 888    8888888P"  888 d8P  Y8b 
//    888  888 888  888 888    888        888 88888888 
//    888 d88P Y88..88P Y88b.  888        888 Y8b.     
//    88888P"   "Y88P"   "Y888 888        888  "Y8888  
//    888                                              
//    888                                              
//    888                                              
//
WHICHMEM
UIclass::State ScribblePotPie::begin(TFT_eSprite& sprite, colours_t c, int _which)
{
    UIclass::begin(sprite, c, _which);
    colours_t c2 = c;
    pCtl = &faderMonsterSettings.stripsConfig.controls[_which].pot;

    pSprite->fillScreen(TFT_BLACK);

    c2.fg = TFT_eSPI::alphaBlend(64,c.fg,c.bg);
    top.begin2(*this, c2);
    pie.setValue(StripTask::getStripPot(_which).getCurrent());
    pie.begin2(*this, c);

    {
        Textifier t{label.getPtext()};
        t.s(pCtl->name).toTarget();
        c2.bg = c2.fg; 
        c2.fg = c.fg; // just in case - not used for now
        label.begin2(*this, c2);
    }

    c.bg = TFT_BLACK;
    {
        Textifier t{cc.getPtext()};
        t.cc(pCtl->controlType, pCtl->controlNum).toTarget();
        cc.begin2(*this, c);
    }

    {
        Textifier t{valText.getPtext()};
        t.s("34").toTarget();
        valText.begin2(*this, c);
    }
    
    return (state = State::push); // need to update display
}


WHICHMEM
UIclass::State ScribblePotPie::update(Trigger trigger)
{
    UIclass::State result = UIclass::State::done;

    switch (trigger.type)
    {
        default:
            result = reject(trigger);
            break;

        case Trigger::eTriggerType::nextPhase:
            {
                Textifier t{valText.getPtext()};
                if (t.u(MIDItask::toInt(*pCtl, pie.getValue())).toTarget())
                {
                    valText.draw(pSprite);
                    result = UIclass::State::push;
                }
            }
            break;

        case Trigger::eTriggerType::potValue:
            currentTrigger = trigger;
            if (pie.setValue(currentTrigger.trigger.potValue)
             && pie.draw(pSprite))
                result = UIclass::State::push;
            break;
    }

    return (state = result);
}

//==================================================================
//
//     .d888              888                  888888b.                    
//    d88P"               888                  888  "88b                   
//    888                 888                  888  .88P                   
//    888888 8888b.   .d88888  .d88b.  888d888 8888888K.   8888b.  888d888 
//    888       "88b d88" 888 d8P  Y8b 888P"   888  "Y88b     "88b 888P"   
//    888   .d888888 888  888 88888888 888     888    888 .d888888 888     
//    888   888  888 Y88b 888 Y8b.     888     888   d88P 888  888 888     
//    888   "Y888888  "Y88888  "Y8888  888     8888888P"  "Y888888 888     
//
WHICHMEM
UIclass::State ScribbleFaderBar::begin(TFT_eSprite& sprite, colours_t c, int _which)
{
    UIclass::begin(sprite, c, _which);
    colours_t c2 = c;
    pCtl = &faderMonsterSettings.stripsConfig.controls[_which].fader;

    pSprite->fillScreen(TFT_BLACK);

    c2.fg = TFT_eSPI::alphaBlend(64,c.fg,c.bg);
    top.begin2(*this, c2);
    vbar.setValue(StripTask::getStripFader(_which).getCurrent());
    vbar.begin2(*this, c);

    {
        Textifier t{label.getPtext()};
        t.s(pCtl->name).toTarget();
        c2.bg = c2.fg; 
        c2.fg = c.fg; // just in case - not used for now
        label.begin2(*this, c2);
    }

    c.bg = TFT_BLACK;
    {
        Textifier t{cc.getPtext()};
        t.cc(pCtl->controlType, pCtl->controlNum).toTarget();
        cc.begin2(*this, c);
    }

    {
        Textifier t{valText.getPtext()};
        t.s("34").toTarget();
        valText.begin2(*this, c);
    }
    
    return (state = State::push); // need to update display
}


WHICHMEM
UIclass::State ScribbleFaderBar::update(Trigger trigger)
{
    UIclass::State result = UIclass::State::done;

    switch (trigger.type)
    {
        default:
            result = reject(trigger);
            break;

        case Trigger::eTriggerType::nextPhase:
            {
                Textifier t{valText.getPtext()};
                if (t.u(MIDItask::toInt(*pCtl, vbar.getValue())).toTarget())
                {
                    valText.draw(pSprite);
                    result = UIclass::State::push;
                }
            }
            break;

        case Trigger::eTriggerType::faderValue:
            currentTrigger = trigger;
            if (vbar.setValue(currentTrigger.trigger.faderValue)
             && vbar.draw(pSprite))
                result = UIclass::State::push;
            break;
    }

    return (state = result);
}

//==================================================================
//
//    888                           8888888b.                  888    
//    888                           888   Y88b                 888    
//    888                           888    888                 888    
//    888888 888  888  888  .d88b.  888   d88P 8888b.  888d888 888888 
//    888    888  888  888 d88""88b 8888888P"     "88b 888P"   888    
//    888    888  888  888 888  888 888       .d888888 888     888    
//    Y88b.  Y88b 888 d88P Y88..88P 888       888  888 888     Y88b.  
//     "Y888  "Y8888888P"   "Y88P"  888       "Y888888 888      "Y888 
// 
WHICHMEM
UIclass::State ScribbleTwoPart::begin(TFT_eSprite& sprite, colours_t c, int _which)
{
    UIclass::begin(sprite, c, _which);
    colours_t c2 = c;

    c2.fg = TFT_eSPI::alphaBlend(64,c.fg,c.bg);
    pCtls = &faderMonsterSettings.stripsConfig.controls[_which];

    pSprite->fillRoundRect(0,   0,240,120+5, 5, c2.fg);
    pSprite->fillRect(     0, 120,240,120,      TFT_BLACK);

    pie.setValue(StripTask::getStripPot(_which).getCurrent());
    pie.begin2(*this, c);
    vBar.setValue(StripTask::getStripFader(_which).getCurrent());
    vBar.begin2(*this, c);

    {
        Textifier t{potLabel.getPtext()};
        t.s(pCtls->pot.name).toTarget();
        c2.bg = c2.fg; 
        c2.fg = c.fg; // just in case - not used for now
        potLabel.begin2(*this, c2);
    }
    
    {
        Textifier t{potText.getPtext()};
        t.i(MIDItask::toInt(pCtls->pot, pie.getValue())).toTarget();
        potText.begin2(*this, c2);
    }
    
    c.bg = TFT_BLACK;
    {
        Textifier t{fadLabel.getPtext()};
        t.s(pCtls->fader.name).toTarget();
        fadLabel.begin2(*this, c);
    }

    c2.bg = TFT_BLACK;
    {
        Textifier t{fadText.getPtext()};
        t.i(MIDItask::toInt(pCtls->fader, pie.getValue())).toTarget();
        fadText.begin2(*this, c2);
    }
    
    return (state = State::push); // need to update display
}


WHICHMEM
UIclass::State ScribbleTwoPart::update(Trigger trigger)
{
    UIclass::State result = UIclass::State::done;

    switch (trigger.type)
    {
        default:
            result = reject(trigger);
            break;

        case Trigger::eTriggerType::nextPhase:
            {
                {
                    Textifier t{potText.getPtext()};
                    if (t.u(MIDItask::toInt(pCtls->pot, pie.getValue())).toTarget())
                    {
                        potText.draw(pSprite);
                        result = UIclass::State::push;
                        break;
                    }
                }

                {
                    Textifier t{fadText.getPtext()};
                    if (t.u(MIDItask::toInt(pCtls->fader, vBar.getValue())).toTarget())
                    {
                        fadText.draw(pSprite);
                        result = UIclass::State::push;
                        break;
                    }
                }
            }
            break;

        case Trigger::eTriggerType::potValue:
            currentTrigger = trigger;
            if (pie.setValue(currentTrigger.trigger.potValue)
             && pie.draw(pSprite))
                result = UIclass::State::push;
            break;

        case Trigger::eTriggerType::faderValue:
            currentTrigger = trigger;
            if (vBar.setValue(currentTrigger.trigger.faderValue)
             && vBar.draw(pSprite))
                result = UIclass::State::push;
            break;
    }

    return (state = result);
}


//==================================================================
//
//    888    888                               8888888b.                  888    
//    888    888                               888   Y88b                 888    
//    888    888                               888    888                 888    
//    888888 88888b.  888d888 .d88b.   .d88b.  888   d88P 8888b.  888d888 888888 
//    888    888 "88b 888P"  d8P  Y8b d8P  Y8b 8888888P"     "88b 888P"   888    
//    888    888  888 888    88888888 88888888 888       .d888888 888     888    
//    Y88b.  888  888 888    Y8b.     Y8b.     888       888  888 888     Y88b.  
//     "Y888 888  888 888     "Y8888   "Y8888  888       "Y888888 888      "Y888 
// 
WHICHMEM
UIclass::State ScribbleThreePart::begin(TFT_eSprite& sprite, colours_t c, int _which)
{
    UIclass::begin(sprite, c, _which);
    colours_t c2 = c;

    c2.fg = TFT_eSPI::alphaBlend(64,c.fg,c.bg);
    pCtls = &faderMonsterSettings.stripsConfig.controls[_which];

    pSprite->fillScreen(TFT_BLACK);
    pSprite->fillRoundRect(0,  0,240,240,5, c2.fg);
    pSprite->fillRect(0, 80,240,110, TFT_BLACK);

    pie.setValue(StripTask::getStripPot(_which).getCurrent());
    pie.begin2(*this, c);
    vBar.setValue(StripTask::getStripFader(_which).getCurrent());
    vBar.begin2(*this, c);
    butRect.begin2(*this, c);

    {
        Textifier t{potLabel.getPtext()};
        t.s(pCtls->pot.name).toTarget();
        c2.bg = c2.fg; 
        c2.fg = c.fg; // just in case - not used for now
        potLabel.begin2(*this, c2);
    }

    {
        Textifier t{butLabel.getPtext()};
        t.s(pCtls->button.name).toTarget();
        butLabel.begin2(*this, c2);
    }
    
    c.bg = TFT_BLACK;
    {
        Textifier t{fadLabel.getPtext()};
        t.s(pCtls->fader.name).toTarget();
        fadLabel.begin2(*this, c);
    }

    return (state = State::push); // need to update display
}


WHICHMEM
UIclass::State ScribbleThreePart::update(Trigger trigger)
{
    UIclass::State result = UIclass::State::done;

    switch (trigger.type)
    {
        default:
            result = reject(trigger);
            break;

        case Trigger::eTriggerType::potValue:
            currentTrigger = trigger;
            if (pie.setValue(currentTrigger.trigger.potValue)
             && pie.draw(pSprite))
                result = UIclass::State::push;
            break;

        case Trigger::eTriggerType::faderValue:
            currentTrigger = trigger;
            if (vBar.setValue(currentTrigger.trigger.faderValue)
             && vBar.draw(pSprite))
                result = UIclass::State::push;
            break;
//*
        case Trigger::eTriggerType::pButtonWithLED:
        {
            currentTrigger = trigger;
            ButtonWithLED& ts = *currentTrigger.trigger.pButtonWithLED;
            if (butRect.setValue(ts.isActive()?1.0f:-1.0f)
             && butRect.draw(pSprite))
                result = UIclass::State::push;
        }
            break;
//*/            
    }

    return (state = result);
}


//==================================================================
//
//    888b     d888          d8b          888      .d8888b.  8888888b.  
//    8888b   d8888          Y8P          888     d88P  Y88b 888  "Y88b 
//    88888b.d88888                       888     888    888 888    888 
//    888Y88888P888  8888b.  888 88888b.  888     888        888    888 
//    888 Y888P 888     "88b 888 888 "88b 888     888        888    888 
//    888  Y8P  888 .d888888 888 888  888 888     888    888 888    888 
//    888   "   888 888  888 888 888  888 888     Y88b  d88P 888  .d88P 
//    888       888 "Y888888 888 888  888 88888888 "Y8888P"  8888888P"  
// 
//==================================================================
//
//    888                     888    8888888b.                   888             
//    888                     888    888   Y88b                  888             
//    888                     888    888    888                  888             
//    888888 .d88b.  .d8888b  888888 888   d88P .d88b.   .d8888b 888888 .d8888b  
//    888   d8P  Y8b 88K      888    8888888P" d8P  Y8b d88P"    888    88K      
//    888   88888888 "Y8888b. 888    888 T88b  88888888 888      888    "Y8888b. 
//    Y88b. Y8b.          X88 Y88b.  888  T88b Y8b.     Y88b.    Y88b.       X88 
//     "Y888 "Y8888   88888P'  "Y888 888   T88b "Y8888   "Y8888P  "Y888  88888P' 
//
WHICHMEM
UIclass::State AnyTestRects::begin(TFT_eSprite& sprite, colours_t c)
{
    UIclass::begin(sprite, c);
    pSprite->fillScreen(colours.bg);
    pSprite->setTextFont(1);

    return State::push; // need to update display
}

WHICHMEM
uint32_t AnyTestRects::poll(void)
{
    uint32_t result = interval;
    if (intervalElapsed(100'000)) // every 100ms
    {
        state = State::next; // do next (and only) step
        phase = drawingRect;
    }
    return result;
}

WHICHMEM
UIclass::State AnyTestRects::update(Trigger trigger)
{
    State result = State::push; 

    switch (trigger.type)
    {
        default: // we don't react to that trigger type
            // Serial.print("meh ");
            result = reject(trigger);
            break;

        //----------------------------------------------------------------------
        case Trigger::eTriggerType::nextPhase:
            switch (phase)
            {
                default:    // nothing pending
                    result = State::done;
                    break;

                case drawingRect:
                    phase = idle;
                    randomRect();
                    break;
            }
            break;
    }

    state = result; // hang on to result for later

    return result;
}

WHICHMEM
void AnyTestRects::randomRect(void)
{
  int x,y, w, h;
  w = random(140); h = random(80);
  uint16_t colour = random(65536);

  do
  {
    x = random(pSprite->width());
    y = random(pSprite->height());
  } while (x+w > pSprite->width() || y+h > pSprite->height() - 25);

  pSprite->setViewport(x,y,w,h);
  pSprite->fillScreen(colour);

  char buf[50];
  sprintf(buf,"%dx%d @ %d,%d", w,h,x,y);
  
  pSprite->setTextColor(~colour);
  pSprite->setTextWrap(true);
  pSprite->drawString(buf,1,1);
  pSprite->resetViewport();
}


//==================================================================
//                               .d888 d8b                       
//                              d88P"  Y8P                       
//                              888                              
//     .d8888b .d88b.  88888b.  888888 888 888d888 88888b.d88b.  
//    d88P"   d88""88b 888 "88b 888    888 888P"   888 "888 "88b 
//    888     888  888 888  888 888    888 888     888  888  888 
//    Y88b.   Y88..88P 888  888 888    888 888     888  888  888 
//     "Y8888P "Y88P"  888  888 888    888 888     888  888  888 
// 
WHICHMEM
bool MainConfirm::buttonDoAction(UIbutton& but,  //<! button we're checking
                                 GTPoint& newPt, //<! screen touch info
                                 State& result)  //<! UI state 
{
    bool retVal = false;

    if (but.isIn(newPt))
    {
        if (but.isLifted())
        {
            retVal = true;
            result = State::push;
        }
        phase = pollButtons;
    }     
    return retVal;
}


WHICHMEM
UIclass::State MainConfirm::begin(TFT_eSprite& sprite, colours_t c)
{
    UIclass::begin(sprite, c);

    // set up screen sprite...
    // rounded rectangle
    pSprite->setViewport(boxX,boxY,boxW,boxH, true); // datum is viewport top left
    pSprite->fillRoundRect(0,0, boxW,boxH,boxR, TFT_BLACK);
    pSprite->fillRoundRect(2,2, boxW-4,boxH-4,boxR, colours.bg);

    // draw heading 
    drawHeader(superTask.headerText,boxR);

    // buttons...
    yes.begin(*this);
    no.begin(*this);

    // ... need bodging to absolute co-ordinates:
    bodgeButton(yes);
    bodgeButton(no);

    pSprite->resetViewport();

    return (state = State::push); // need to update display
}

WHICHMEM
UIclass::State MainConfirm::update(Trigger trigger)
{
    State result = State::done;

    switch (trigger.type)
    {
        default: // we don't react to that trigger type
            result = reject(trigger);
            break;

        //----------------------------------------------------------------------
        case Trigger::eTriggerType::pButtonWithLED:
        {
            currentTrigger = trigger; // keep the trigger and value(s)
            result = State::next;
            phase = pollButtons;

            ButtonWithLED& but = *trigger.trigger.pButtonWithLED;
            if (but.isChangedStatus() && TouchStatus::eStatus::ON == but.getExtendedStatus())
            {
// Serial.printf("confirm button %d\n", but.index);
                switch (but.index)
                {
                    default: result = State::done; phase = idle; break;
                    case BWL_NAV_DN_IDX: returnState = State::accept;  break;
                    case BWL_NAV_OP_IDX: returnState = State::abandon; break;
                }
            }
            else 
                result = State::done;
        }
            break;
        //----------------------------------------------------------------------
        case Trigger::eTriggerType::touchPoint:
        {
            GTPoint& newPt = trigger.trigger.touchPoint;
            if (isNewTouch(trigger))
            {
                // Serial.printf("x: %d, y: %d; last: %.3f; ", newPt.x, newPt.y, last);

                currentTrigger = trigger; // keep the trigger and value(s)
                result = State::next;

                if (buttonDoAction(yes, newPt, result)) // user says 'yes'
                    returnState = State::accept;

                if (buttonDoAction(no, newPt, result)) // user says 'no'
                    returnState = State::abandon;
            }
        } 
            break;

        //----------------------------------------------------------------------
        case Trigger::eTriggerType::nextPhase:
            switch (phase)
            {
                // at least one button has changed: poll until we've done them all
                case pollButtons:
                    if (yes.draw(pSprite)) { result = State::push; break; }
                    if (no.draw(pSprite)) { result = State::push; break; }

                    switch (returnState) // all drawn: time to return?
                    {
                        case State::abandon:  // yes, but we didn't confirm whatever it was
                            uiShared.unset();
                        case State::accept:   // yes, we want to do it!
                            superTask.flipper.popUI();
                            result = returnState;
                            break;

                        default: // not time to return
                            // back to idle
                            result = State::done;
                            phase = idle;                    
                            break;
                    }
                    break;

                default:
                    result = State::done;
                    break;
            }
            break;
    }
    return (state = result); // save and return state
}


//==================================================================
//                                                8888888888 d8b 888                  
//                                                888        Y8P 888                  
//                                                888            888                  
//    .d8888b   .d8888b .d88b.  88888b.   .d88b.  8888888    888 888  .d88b.  888d888 
//    88K      d88P"   d8P  Y8b 888 "88b d8P  Y8b 888        888 888 d8P  Y8b 888P"   
//    "Y8888b. 888     88888888 888  888 88888888 888        888 888 88888888 888     
//         X88 Y88b.   Y8b.     888  888 Y8b.     888        888 888 Y8b.     888     
//     88888P'  "Y8888P "Y8888  888  888  "Y8888  888        888 888  "Y8888  888     
//
/**
 * Get text for a given element of a scrollbox.
 * \return  'ok' if set, 
 *          'same' if unchanged, 
 *          'last' if set and element n is the last, 
 *          'sameLast' if unchanged and last
 *          'fail' if out of valid range
 */
WHICHMEM
ScrollerResult lineNumTextGen(int n,        //!< element number
                              char* buffer, //!< storage for text
                              int maxl)     //!< max space in storage
{
    ScrollerResult result = ScrollerResult::fail;
    const int maxLine{24};

    if (n >= 0)
    {
        if (n <= maxLine)
        {
            char myBuf[maxl+2];
            snprintf(myBuf, maxl, "Line %d", n+1);
            myBuf[maxl] = 0;
            if (0 != strcmp(myBuf, buffer))
            {
                strcpy(buffer, myBuf);
// Serial.printf("Put '%s' in %08X\n", buffer, (uint32_t) buffer);
                result = ScrollerResult::ok;
            }
            else
            {
// Serial.printf("'%s' already in %08X\n", buffer, (uint32_t) buffer);
                result = ScrollerResult::same;
            }

            // fix up result; replaces 'same' with 'sameLast' if 
            // it's the last element and the text is unchanged
            result = UIscroller::fixResult(result, maxLine == n);
        }
    }

    return result;
}

WHICHMEM
ScrollerResult fileSysTextGen(int n,        //!< element number
                              char* buffer, //!< storage for text
                              int maxl)     //!< max space in storage
{
    ScrollerResult result = ScrollerResult::fail;
    const int maxLine{fileSys.getCount()-1};

    if (n >= 0)
    {
        if (n <= maxLine)
        {
            char fnBuf[MAX_FILE_PATH];
            strcpy(fnBuf, fileSys.getPath(n));
            Settings::safe_zapchar(fnBuf, '.', 0);   // terminate at extension separator
            char* leaf = strrchr(fnBuf, '/');        // start at path separator...
            leaf = nullptr == leaf ? fnBuf : leaf+1; // ...actually, just after

            char myBuf[maxl+2];
            snprintf(myBuf, maxl, "%s", leaf);
            myBuf[maxl] = 0;
            if (0 != strcmp(myBuf, buffer))
            {
                strcpy(buffer, myBuf);
                result = ScrollerResult::ok;
            }
            else
            {
                result = ScrollerResult::same;
            }

            // fix up result; replaces 'same' with 'sameLast' if 
            // it's the last element and the text is unchanged
            result = UIscroller::fixResult(result, maxLine == n);
        }
    }

    return result;
}


WHICHMEM
UIclass::State MainSceneFiler::begin(TFT_eSprite& sprite, colours_t c)
{
    UIclass::begin(sprite, c);

    // set up screen sprite...
    pSprite->fillScreen(colours.bg);
    pSprite->fillRect(scroller.x-2,scroller.y-2,scroller.w+4,scroller.h+4,TFT_BLACK); // lazy!

    // ...and scroller with its animation sprite
    scroller.setColours(c);
    scroller.setFont(FontSetter::RADIO_LABEL);

    // start scroller at last-selected, or loaded scene, if possible
    if (uiShared.scrollDemoPos < 0) // hasn't been set before
        uiShared.scrollDemoPos = fileSys.getPathNumber(faderMonsterLast.scene + 2) * lh;
    if (uiShared.scrollDemoPos < 0) // loaded not in list...
        uiShared.scrollDemoPos = 0; // ...just set to top

    // N.B. uiShared.scrollDemoPos can be changed by begin()
    scroller.begin(mainLCDtask.getAnimationSprite(), uiShared.scrollDemoPos);

    // draw heading 
    drawHeader(superTask.headerText);
    headerX = pSprite->getCursorX();
    headerY = pSprite->getCursorY();

    // buttons
    load.begin(*this);
    save.begin(*this);
    rename.begin(*this);
    delFile.begin(*this);

    phase = drawingScroll;

    // begin() called after file rename or name change on save?
    // we've now set up all the required information...
//Serial.printf("Shared text: %s; reason: %d\n", uiShared.text, uiShared.reason);
    if (nullptr != uiShared.text)
    {
        FileMatch fileMatch{"s/", "csv"}, fileRename;
        char buf[MAX_FILE_PATH+1];
        char fileFrom[MAX_FILE_PATH+1];
        sprintf(buf,"%s%s.%s", fileMatch.path, uiShared.text, fileMatch.extn);

        switch (uiShared.reason)
        {
            default: // oops: all the wrong reasons!
                break;

            case UIshared::renameFile:
            {
                sprintf(fileFrom,"%s%s.%s", fileMatch.path, scroller.getCurrentElement(), fileMatch.extn);
                fileRename = {fileFrom, buf};
//Serial.printf("Rename '%s' to '%s'\n", fileFrom, buf);
                superTask.renameSettings(fileRename);
            }
                break;

            case UIshared::saveFile:
                superTask.saveSettings(buf);
                break;

            case UIshared::deleteFile:
                superTask.deleteSettings(buf);
                break;
        }

        // stuff has probably changed - take this into account
        // request mainLCDtask to regenerate file list
        mainLCDtask.updateFileList(updateReq, fileMatch, 0);
        while (!updateReq.isFinished())
            vTaskDelay(2);

        // now figure out where to scroll to
        int fileNum = fileSys.getPathNumber(buf+strlen(fileMatch.path));
//Serial.printf("File list update took %dus; fileNum of %s is %d\n", 
//                        updateReq.responseTime(),
//                        uiShared.text, fileNum);

        bool doScrollBegin = UIshared::deleteFile == uiShared.reason;
        if (fileNum >= 0)
        {
            uiShared.scrollDemoPos = fileNum * lh;
            doScrollBegin = true;
        }

        if (doScrollBegin)
            scroller.begin(mainLCDtask.getAnimationSprite(), uiShared.scrollDemoPos);

        // unset the pushed UI's parameters, so we don't accidentally do stale stuff
        uiShared.unset();
    }

    return (state = State::push); // need to update display
}

WHICHMEM
uint32_t MainSceneFiler::poll(void)
{
    uint32_t result = interval;
    if (intervalElapsed(40'000)) // every 40ms (25fps)
    //if (intervalElapsed(20'000)) // every 20ms (50fps)
    /*
    {
        state = State::next; // do next (and only) step
        phase = drawingScroll;
    }
    /*/
    {
// static int cc = 0;        
        int error = scroller.getScrollError();  // #pixels off exact alignment

        if (-1 == touchStart && 0 != error) // no touch, and misaligned
        {
            if (error < 0) // in top half...
                incr = -1;
            else
                incr = +1;
/*                
Serial.printf("%d ", error);
if (++cc > 20)
{
    Serial.println();
    cc = 0;
}
*/    
            incrementing = true;
            state = State::next;
            phase = drawingScroll;                
        }
        else 
        {
            if (incrementing)
            {
                incrementing = false; // all done
// Serial.printf("Stopped at '%s'\n", scroller.getCurrentElement()); 
            }
        }
    }
    //*/
    return result;
}

/**
 * Process a button.
 * Checks to see if touch is inside it; if so, it may need re-drawing so
 * phase is set to pollButtons.
 * \return true if touch lifted in button; file path was written to the provided buffer
 */
WHICHMEM
bool MainSceneFiler::buttonDoAction(UIbutton& but,  //<! button we're checking
                                    GTPoint& newPt, //<! screen touch info
                                    char* buf,      //<! space for file path, if relevant
                                    State& result)  //<! UI state 
{
    bool retVal = false;

    if (but.isIn(newPt))
    {
        if (but.isLifted())
        {
            sprintf(buf,"s/%s.csv",scroller.getCurrentElement());
            retVal = true;
            result = State::push;
        }
        phase = pollButtons;
    }     
    return retVal;
}

WHICHMEM
static int getFileNum(const char* fileName)
{
    char buf[MAX_FILE_PATH+1];
    sprintf(buf, "%s.csv", fileName); // we know it's a CSV file
    return fileSys.getPathNumber(buf); // does it exist?
}


WHICHMEM
static bool renameFileCheck(const char* fileName, char* headerText)
{
    bool result = false;

    if (nullptr != headerText) // can't update header if it doesn't exist!
    {
        Textifier t{headerText};
        int fileNum = getFileNum(fileName); // does file exist?
        int headerLen = strlen(headerText);
        bool hasStar = headerLen > 0 && '*' == headerText[headerLen - 1];

        t.s(headerText); // initialise header text to what it already is

        if (fileNum >= 0) // file already exists...
        {
            if (!hasStar) // ...but no star in header...
                t.c('*'); // ...add one
        }
        else // file doesn't exist...
        {
            if (hasStar) // ...but header has star...
                t.del(); // ...remove it
        }

        result = t.toTarget();
    }

    return result;
}


/**
 * Change header text depending on whether save target exists
 */
WHICHMEM
static bool saveFileCheck(const char* fileName, char* headerText)
{
    Textifier t{headerText};
    int fileNum = getFileNum(fileName); // does it exist?

    if (fileNum < 0) // doesn't exist
        t.s("Save ");
    else // proposed name does exist 
        t.s("Overwrite ");

    return t.s(fileName).toTarget();
}


WHICHMEM
UIclass::State MainSceneFiler::update(Trigger trigger)
{
    State result = State::done; 

    switch (trigger.type)
    {
        default: // we don't react to that trigger type
            result = reject(trigger);
            break;
        //----------------------------------------------------------------------
        case Trigger::eTriggerType::touchPoint:
        {
            GTPoint& newPt = trigger.trigger.touchPoint;
            if (isNewTouch(trigger))
            {
                currentTrigger = trigger; // keep the trigger and value(s)
                result = State::next;
                char buf[MAX_FILE_PATH+1]; // used for button actions

                //------------------------------------------------------
                if (scroller.isIn(newPt) && !scroller.isLifted())
                {
                    if (-1 == touchStart)
                        touchStart = scroller.getScrollpos() + newPt.y;
                    else
                    {
                        setScrollpos(touchStart - newPt.y); // deals with limits
                        phase = drawingTouch;
                    }
// Serial.printf("Touch at Y=%d; scrollPos=%d\n", newPt.y, scroller.getScrollpos());
                }
                else
                {
                    touchStart = -1;
                    // this is unreliable for some reason!
                    //incrementing = true; // make poll() say where we stopped
                }

                //------------------------------------------------------
                if (buttonDoAction(load, newPt, buf, result))
                    superTask.loadSettings(buf);
                
                if (buttonDoAction(save, newPt, buf, result))
                {
                    if (0 == strcmp(buf, faderMonsterLast.scene)) // updating loaded scene?
                        superTask.saveSettings(buf); // yes, just save it
                    else // no, elsewhere: implement "save as" functionality
                    {
                        strcpy(superTask.enteredText, scroller.getCurrentElement()); // initial value
                        uiShared.setup(UIshared::saveFile, superTask.enteredText, saveFileCheck);
                        saveFileCheck(uiShared.text, superTask.headerText);
                        superTask.flipper.pushUI(MAIN_UI_MainQwerty); // push to keyboard; will pop back with result
                    }                        
                }

                if (buttonDoAction(rename, newPt, buf, result))
                {
                    strcpy(superTask.enteredText, scroller.getCurrentElement()); // initial value
                    uiShared.setup(UIshared::renameFile, superTask.enteredText, renameFileCheck);
                    sprintf(superTask.headerText, "Rename %s", uiShared.text); // only record of original filename for QWERTY UI!
                    renameFileCheck(uiShared.text, superTask.headerText);
                    superTask.flipper.pushUI(MAIN_UI_MainQwerty); // push to keyboard; will pop back with result
                }

                if (buttonDoAction(delFile, newPt, buf, result))
                {
                    // confirm dialogue needs to ask about the file to be deleted
                    strcpy(superTask.enteredText, scroller.getCurrentElement());
                    sprintf(superTask.headerText, "Delete %s?", superTask.enteredText);

                    // when the UI pops back, we may want to delete this file
                    uiShared.setup(UIshared::deleteFile, superTask.enteredText); // header won't change
                    superTask.flipper.pushUI(MAIN_UI_MainConfirm); // push to confirm dialogue; will pop back with result
                }
            }
        }
            break;

        //----------------------------------------------------------------------
        case Trigger::eTriggerType::nextPhase:
            switch (phase)
            {
                default:    // nothing pending
                    break;

                // at least one button has changed: poll until we've done them all
                case pollButtons:
                    if (load.draw(pSprite)) { result = State::push; break; }
                    if (save.draw(pSprite)) { result = State::push; break; }
                    if (rename.draw(pSprite)) { result = State::push; break; }
                    if (delFile.draw(pSprite)) { result = State::push; break; }
                    // none left - back to idle and fall through
                    phase = idle;
                    break;
                    
                case drawingTouch:
                    scroller.draw(pSprite);
                    scroller.shadeEnds(*this, TFT_BLACK, 0, 192, lh*3/2);
                    phase = drawingHeader;
                    result = State::push;
                    break;

                case drawingScroll:
                    scrollUp();
                    phase = drawingHeader;
                    result = State::push;
                    break;

                case drawingHeader:
                {
                    int currentElementNum = scroller.getCurrentElementNumber();

                    if (lastElementNum != currentElementNum) // different element is selected...
                    {
                        lastElementNum = currentElementNum;
                        drawHeaderText();
                        result = State::push;
                    }
                    phase = idle;
                }
                    break;

            }
            break;
    }

    return (state = result); // hang on to result for later
}


WHICHMEM
void MainSceneFiler::setScrollpos(int newPos)
{
    if (newPos < 0) newPos = 0;
    if (limit > 0 && newPos >= limit) newPos = limit;

    if (ScrollerResult::last == scroller.setScrollpos(newPos))
    {
        limit = (scroller.getLastElementNumber() /* + lc/2 + 1*/)*lh;
// Serial.printf("Limit is %d (element %d)\n", limit, scroller.getLastElementNumber());        
    }
    uiShared.scrollDemoPos = newPos; // stash for later return
}

WHICHMEM
void MainSceneFiler::scrollUp(void)
{
    // Increment MUST divide lh (line height) or Bad Stuff Happens!
    // The setScrollpos() method updates the stored text and animation sprite...
    int newPos = scroller.getScrollpos() + incr;
    if (newPos <= 0) 
    {
        incr = theStep;
        limit = -1;
    }
    if (limit > 0 && newPos >= limit)
    {
        incr = -theStep;
    }
    setScrollpos(newPos);

    // ...now render to the screen sprite
    scroller.draw(pSprite);
    scroller.shadeEnds(*this, TFT_BLACK, 0, 192, lh*3/2);
// Serial.print('.');    
}

WHICHMEM
void MainSceneFiler::drawHeaderText(void)
{
    // pad to last width and draw text
    pSprite->setTextPadding(lastHeaderWidth);
    UIclass::drawHeaderText(scroller.getCurrentElement(), headerX, headerY);
    pSprite->setTextPadding(0);

    // stash this text's width ready for next draw
    // textWidth() doesn't seem to work with smoothed font
    lastHeaderWidth = pSprite->getCursorX() - headerX;
}
//==================================================================
//
//                     888                           8888888b.  d8b          888                       
//                     888                           888   Y88b Y8P          888                       
//                     888                           888    888              888                       
//     .d8888b .d88b.  888  .d88b.  888  888 888d888 888   d88P 888  .d8888b 888  888  .d88b.  888d888 
//    d88P"   d88""88b 888 d88""88b 888  888 888P"   8888888P"  888 d88P"    888 .88P d8P  Y8b 888P"   
//    888     888  888 888 888  888 888  888 888     888        888 888      888888K  88888888 888     
//    Y88b.   Y88..88P 888 Y88..88P Y88b 888 888     888        888 Y88b.    888 "88b Y8b.     888     
//     "Y8888P "Y88P"  888  "Y88P"   "Y88888 888     888        888  "Y8888P 888  888  "Y8888  888     
//
// 
// Return hue based on angle: 0=red, 60=yellow etc
WHICHMEM
uint16_t MainColourPicker::angleToHue(int a)
{
  uint16_t result = TFT_BLACK;
  if (a < 0) a += 720; // deal with reasonable negative angles
  a %= 360;
  int s = a/60;
  a = a - s*60;
  a = 255-a*255/60;

  switch (s)
  {
    case 0: result = TFT_eSPI::alphaBlend(a,TFT_RED,    TFT_YELLOW ); break;
    case 1: result = TFT_eSPI::alphaBlend(a,TFT_YELLOW, TFT_GREEN  ); break;
    case 2: result = TFT_eSPI::alphaBlend(a,TFT_GREEN,  TFT_CYAN   ); break;
    case 3: result = TFT_eSPI::alphaBlend(a,TFT_CYAN,   TFT_BLUE   ); break;
    case 4: result = TFT_eSPI::alphaBlend(a,TFT_BLUE,   TFT_MAGENTA); break;
    case 5: result = TFT_eSPI::alphaBlend(a,TFT_MAGENTA,TFT_RED    ); break;
    default:
      break;
  }
  return result;
}

// N.B. TFT_eSPI angles for arcs have 0 at the 6 o'clock position
WHICHMEM
void MainColourPicker::hueCircle(int x, int y, int r, int ir, uint16_t bgcolour)
{
  TFT_eSprite& tft = *pSprite;

  for (int ii=0;ii<60;ii++)
  {
    int i = ii;
    int a = i + 181;

    tft.drawArc(x,y,r,ir, (i    )%360,(i+  1)%360, angleToHue(a    ), bgcolour); // red - yellow
    tft.drawArc(x,y,r,ir, (i+ 60)%360,(i+ 61)%360, angleToHue(a+ 60), bgcolour); // yellow - green
    tft.drawArc(x,y,r,ir, (i+120)%360,(i+121)%360, angleToHue(a+120), bgcolour); // green - cyan
    tft.drawArc(x,y,r,ir, (i+180)%360,(i+181)%360, angleToHue(a+180), bgcolour); // cyan - blue
    tft.drawArc(x,y,r,ir, (i+240)%360,(i+241)%360, angleToHue(a+240), bgcolour); // blue - magenta
    tft.drawArc(x,y,r,ir, (i+300)%360,(i+301)%360, angleToHue(a+300), bgcolour); // magenta - red
  }
}

WHICHMEM
void MainColourPicker::gradients(int x, int x2, int y, int w, int h, uint16_t c)
{
  TFT_eSprite& tft = *pSprite;

  tft.fillRectVGradient( x,y,w,h, TFT_WHITE, c);
  tft.fillRectVGradient(x2,y,w,h, TFT_BLACK, c);
}

// convert angle in radians to TFT_eSPI angle
WHICHMEM
int MainColourPicker::rad2TFT(float rad)
{
  return (int)(-90 + 360 - rad*180.0f/PI) % 360;
}

/** 
 * Mark the selected hue.
 * Hue angle zero is at 12 o'clock, whereas TFT_eSPI zero is 6 o'clock,
 * and conventional at 3 o'clock and runs anticlockwise. Sigh.
 */
WHICHMEM
void MainColourPicker::unMarkHue(
             int cx, int cy,  // selection ring centre...
             int cr,          // ...and radius:outer...
             int cri,         // ...and inner
             int mr,          // marker radius
             float a,         // conventional angle, ±pi
             int& mx,   // return screen position of marker
             int& my)
{
  TFT_eSprite& tft = *pSprite;

  int crm = (cr+cri)/2;
  mx = crm * cosf(oldAngle) + cx;
  my = cy - crm * sinf(oldAngle);

  //tft.drawCircle(mx,my,mr,TFT_BLACK);
  tft.drawArc(mx,my,mr,mr-2, 0,360, TFT_BLACK,TFT_BLACK);
  for (int i=-10;i<11;i++)
  {
    int tftAngle = rad2TFT(oldAngle)+i;
    int hueAngle = tftAngle + 180;
    tftAngle = (tftAngle + 360) % 360;
    tft.drawArc(cx,cy,cr,cri, tftAngle, tftAngle+1, angleToHue( hueAngle), TFT_BLACK);
  }
}

WHICHMEM
uint16_t MainColourPicker::markHue(
             int cx, int cy,  // selection ring centre...
             int cr,          // ...and radius:outer...
             int cri,         // ...and inner
             int mr,          // marker radius
             float a,         // conventional angle, ±pi
             int& mx,   // return screen position of marker
             int& my)
{
  TFT_eSprite& tft = *pSprite;

  int crm = (cr+cri)/2;
  oldAngle = a;
  mx = crm * cosf(oldAngle) + cx, my = cy - crm * sinf(oldAngle);
  //tft.drawCircle(mx,my,mr,TFT_LIGHTGREY);
  int tftAngle = rad2TFT(oldAngle);
  int hueAngle = tftAngle + 180;
  uint16_t hue = angleToHue( hueAngle);
  tft.drawArc(mx,my,mr,mr-2, 0,360, TFT_LIGHTGREY,hue);

  return hue;
}

WHICHMEM
bool MainColourPicker::isOldAngle(float a)
{
  return fabs(a - oldAngle) < PI/180; // angles differ by less than one degree
}

WHICHMEM
void MainColourPicker::drawFatRect(int x, int y, int w, int h, int t, int colour)
{
  TFT_eSprite& tft = *pSprite;

  if (2*t >= h || 2*t >= w) // huge thickness means...
    tft.fillRect(x,y,w,h,colour);
  else
  {
    tft.fillRect(x,    y,    w,t,    colour);
    tft.fillRect(x,    y+h-t,w,t,    colour);
    tft.fillRect(x,    y+t,  t,h-2*t,colour);
    tft.fillRect(x+w-t,y+t,  t,h-2*t,colour);
  }    
}


WHICHMEM
uint16_t MainColourPicker::getBlend(float l, uint16_t top, uint16_t hue)
{
  return TFT_eSPI::alphaBlend(l*255+0.5f, top, hue);
}


WHICHMEM
uint16_t MainColourPicker::markGradient(
                      int x, int y, int w, int h, // gradient rectangle
                      uint16_t hue, uint16_t top, // colours
                      int d,                 // depth of marker
                      float l, float& oldL)   // fractional level (from bottom)
{
  TFT_eSprite& tft = *pSprite; 

  int hh = y+(1-oldL)*h;

  if (l != oldL) // might be just changing hue
    drawFatRect(x-2, hh-d/2, w+4, d+1, 2, TFT_BLACK);

  // draw part of the gradient using a viewport
  // needs a bug fix in TFT_eSPI
  tft.setViewport(x-2, hh-d/2, w+4, d+1, false);
  tft.fillRectVGradient(x,y,w,h,top,hue);
  tft.resetViewport();

  oldL = l;
  hh = y+(1-oldL)*h;
  drawFatRect(x-2, hh-d/2, w+4, d+1, 2, top==TFT_WHITE?TFT_DARKGREY:TFT_LIGHTGREY);

  return getBlend(l, top, hue);
}

WHICHMEM
bool MainColourPicker::isSameLevel(float level, float oldLevel, uint16_t hue, uint16_t top)
{
  /*
  Serial.printf("%.3f -> %.3f; %04X -> %04X\n", oldLevel, level,
          tft.alphaBlend(oldLevel*255+0.5f, top, hue),
          tft.alphaBlend(   level*255+0.5f, top, hue) 
  );
  */
  return getBlend(level,    top, hue)
      == getBlend(oldLevel, top, hue);
}

// render what settings look like inside hue circle
// Hack hack - it's a 115x60 area
WHICHMEM
void MainColourPicker::drawSettingsExample(void)
{
  TFT_eSprite& tft = *pSprite; 

  int yp = 100;
  // Main background:
  //tft.fillRect(65,yp,115,60, bgColour);
  // ... but save time by not overwriting with hue:
  tft.fillRect(65,yp,      115,60-10-15, bgColour);
  tft.fillRect(65,yp+60-10,115,   10   , bgColour);
  tft.fillRect(65,    yp+60-25, 10,   15   , bgColour);
  tft.fillRect(65+105,yp+60-25, 10,   15   , bgColour);
  //tft.setCursor(70,95);
  tft.setTextDatum(TL_DATUM); 
  tft.setTextColor(textColour);
  tft.drawString("Text", 75, yp+5, 4);
  tft.fillRect(75,yp+60-10-15,95,15, hue);
}


WHICHMEM
void MainColourPicker::showColours(void)
{
  TFT_eSprite& tft = *pSprite; 

  tft.setTextDatum(TL_DATUM); 

  char buffer[Textifier::MAX_STRING];
  Textifier t{buffer};

  tft.setTextColor(TFT_WHITE);
  tft.setTextFont(1);

  if (t.z().s(" Hue: ").x4(hue).toTarget())
  {
    tft.fillRect(90,60,70,10,TFT_BLACK);
    tft.drawString(buffer, 90,60);
  }

  if (t.z().s("Text: ").x4(textColour).toTarget())
  {
    tft.fillRect(90,70,70,10,TFT_BLACK);
    tft.drawString(buffer, 90,70);
  }

  if (t.z().s("Bgnd: ").x4(bgColour).toTarget())
  {
    tft.fillRect(90,80,70,10,TFT_BLACK);
    tft.drawString(buffer, 90,80);
  }
}

WHICHMEM
bool MainColourPicker::buttonDoAction(UIgraphicButton& but,  //<! button we're checking
                                 GTPoint& newPt, //<! screen touch info
                                 State& result)  //<! UI state 
{
    bool retVal = false;

    if (but.isIn(newPt,1))
    {
        if (but.isLifted())
        {
            retVal = true;
        }
        result = State::next;
        phase = pollButtons;
    }     
    return retVal;
}

WHICHMEM
UIclass::State MainColourPicker::begin(TFT_eSprite& sprite, colours_t c)
{
    UIclass::begin(sprite, c);

    pSprite->fillScreen(TFT_BLACK);
    hueCircle(hueX,hueY, 100,80, TFT_BLACK);            // hue circle
    hue = markHue(hueX,hueY, 100,80, 13, oldAngle, mx, my); // mark to get initial hue
    gradients(240,280, 20,20,200, hue);                 // text and background gradients

    // gradient markers
    textColour = markGradient(240,20,20,200, hue,TFT_WHITE, 9, textLevel, textLevel);
    bgColour   = markGradient(280,20,20,200, hue,TFT_BLACK, 9, bgLevel, bgLevel);

    drawSettingsExample();  // text + foreground + background
    showColours();          // hex values for the current colours

    buttonTFT.draw(pSprite);
    buttonRing.draw(pSprite);
    buttonKey.draw(pSprite);
    return (state = State::push); // need to update display
}

WHICHMEM
UIclass::State MainColourPicker::update(Trigger trigger)
{
    State result = State::push; 

    switch (trigger.type)
    {
        default: // we don't react to that trigger type
            result = reject(trigger);
            break;
        //----------------------------------------------------------------------
        case Trigger::eTriggerType::touchPoint:
        {
            // assume the touch point is not interesting
            phase = idle;
            result = State::done;
            if (!isNewTouch(trigger))
                break; // ...it's not!

            GTPoint lastTouch = trigger.trigger.touchPoint;
            currentTrigger = trigger; // keep the trigger and value(s)
            gradientOnly = true; // assume user touched text or background gradient

            // Are we in the colour circle - if so select hue
            dx = lastTouch.x - hueX; dy = lastTouch.y - hueY;
            touchRadius = sqrtf(dx*dx+dy*dy);
            touchAngle = atan2(hueY - lastTouch.y, lastTouch.x - hueX);
            if (touchRadius < 105.0f && touchRadius > 70.0f && !isOldAngle(touchAngle))
            {
                gradientOnly = false; // change hue and both gradients
                phase = doUnMarkHue;
                result = State::next;
                break; // done, and don't want to hit corner buttons
            }


            // see if we're in the text or background sliders
            if (lastTouch.x>=230 && lastTouch.y>=18 && lastTouch.y<=222)
            {
                newLevel = (220 - lastTouch.y)/200.0f;
                newLevel = constrain<float>(newLevel,0.0f,1.0f);

                if (lastTouch.x<270)
                {
                    if (!isSameLevel(newLevel,textLevel, hue,TFT_WHITE))
                    {
                        phase = doMarkText;
                        result = State::next; // gonna draw something!
                    }
                }
                else            
                {
                    if (!isSameLevel(newLevel,bgLevel, hue,TFT_BLACK))
                    {
                        phase = doMarkBg;
                        result = State::next; // gonna draw something!
                    }
                }
                break; // done, and don't want to hit corner buttons
            }
            

            // change a strip's colour scheme?
            if (buttonDoAction(buttonTFT, lastTouch, result)) // will change drawing request state
            {
                colours = {hue,bgColour,textColour}; 
                for (int i=0;i<NUM_POTS;i++)
                {
                    TouchStatus& stripTouch = StripTask::getStripPotTouch(i);
                    if (TouchStatus::eStatus::LONG == stripTouch.getExtendedStatus())
                    {
                        faderMonsterSettings.stripsConfig.colours[i].scribble = colours;
                        StripTask::getStripTask(i).tftColourChanged();
                    }
                }
            }

            // change a ring LED's colour?
            if (buttonDoAction(buttonRing, lastTouch, result))
            {
                uint32_t LEDcolour = pSprite->color16to24(bgColour); // allow brightness control
                for (int i=0;i<NUM_POTS;i++)
                {
                    TouchStatus& stripTouch = StripTask::getStripPotTouch(i);
                    if (TouchStatus::eStatus::LONG == stripTouch.getExtendedStatus())
                    {
                        faderMonsterSettings.stripsConfig.colours[i].ringLEDs.colour = LEDcolour;
                        StripTask::getStripTask(i).tftColourChanged();
                    }
                }
            }

            // change a key LED's colour?
            if (buttonDoAction(buttonKey, lastTouch, result))
            {
                uint32_t LEDcolour = pSprite->color16to24(bgColour); // allow brightness control
                for (int i=0;i<NUM_POTS;i++)
                {
                    TouchStatus& stripTouch = StripTask::getStripPotTouch(i);
                    if (TouchStatus::eStatus::LONG == stripTouch.getExtendedStatus())
                    {
                        faderMonsterSettings.stripsConfig.colours[i].buttonLED.colour = LEDcolour;
                        StripTask::getStripTask(i).tftColourChanged();
                    }
                }
            }
        }
            break;
        
        //----------------------------------------------------------------------
        case Trigger::eTriggerType::nextPhase:
            switch (phase)
            {
                case pollButtons:
                    if (buttonTFT.draw(pSprite)) { result = State::push; break; }
                    if (buttonRing.draw(pSprite)) { result = State::push; break; }
                    if (buttonKey.draw(pSprite)) { result = State::push; break; }
                    phase = idle;

                default:    // nothing pending
                    result = State::done;
                    break;

                case doUnMarkHue:
                    unMarkHue(hueX,hueY, 100,80, mr, touchAngle, mx, my);
                    phase = doMarkHue;
                    break;

                case doMarkHue:
                    hue = markHue(hueX,hueY, 100,80, mr, touchAngle, mx, my);
                    phase = doGradients;
                    break;

                case doGradients: // draw both text and background gradients
                    gradients(240,280, 20,20,200, hue);
                    // fall through to markers, to avoid flickering

                case doMarkText: // draw text gradient marker
                    if (!gradientOnly) newLevel = textLevel;
                    textColour = markGradient(240,20,20,200, hue,TFT_WHITE, 9, newLevel, textLevel);
                    //phase = gradientOnly?doDrawColours:doMarkBg;
                    phase = doDrawColours;
                    if (gradientOnly) // not drawing both markers
                        break;
                    // fall through to other marker, to avoid flickering

                case doMarkBg: // draw background gradient marker
                    if (!gradientOnly) newLevel = bgLevel;
                    bgColour = markGradient(280,20,20,200, hue,TFT_BLACK, 9, newLevel, bgLevel);
                    phase = doDrawColours;
                    break;
                           
                case doDrawColours:
                    showColours();
                    phase = doDrawExample;
                    break;
                    
                case doDrawExample:
                    drawSettingsExample();
                    phase = idle;
                    break;

                case doDrawPoint:
                {
                    GTPoint lastTouch = currentTrigger.trigger.touchPoint;
                    pSprite->fillRect(lastTouch.x, lastTouch.y, 2,2, TFT_RED);
                    phase = idle;
                }
                    break;
            }
            break;
    }

    return (state = result); // hang on to result for later
}

//==================================================================
//
//                                            888             
//                                            888             
//                                            888             
//     .d88888 888  888  888  .d88b.  888d888 888888 888  888 
//    d88" 888 888  888  888 d8P  Y8b 888P"   888    888  888 
//    888  888 888  888  888 88888888 888     888    888  888 
//    Y88b 888 Y88b 888 d88P Y8b.     888     Y88b.  Y88b 888 
//     "Y88888  "Y8888888P"   "Y8888  888      "Y888  "Y88888 
//         888                                            888 
//         888                                       Y8b d88P 
//         888                                        "Y88P"  
// 
static constexpr char kbds[][4][15]
{
    {"qwertyuiop","asdfghjkl;","zxcvbnm,./",    "\x01\x14 \x12\x13"},
    {"QWERTYUIOP","ASDFGHJKL:","ZXCVBNM<>?",    "\x02\x14 \x12\x13"},
    {"!\x22#$%^&*()","1234567890","_+-=[]{}'@", "\x03\x14 \x12\x13"},
};

WHICHMEM
const image_4bit_info* MainQwerty::getKeyCap(char c)
{
    const image_4bit_info* img = &keycap28_info; // assume letter keys  
    switch (c)
    {
        default:
            break;

        case ' ':
            img = &keycap90_info;
            break;

        case '\x01':
            img = &keycap54_Aa_info;
            break;

        case '\x02':
            img = &keycap54_A1_info;
            break;

        case '\x03':
            img = &keycap54_1a_info;
            break;

        case '\x11':
            img = &keycap54_info;
            break;

        case '\x12':
            img = &keycap54_larr_info;
            break;

        case '\x13':
            img = &keycap54_tick_info;
            break;

        case '\x14':
            img = &keycap54_cross_info;
            break;
    } 
    return img;
}

WHICHMEM
void MainQwerty::drawRow(const char* keys, int row, int off)
{
    const image_4bit_info* img = &keycap28_info; // assume letter keys
    size_t cols = strlen(keys);
    char buf[2]{0};
    int x = off+kXoff, y = kbdTop + (kHeight + kPadding)*row;
    for (size_t i=0;i<cols;i++)
    {
        *buf = keys[i];
        img = getKeyCap(keys[i]);

        if (buf[0] <= ' ')
            pSprite->fillRect(x+2,y+2, img->width - 4, img->height - 4, colours.txt);
        drawButton(x,y,*img, tempCmap, buf[0]>' '?buf:nullptr, kWidth/2,3);
        x += img->width + kPadding;
    }
}

WHICHMEM
void MainQwerty::drawKeyboard(int& n)
{
    uint16_t cmap[16];
    FontSetter::setFreeFont(*pSprite,&FreeSansBold9pt7b);
    pSprite->setTextDatum(TC_DATUM);

    tempCmap = makeCmap(cmap, TFT_BLACK, colours.bg);
    pSprite->setTextColor(colours.fg, cmap[15], false); // no background fill

    if (n >= COUNT_OF(kbds)) n = 0;

    pSprite->fillRect(0,kbdTop,pSprite->width(),4*(kHeight+kPadding),colours.bg);
    drawRow(&kbds[n][0][0],0,0);
    drawRow(&kbds[n][1][0],1,(kWidth + kPadding) / 4);
    drawRow(&kbds[n][2][0],2,(kWidth + kPadding) / 2);
    drawRow(&kbds[n][3][0],3,0);

    tempCmap = nullptr;
}

/**
 * Re-draw the entered text string
 * \return true if header needs re-drawing too
 */
WHICHMEM
bool MainQwerty::drawEntry(char* s)
{
    bool result = nullptr != uiShared.updateHeader
               && (*uiShared.updateHeader)(s, superTask.headerText);
    bool redText = nullptr != strchr(superTask.headerText, '*');

    FontSetter::loadFont(*pSprite,FontSetter::TEXT_ENTRY); // cheap if already loaded
    pSprite->setTextDatum(TL_DATUM);
    pSprite->setTextColor(redText?TFT_RED:colours.fg, colours.bg, true); // no background fill
    pSprite->drawString(s,xo+xh+15,yo+yh+2);
    pSprite->setTextPadding(0);

    return result;
}

WHICHMEM
char MainQwerty::whichKey(int x, int y)
{
    char result = 0; // Not A Key
    x -= kXoff;

    //Serial.printf("x: %d, y: %d; ");
    do
    {
        if (y < kbdTop)
            break;

        y = (y - kbdTop)/(kHeight + kPadding); // figure out row number
        //Serial.printf("row: %d; ", y);
        if (y > 3) // beyond bottom row 
            break;

        switch (y)
        {
            default:
                break;
            case 1:
                x -= (kWidth + kPadding) / 4;
                break;
            case 2:
                x -= (kWidth + kPadding) / 2;
                break;
        }

        if (3 != y) // simple keys
        {
            x /= kWidth + kPadding; // column number
            //Serial.printf("col: %d; ", x);
            if ((size_t) x >= strlen(kbds[kbd][y])) // off the right
                break;
            result = kbds[kbd][y][x];
            //Serial.printf("char: %c", result);
        }
        else // row 4
        {
            const char* rowChars = kbds[kbd][y];
            size_t nKeys = strlen(rowChars);
            for (size_t i=0;i < nKeys && 0 == result;i++)
            {
                const image_4bit_info* img = getKeyCap(rowChars[i]);
                if (x < img->width)
                    result = rowChars[i];
                x -= img->width + kPadding;
            }
            //Serial.printf("Key: %02X\n", result);
        }
    } while (0);
    //Serial.println();

    return result;
}

WHICHMEM
UIclass::State MainQwerty::begin(TFT_eSprite& sprite, colours_t c)
{
    State result = State::push;
    UIclass::begin(sprite, c); // do standard setup
    kbdTop = pSprite->height() - (kHeight + kPadding)*4 - 10;

    // clear screen
    pSprite->fillScreen(colours.bg);

    // draw heading 
    drawHeader(superTask.headerText);

    // preset text choices
    FontSetter::setFreeFont(*pSprite,&FreeSansBold9pt7b);
    pSprite->setTextColor(colours.fg, colours.bg, false); // no background fill

    // draw the initial keyboard
    drawKeyboard(kbd);

    // draw initial entry, if any
    strcpy(entryBuffer, superTask.enteredText);
    drawEntry(entryBuffer);

    return (state = result); // save and return state
}

WHICHMEM
UIclass::State MainQwerty::update(Trigger trigger)
{
    State result = State::done;

    switch (trigger.type)
    {
        default: // we don't react to that trigger type
            result = reject(trigger);
            break;
        //----------------------------------------------------------------------
        case Trigger::eTriggerType::nextPhase:
        {
            switch (phase)
            {
                default:
                    phase = idle;
                    break;

                case drawingKeyboard:
                    drawKeyboard(kbd);
                    result = State::push;
                    phase = drawingBlank;
                    break;

                case drawingKey:
                {
                    char buf[2]{0};

                    phase = idle;
                    result = State::push;
                    if (currentKey > ' ') // can't draw a newline!
                    {
                        FontSetter::setFreeFont(*pSprite,&FreeSansBold18pt7b);
                        pSprite->setTextColor(colours.fg, colours.bg, true); // no background fill
                        pSprite->setTextDatum(TC_DATUM);
                        *buf = currentKey;
                        blankTheChar();
                        pSprite->drawString(buf,xo+15,yo+2);
                    }
                    else if (' ' == currentKey)
                    {
                        const int indent = 4;
                        blankTheChar();
                        pSprite->setViewport(xo,yo,xh,yh);
                        pSprite->fillRect(indent,  yh*2/3,xh-indent*2,  4,colours.fg);
                        pSprite->fillRect(indent+2,yh*2/3,xh-indent*2-4,2,colours.bg);
                        pSprite->resetViewport();
                    }
                    else
                        result = State::next;
                }
                    break;

                case drawingBlank:
                    blankTheChar();
                    result = State::push;
                    phase = drawingBuffer;
                    break;

                case drawingBuffer:
                {
                    phase = idle;
                    if (!keyIsActioned)
                    {
                        Textifier t{entryBuffer, sizeof entryBuffer};

                        t.s(entryBuffer); // preset to existing value
                        switch (currentKey)
                        {
                            default:
                                t.c(currentKey); // append new keystroke
                                break;

                            case '\x12': // back-arrow
                                t.del(); // delete one character, if possible
                                break;

                            case 0:
                            case '\x01' ... '\x03':
                                // done in drawingKeyboard phase
                                break;

                            case '\x14': // cross
                            case '\x13': // tick
                            case '\n':   // tick -> newline
                                // never get here, touch trigger already popped UI
                                break;
                        }
                        
                        // draw if needed; have to load font to set padding
                        FontSetter::loadFont(*pSprite,FontSetter::TEXT_ENTRY);
                        pSprite->setTextDatum(TL_DATUM);
                        if (t.setPadding(pSprite).toTarget()) // did text buffer change?
                        {
                            if (drawEntry(t.get())) // yes, draw, and maybe...
                                phase = drawingHeader; // ...request header re-draw
                            result = State::push;
                        }
                    }
                    currentKey = 0;
                    keyIsActioned = true;
                }
                    break;
                
                case drawingHeader:
                    drawHeader(superTask.headerText);
                    result = State::push;
                    phase = idle;
                    break;
            }
        }
            break;

        //----------------------------------------------------------------------
        case Trigger::eTriggerType::touchPoint:
        {
            GTPoint& newPt = trigger.trigger.touchPoint;
            if (isNewTouch(trigger))
            {
                currentTrigger = trigger; // keep the trigger and value(s)
                char theKey = whichKey(newPt.x, newPt.y);
                bool isLifted{255 == newPt.reserved};

                // may want to draw something, so default to next phase
                result = State::next;

                switch (theKey)
                {
                    case '\x13': // tick
                        //theKey = '\n';
// Serial.println();
                        if (isLifted)
                        {
                            strcpy(superTask.enteredText, entryBuffer);
                            superTask.flipper.popUI();
                            result = State::accept;
                        }
                        break;

                    default:
                        if (theKey != currentKey && !isLifted) // record key on touch
                        {
                            currentKey = theKey;
                            phase = drawingKey;
                        }
                        if (isLifted)
                        {
                            phase = drawingBlank;
                        }
                        break;

                    case '\x12': // back-arrow
                        currentKey = theKey;
                        phase = drawingBlank;
                        break;

                    case '\x14': // cross
                        if (isLifted)
                        {
                            uiShared.unset(); // pretend we have no reason, return nothing
                            result = State::abandon;
                            superTask.flipper.popUI();
                        }
                        break;

                    case '\x01':
                    case '\x02':
                    case '\x03':
                        if (isLifted)
                        {
                            kbd++;
                            phase = drawingKeyboard;
                        }
                        break;
                }

                if (isLifted)
                    actionKey(currentKey);
            }
        }
            break;
    }
    return (state = result); // save and return state
}

//    8888888888                       88888888888                         
//    888                                  888                             
//    888                                  888                             
//    8888888    888  888 88888b.  888d888 888  888  888 88888b.   .d88b.  
//    888        `Y8bd8P' 888 "88b 888P"   888  888  888 888 "88b d8P  Y8b 
//    888          X88K   888  888 888     888  888  888 888  888 88888888 
//    888        .d8""8b. 888 d88P 888     888  Y88b 888 888  888 Y8b.     
//    8888888888 888  888 88888P"  888     888   "Y88888 888  888  "Y8888  
//                        888                                              
//                        888                                              
//                        888                                              
// 

WHICHMEM
UIclass::State MainExprTune::drawBarTo(float pos)
{
    State result = State::next;
    int w = 0,x;

    if (pos > max)
    {
        w = (int)((pos - max)*barW / 2.0f);
        x = barX + (int)((max+1)*barW / 2.0f);
        if (w > 0) 
        {
            max = pos;
            w++;
            x--;
        }
    }
    else if (pos < min)
    {
        w = (int)((min - pos)*barW / 2.0f);
        x = barX + (int)((pos+1)*barW / 2.0f);
        if (w > 0) 
        {
            min = pos;
            w++;            
        }
    }
    if (w > 0)
    {
        pSprite->fillRect(x,barY,w,barH, colours.fg);
        //Serial.printf("pos: %.3f, min: %.3f, max: %.3f\n", pos, min, max);
        result = State::push;
    }
    return result;
}

WHICHMEM
bool MainExprTune::buttonDoAction(UIbutton& but,  //<! button we're checking
                                  GTPoint& newPt, //<! screen touch info
                                  State& result)  //<! UI state 
{
    bool retVal = false;

    if (but.isIn(newPt))
    {
        if (but.isLifted())
        {
            retVal = true;
            result = State::push;
        }
        phase = pollButtons;
    }     
    return retVal;
}

WHICHMEM
UIclass::State MainExprTune::begin(TFT_eSprite& sprite, colours_t c)
{
    State result = State::push;
    UIclass::begin(sprite, c); // do standard setup

    // clear screen
    pSprite->fillScreen(colours.bg);

    // draw heading 
    drawHeader("Tune pedal");
    
    // preset text choices
    FontSetter::setFreeFont(*pSprite,&FreeSansBold9pt7b);
    pSprite->setTextColor(colours.fg, colours.bg, false); // no background fill
    pSprite->setTextDatum(TC_DATUM);

    const int d = 2;
    pSprite->fillRect(barX-d,barY-d,barW+2*d, barH+2*d, TFT_BLACK);
    pSprite->fillRect(barX,barY,barW, barH, colours.bg);

    // buttons
    set.setColours(c); set.setFont(FontSetter::RADIO_LABEL); set.draw(pSprite);
    clear.setColours(c); clear.setFont(FontSetter::RADIO_LABEL); clear.draw(pSprite);
    autocal.setColours(c); autocal.setFont(FontSetter::RADIO_LABEL); autocal.draw(pSprite);

    return (state = result); // save and return state
}

/**
 * Draw a float into a preset viewport (which is reset on exit).
 */
WHICHMEM
UIclass::State MainExprTune::_setFloat(float f, char* stash)
{
    FontSetter::setFreeFont(*pSprite,&FreeSans9pt7b);
    pSprite->setTextColor(colours.fg, colours.bg, false); // no background fill
    pSprite->setTextDatum(TL_DATUM);

    Textifier t{stash};
    bool changed = t.f(f, "% .3f").toTarget();
    if (changed)
        setText(stash, false);
    pSprite->resetViewport();

    return changed
            ?State::push
            :State::next;
}

WHICHMEM
UIclass::State MainExprTune::update(Trigger trigger)
{
    State result = State::done;

    switch (trigger.type)
    {
        default: // we don't react to that trigger type
            result = reject(trigger);
            break;
        //----------------------------------------------------------------------
        case Trigger::eTriggerType::touchPoint:
        {
            GTPoint& newPt = trigger.trigger.touchPoint;
            if (isNewTouch(trigger))
            {
                // Serial.printf("x: %d, y: %d; last: %.3f; ", newPt.x, newPt.y, last);

                currentTrigger = trigger; // keep the trigger and value(s)
                result = State::next;

                if (buttonDoAction(clear, newPt, result)) // clear existing limits bar
                    clearBar(); // needs pushing now

                if (buttonDoAction(autocal, newPt, result))
                {
                    int gain = touchADCtask.expressionPedal.autoCalibrate(0.97f, 0.01f);
                    Serial.printf("Autocalibrate: gain=%d, value=%.3f\n", 
                            gain, touchADCtask.expressionPedal.getValue());
                    if (gain < 1)
                    {
                        gain = touchADCtask.expressionPedal.autoCalibrate(0.95f);
                        Serial.printf("Autocalibrate: gain=%d, value=%.3f\n", 
                                gain, touchADCtask.expressionPedal.getValue());
                    }
                    last = touchADCtask.expressionPedal.getValue();
                    clearBar();
                }

                if (buttonDoAction(set, newPt, result))
                {
                    touchADCtask.expressionPedal.setScale(min+0.003f, max-0.003f);
                    touchADCtask.saveSettings();
                }  
            }
            //interval = 0;
        } 
            break;

        //----------------------------------------------------------------------
        case Trigger::eTriggerType::nextPhase:
            switch (phase)
            {
                // at least one button has changed: poll until we've done them all
                case pollButtons:
                    if (set.draw(pSprite)) { result = State::push; break; }
                    if (clear.draw(pSprite)) { result = State::push; break; }
                    if (autocal.draw(pSprite)) { result = State::push; break; }
                    // none left - back to idle and fall through
                    phase = idle;                    
                default:
                    result = State::done;
                    break;

                case drawBar:
                {
                    float pedal = touchADCtask.expressionPedal.getValue();
                    result = drawBarTo(pedal);
                    last = pedal;
                    //Serial.printf("tune: %.3f\n", last);
                    phase = drawMin;                        
                }
                    break;                    

                case drawMin:
                    pSprite->setViewport(barX, barY+barH+5, textW, textH);
                    result = _setFloat(min, minText);
                    phase = drawMax;
                    break;
                                            
                case drawMax:
                    pSprite->setViewport(barX+barW-textW, barY+barH+5, textW, textH);
                    pSprite->setTextDatum(TR_DATUM);
                    result = _setFloat(max, maxText);
                    phase = drawCurrent;
                    break;
                                            
                case drawCurrent:
                    pSprite->setViewport(barX+(barW-textW)/2, barY+barH+5, textW, textH);
                    pSprite->setTextDatum(TC_DATUM);
                    result = _setFloat(last, curText);
                    phase = drawScaled;
                    break;

                case drawScaled:
                    pSprite->setViewport(barX+(barW-textW)/2, barY+barH+5*2 + textH, textW, textH);
                    pSprite->setTextDatum(TC_DATUM);
                    result = _setFloat(touchADCtask.expressionPedal.getResponsiveScaled(), scaledText);
                    phase = idle;
                    break;
            }
            break;
    }
    return (state = result); // save and return state
}

WHICHMEM
uint32_t MainExprTune::poll(void)
{
    const uint32_t updateEvery{50'000};
    uint32_t result = interval;
    if (intervalElapsed(updateEvery)) // every 50ms, unless busy
    {
        if (idle == phase)
        {
            phase = drawBar;
            state = State::next;
        }
    }
    return result;
}

//                                                
//    .d8888b   .d8888b .d88b.  88888b.   .d88b.  
//    88K      d88P"   d8P  Y8b 888 "88b d8P  Y8b 
//    "Y8888b. 888     88888888 888  888 88888888 
//         X88 Y88b.   Y8b.     888  888 Y8b.     
//     88888P'  "Y8888P "Y8888  888  888  "Y8888  
//                                                
//  

WHICHMEM
UIclass::State MainSceneLoad::begin(TFT_eSprite& sprite, colours_t c)
{
    State result = State::push;
    UIclass::begin(sprite, c); // do standard setup
    setColours<UIvGradButton>(sceneButtons, numScenes, c);
    
    // clear screen
    pSprite->fillScreen(colours.bg);

    // draw heading 
    drawHeader("Load scene");
    
    // preset text choices
    FontSetter::setFreeFont(*pSprite,&FreeSansBold9pt7b);
    pSprite->setTextColor(colours.fg, colours.bg, false); // no background fill
    pSprite->setTextDatum(TC_DATUM);

    // buttons
    colours_t bColours = c;
    bColours.fg = TFT_eSPI::alphaBlend(128, c.fg,TFT_WHITE);
    bColours.bg = TFT_eSPI::alphaBlend( 64, c.fg,TFT_BLACK);
    setButtonColours(bColours);

    for (int i=0;i<numScenes;i++)
    {
        snprintf(sceneNames[i],nameLength, "scene-%d", i);
        sceneButtons[i].label = sceneNames[i];
    }
    makeGrid(sceneButtons, numScenes, 2, barXspc, barYspc); // grid
    setFontAll(sceneButtons, numScenes, FontSetter::RADIO_LABEL);
    drawAll(pSprite, sceneButtons, numScenes);

    return (state = result); // save and return state
}

WHICHMEM
UIclass::State MainSceneLoad::update(Trigger trigger)
{
    State result = State::done;

    switch (trigger.type)
    {
        default: // we don't react to that trigger type
            result = reject(trigger);
            break;
        //----------------------------------------------------------------------
        case Trigger::eTriggerType::touchPoint:
        {
            GTPoint& newPt = trigger.trigger.touchPoint;
            if (isNewTouch(trigger))
            {
                currentTrigger = trigger; // keep the trigger and value(s)
                result = State::next;

                for (int i=0;i<numScenes;i++)
                {
                    if (sceneButtons[i].isIn(newPt)) // 
                    {
                        if (sceneButtons[i].isLifted())
                        {
                            char buf[30];
                            sprintf(buf,"s/%s.csv",sceneButtons[i].label);
Serial.printf("Load %s\n", buf);
                            superTask.loadSettings(buf);
                            result = State::push;
                        }
                        phase = pollButtons;
                    }
                }
            }
        }
        break;

        case Trigger::eTriggerType::nextPhase:
            switch (phase)
            {
                // at least one button has changed: poll until we've done them all
                case pollButtons:
                    for (int i=0;i<numScenes && result != State::push;i++)
                        if (sceneButtons[i].draw(pSprite)) 
                            result = State::push;
                    if (result == State::push)
                        break;
                    // none left - back to idle and fall through
                    phase = idle;                    
                default:
                    result = State::done;
                    break;
            }


    }

    return (state = result); // save and return state
}

//    888b     d888 8888888 8888888b. 8888888 
//    8888b   d8888   888   888  "Y88b  888   
//    88888b.d88888   888   888    888  888   
//    888Y88888P888   888   888    888  888   
//    888 Y888P 888   888   888    888  888   
//    888  Y8P  888   888   888    888  888   
//    888   "   888   888   888  .d88P  888   
//    888       888 8888888 8888888P" 8888888 
// 
WHICHMEM
UIclass::State MainMIDIsettings::begin(TFT_eSprite& sprite, colours_t c)
{
    State result = State::push;
    UIclass::begin(sprite, c); // do standard setup
    setColours<UIradioButton>(ctlTypeButtons, numCtlTypes, c);
    setColours<UIradioButton>(ctlSelectButtons, numCtlSrcs, c);
    selectStrip(uiShared.strip,uiShared.control); // initialises pControl
    if (nullptr != uiShared.text)
    {
        strcpy(pControl->name, uiShared.text);
        uiShared.text = nullptr;
        StripTask::getStripTask(uiShared.strip).settingsChanged();
    }
    
    // clear screen
    pSprite->fillScreen(colours.bg);

    // draw heading 
    drawHeader("MIDI settings");
    
    // buttons
    colours_t bColours = c;
    setButtonColours(bColours);
    setRimColour(TFT_DARKCYAN); // TODO: get this from somewhere (over the rainbow...)

    // MIDI control types: radio button set ---------------------------------
    makeGrid<UIradioButton>(ctlTypeButtons, numCtlTypes, 1, 0, ccYspc); // vertical
    setFontAll(ctlTypeButtons, numCtlTypes, FontSetter::RADIO_LABEL);
    drawAll(pSprite, ctlTypeButtons, numCtlTypes);

    // Strips: radio button set ---------------------------------
    // shuffle the scribble colours around to use as button colours
    for (int i=0;i<NUM_POTS;i++)
    {
        stripSelectButtons[i].colours.fg = stripSelectButtons[i].colours.bg;
        stripSelectButtons[i].colours.bg = colours.bg;
    }

    // can actually infer template type from first parameter:
    makeGrid(stripSelectButtons, NUM_POTS, NUM_POTS, stripXspc); // horizontal
    drawAll(pSprite, stripSelectButtons, NUM_POTS);

    // Strip control selection ---------------------------------
    drawAll(pSprite, ctlSelectButtons, numCtlSrcs);

    // Sliders
    {
        Textifier t{ccNumText, 10};
        setCCnumLabel(t);
        initSlider(ccNumSlider, t);
        drawCCnumSlider();
    }

    {
        Textifier t{channelNumText, 10};
        setChannelNumLabel(t);
        initSlider(channelNumSlider, t);
        drawChannelNumSlider();
    }

    return (state = result); // save and return state
}


WHICHMEM
UIclass::State MainMIDIsettings::update(Trigger trigger)
{
    State result = State::done;
    bool uiChanged{false};

    switch (trigger.type)
    {
        default: // we don't react to that trigger type
            result = reject(trigger);
            break;

        //----------------------------------------------------------------------
        case Trigger::eTriggerType::pButtonWithLED: // select strip based on key touch
        {
            currentTrigger = trigger; // keep the trigger and value(s)
            ButtonWithLED& touch = *trigger.trigger.pButtonWithLED;
            int strip = touch.index - BWL_KEYSW1_IDX;
            if (strip < 0 || strip >= NUM_POTS) // not a strip key?
            {
                result = reject(trigger);       // reject it then
                break;
            }

            int ctl = 2;
            if (TouchStatus::eStatus::DOUBLE == touch.getExtendedStatus()) // valid touch pointer
            {
// Serial.printf("Select strip %d\n", strip);
                selectStrip(strip, ctl); //ctlSelectButtons[0].getActive()); // point to controls we're editing            
                result = State::next;
                phase = pollStrips;
            }
        }
            break;

        //----------------------------------------------------------------------
        case Trigger::eTriggerType::pTouchStatus: // select strip based on control touch
        {
            currentTrigger = trigger; // keep the trigger and value(s)
            TouchStatus& touch = *trigger.trigger.pTouchStatus;

            int ctl = 0, strip = touchTask.whichTouch(touch);
            if (strip < 0) { strip = touchADCtask.whichTouch(touch); ctl++; }
            if (strip >= 0 && TouchStatus::eStatus::DOUBLE == touch.getExtendedStatus()) // valid touch pointer
            {
// Serial.printf("Select strip %d\n", strip);
                selectStrip(strip, ctl); //ctlSelectButtons[0].getActive()); // point to controls we're editing            
                result = State::next;
                phase = pollStrips;
            }
        }
            break;

        //----------------------------------------------------------------------
        case Trigger::eTriggerType::touchPoint:
        {
            GTPoint& newPt = trigger.trigger.touchPoint;
//            Serial.printf("Trigger (MIDIsettings): X=%u, Y=%u; reserved=%u\n", 
//                          newPt.x, newPt.y, newPt.reserved);

            if (isNewTouch(trigger))
            {
                currentTrigger = trigger; // keep the trigger and value(s)
                result = State::next;
                bool needsSmartKnob{false}, newSKvalue{false};
                bool isLifted{255 == newPt.reserved};

                // control type radio buttons: CC / bend / etc.
                if (UIradioButton::processTouch(ctlTypeButtons, numCtlTypes, newPt))
                {
                    MIDItask::setControlType(*pControl, (MIDIcontrolType) (ctlTypeButtons[0].getActive() + 1));
                    ccNumSlider.forceRedraw();
                    uiChanged = true;
                    result = State::next;
                    phase = pollCtls;
                }
                // strip select
                else if (UIradioButton::processTouch(stripSelectButtons, NUM_POTS, newPt))
                {
                    int strip = stripSelectButtons[0].getActive();
                    selectStrip(strip, ctlSelectButtons[0].getActive()); // point to controls we're editing
//Serial.printf("Strip %d; pot type is %d; active control is %d\n", 
//              strip, (int) pControl->controlType,
//              ctlTypeButtons[0].getActive()
//            );
                    result = State::next;
                    phase = pollStrips;
                }
                // control source radio buttons: pot / fader / button / pedal / X / Y / SmartKnob
                else if (UIradioButton::processTouch(ctlSelectButtons, numCtlSrcs, newPt))
                {
                    selectStrip(stripSelectButtons[0].getActive(), ctlSelectButtons[0].getActive());
                    result = State::next;
                    phase = pollStrips; // source can change strip selection (on/off)
                }
                // CC number, if relevant
                else if (ccNumSlider.isIn(newPt))
                {
                    if (ccNumSlider.setValue(newPt))
                    {
                        pControl->controlNum = ccNumSlider.getValue();
                        uiChanged = true;
                        newSKvalue = true;
                        result = State::next;
                        phase = drawingCCnumSlider;
                    }

                    // regardless of touch or lift...
                    needsSmartKnob = true;
                }
                // MIDI channel number
                else if (channelNumSlider.isIn(newPt))
                {
                    if (channelNumSlider.setValue(newPt))
                    {
                        pControl->channel = channelNumSlider.getValue()/5;
                        uiChanged = true;
                        result = State::next;
                        phase = drawingChannelNumSlider;
                    }
                }
                // hack for control name entry
                else if (isLifted && newPt.y < TITLE_HEIGHT)
                {
                    // header text
                    int sourceType = ctlSelectButtons[0].getActive();
                    Textifier t{superTask.headerText};
                    if (sourceType < 4) // it's a strip: prepend strip number
                        t.s("Strip ").u( stripSelectButtons[0].getActive() + 1).s(": ");
                    t.s(MIDIsourceNames[sourceType]).s(" name").toTarget();
// Serial.printf("%s at %08X\n", MIDIsourceNames[sourceType], MIDIsourceNames[sourceType]);

                    // initial value
                    strcpy(superTask.enteredText, pControl->name);
                    uiShared.text = superTask.enteredText;

                    superTask.flipper.pushUI(MAIN_UI_MainQwerty); // push to keyboard; will pop back with result
                }

                // in slider that needs to use SmartKnob for fine-tuning
                if (needsSmartKnob)
                {
                    if (!ownsSmartKnob)
                        setSmartKnobFine("CC fine", ccNumSlider.getValue());
                    else if (newSKvalue)                        
                        setSmartKnobValue(ccNumSlider.getValue());
                } 

                // no longer needs SmartKnob - release it
                if (ownsSmartKnob && !needsSmartKnob)
                    popSmartKnob();
            }
        }
            break;

        //----------------------------------------------------------------------
        case Trigger::eTriggerType::SKreport:
        {
            // for now we only have CC fine tuning as an option
            // figure out how to deal with other options later...
            if (ownsSmartKnob)
            {
                currentTrigger = trigger;
                SmartKnobReport& skReport = currentTrigger.trigger.SKreport;
                if (ccNumSlider.setValue(skReport.position))
                {
                    pControl->controlNum = ccNumSlider.getValue();
                    uiChanged = true;
                    result = State::next;
                    phase = drawingCCnumSlider;
                }
            }
        }
            break;


        //----------------------------------------------------------------------
        case Trigger::eTriggerType::nextPhase:
            switch (phase)
            {
                // at least one button has changed: poll until we've done them all
                case pollStrips:
                    result = UIradioButton::processDraw(pSprite, stripSelectButtons, NUM_POTS);
                    if (State::done == result)  // done strip# button changes...
                        phase = pollSelect;     // ...may also have control changes, if done by control touch
                    else                        
                        break;

                case pollSelect:
                    result = UIradioButton::processDraw(pSprite, ctlSelectButtons, numCtlSrcs);
                    if (State::done == result)  // done pot / fader / button / ... selection change...
                        phase = pollCtls;       // ...they may have resulted in control button changes
                    else                        
                        break;

                case pollCtls:
                    result = UIradioButton::processDraw(pSprite, ctlTypeButtons, numCtlTypes);
                    if (State::done == result)      // done control type button changes...
                        phase = drawingCCnumSlider;    // ...they may have resulted in control button changes
                    else
                        break;


                case drawingCCnumSlider:
                    result = drawCCnumSlider();
                    phase = drawingCCnumLabel;                        
                    break;

                case drawingCCnumLabel:
                    result = drawCCnumLabel();
                    phase = drawingChannelNumSlider;
                    break;


                case drawingChannelNumSlider:
                    result = drawChannelNumSlider();
                    phase = drawingChannelNumLabel;                        
                    break;

                case drawingChannelNumLabel:
                    result = drawChannelNumLabel();
                    phase = idle;
                    break;


                // nothing (more) to do
                default:
                    break;
            }

            if (State::done == result)
                phase = idle;

            break;
    }

    // if touch has changed something material, update the 
    // currently-selected strip's UI
    if (uiChanged)
    {
        int strip = stripSelectButtons[0].getActive();
        StripTask::getStripTask(strip).settingsChanged();
    }

    return (state = result); // save and return state
}

//==================================================================
//    Y88b   d88P Y88b   d88P                        888                    888 
//     Y88b d88P   Y88b d88P                         888                    888 
//      Y88o88P     Y88o88P                          888                    888 
//       Y888P       Y888P  .d8888b .d88b.  88888b.  888888 888d888 .d88b.  888 
//       d888b        888  d88P"   d88""88b 888 "88b 888    888P"  d88""88b 888 
//      d88888b       888  888     888  888 888  888 888    888    888  888 888 
//     d88P Y88b      888  Y88b.   Y88..88P 888  888 Y88b.  888    Y88..88P 888 
//    d88P   Y88b     888   "Y8888P "Y88P"  888  888  "Y888 888     "Y88P"  888 
// 
WHICHMEM
void MainXYcontrol::_unDrawCircle(GTPoint& pt)
{
    //pSprite->fillCircle(pt.x,pt.y,CIRCLE_RADIUS,TFT_NAVY);
    pSprite->setViewport(pt.x - CIRCLE_RADIUS-1, pt.y - CIRCLE_RADIUS-1,
                         CIRCLE_RADIUS*2+2, CIRCLE_RADIUS*2+2,false);
    pAnimationSprite->pushToSprite(pSprite,0,0);
    pSprite->resetViewport();
}


WHICHMEM
void MainXYcontrol::_drawCircle(GTPoint& pt)
{
    pSprite->fillCircle(pt.x,pt.y,CIRCLE_RADIUS,TFT_CYAN);
    pSprite->fillCircle(pt.x,pt.y,CIRCLE_RADIUS-3,TFT_NAVY);
}


WHICHMEM
UIclass::State MainXYcontrol::begin(TFT_eSprite& sprite, colours_t c)
{
    UIclass::begin(sprite, c);
    pAnimationSprite = &mainLCDtask.getAnimationSprite();
    pAnimationSprite->setTextPadding(0);

    // Create screen backbground
    //pSprite->fillScreen(TFT_NAVY);
    shadeXY(0,0,pSprite->width(),pSprite->height(), TFT_BLACK, TFT_GREEN, TFT_BLUE); // background

    // From example:
    // Two rotation pivot points must be set, one for the Sprite and one for the TFT
    // using setPivot(). These pivot points do not need to be within the visible screen
    // or Sprite boundary.

    // When the Sprite is rotated and pushed to the TFT with pushRotated(angle) it will be
    // drawn so that the two pivot points coincide. This makes rotation about a point on the
    // screen very simple. The rotation is clockwise with increasing angle. The angle is in
    // degrees, an angle of 0 means no Sprite rotation.
    pAnimationSprite->setPivot(0,0); // write to top left...
    pSprite->setPivot(0,pSprite->height()-1); // ...from bottom left
    pSprite->pushRotated(pAnimationSprite, 90); // rotated copy of sprite

    // Y-axis name, up left-hand side of display
    FontSetter::loadFont(*pAnimationSprite, FontSetter::TEXT_ENTRY);
    pAnimationSprite->setTextColor(colours.txt, colours.txt, false);
    pAnimationSprite->drawString(faderMonsterSettings.miscControls.touchY.name, 30,2); // add text
    const int ARROW_XOFF{5};
    int cx = pAnimationSprite->getCursorX() + ARROW_XOFF;
    _arrowH(pAnimationSprite, cx,11,210-cx,colours.txt);
    FontSetter::unloadFont(*pAnimationSprite);
    pAnimationSprite->pushRotated(pSprite,270); // put strip back, with text added

    // X-axis name, across bottom of display
    FontSetter::loadFont(*pSprite, FontSetter::TEXT_ENTRY);
    pSprite->setTextColor(colours.txt, colours.txt, false);
    pSprite->setTextDatum(BL_DATUM);
    pSprite->drawString(faderMonsterSettings.miscControls.touchX.name, 30,pSprite->height() - 2); // add text
    cx = pSprite->getCursorX() + ARROW_XOFF;
    arrowH(cx,240-15,290-cx,colours.txt);
    FontSetter::unloadFont(*pSprite);

    pSprite->pushToSprite(pAnimationSprite,0,0);    

    // Show initial touch position
    _drawCircle(uiShared.screenPoint);

    setSmartKnobBend(faderMonsterSettings.miscControls.smartknob.name);
    touchTask.sendMIDI(true);
    smartKnobTask.sendMIDI(true);

    return (state = UIclass::State::push);
}


WHICHMEM
UIclass::State MainXYcontrol::update(Trigger trigger)
{
    State result = State::done;

    switch (trigger.type)
    {
        default: result = reject(trigger); break;

        case Trigger::eTriggerType::nextPhase:
            switch (phase)
            {
                default: break;
                case unDrawCircle:
                    _drawCircle(uiShared.screenPoint);
                    phase = drawCircle;
                    result = State::push;
                    break;
            }
            break;


        case Trigger::eTriggerType::touchPoint:
        {
            GTPoint& rawPoint = trigger.trigger.touchPoint; 
            GTPoint  newPoint = rawPoint;
            // I can't accept scaled. We need raw data, I'm afraid...
            rawPoint = touchTask.getLastRawTouch();

            if (isNewTouch(trigger))
            {
                uiShared.rawPoint = rawPoint;

                _unDrawCircle(uiShared.screenPoint);
                _drawCircle(newPoint);
                phase = drawCircle;
                uiShared.screenPoint = newPoint;

                currentTrigger = trigger;
                // raw data has x running from bottom to top,
                // and y from left to right, range 0-959
// Serial.printf("x:%d y:%d\n", rawPoint.y, rawPoint.x); // X and Y are swapped!
            }
            result = State::push;
        }
            break;
    }

    return (state = result);
}