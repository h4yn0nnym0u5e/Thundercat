#if !defined(_UI_H_)
#define _UI_H_

#if 1

#include <TFT_eSPI.h>

#define MAX_TEXT_LEN 30
#define TFT_DARKERGREY 0x39E7
//==================================================================
//
//    888            d8b                                    
//    888            Y8P                                    
//    888                                                   
//    888888 888d888 888  .d88b.   .d88b.   .d88b.  888d888 
//    888    888P"   888 d88P"88b d88P"88b d8P  Y8b 888P"   
//    888    888     888 888  888 888  888 88888888 888     
//    Y88b.  888     888 Y88b 888 Y88b 888 Y8b.     888     
//     "Y888 888     888  "Y88888  "Y88888  "Y8888  888     
//                            888      888                  
//                       Y8b d88P Y8b d88P                  
//                        "Y88P"   "Y88P"                   
// 
// Define list of things that might 
// trigger a change to a display:
#define TRIGGER_LIST \
    TRIGGER_ITEM(int,             nextPhase) \
    TRIGGER_ITEM(float,           potValue) \
    TRIGGER_ITEM(float,           faderValue) \
    TRIGGER_ITEM(SmartKnobReport, SKreport) \
    TRIGGER_ITEM(GTPoint,         touchPoint) \
    TRIGGER_ITEM(TouchStatus*,    pTouchStatus) \
    TRIGGER_ITEM(ButtonWithLED*,  pButtonWithLED) \
    TRIGGER_ITEM(int,             settings)
    

union UpdateTrigger
{
#define TRIGGER_ITEM(typ,nam) typ nam;
    TRIGGER_LIST
#undef TRIGGER_ITEM    
};

struct Trigger
{
    enum class eTriggerType {
        notrigger,
#define TRIGGER_ITEM(typ,nam) nam,
    TRIGGER_LIST
#undef TRIGGER_ITEM    
    } type;
    UpdateTrigger trigger;
};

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
class UIsimpleFlipper
{
  protected:
    const int UI_COUNT;
    uint32_t timeLimit{0};
    elapsedMillis flipTimer;
    bool flipui{false};
    int& whichUI, targetUI;

  public:
    UIsimpleFlipper(int _uicount, int& _whichUI) : UI_COUNT{_uicount}, whichUI{_whichUI} {}
    virtual bool flipUI(bool force = false) { return flipui=true; }
    void flipTo(int ui = -1, bool force = false);
    bool getFlip(void) { return flipui; }
    int getWhich(void) { return whichUI; }
    int getTarget(void) { return flipui?targetUI:-1; }
    bool doFlip(void) 
    { 
        bool result = false;
        if (flipui && targetUI >= 0)
        {
            whichUI = targetUI; 
            targetUI = -1; 
            flipui = false; 
            result = true;
        }
        return result;
    }
    void setTimer(uint32_t t) { timeLimit = t; flipTimer = 0; }
    bool timerExpired(void) 
    { 
        bool result = flipTimer >= timeLimit; 
        if (result)
            timeLimit = 0;
        return result;
    }
};

struct UIflipStackEntry
{
    int uiNum;
};

class UIstackedFlipper : public UIsimpleFlipper
{
    UIflipStackEntry stack[MAIN_UI_STACK_SIZE];
    int UIstackIndex{0};
  public:
    UIstackedFlipper(int _uicount, int& _whichUI) : UIsimpleFlipper{_uicount, _whichUI} {}
    bool flipUI(bool force = false) { return (0 == UIstackIndex || force)?(flipui = true):false; }
    void pushUI(int ui);
    bool popUI(void);
    bool couldPop(void) { return UIstackIndex > 0;}
};

//==================================================================
//
//    888                                 
//    888                                 
//    888                                 
//    88888b.   8888b.  .d8888b   .d88b.  
//    888 "88b     "88b 88K      d8P  Y8b 
//    888  888 .d888888 "Y8888b. 88888888 
//    888 d88P 888  888      X88 Y8b.     
//    88888P"  "Y888888  88888P'  "Y8888  
//  
class UIclass
{
    friend class UIelement;
    friend class UIbutton;
    friend class UIgraphicButton;
    friend class UIscroller;

    static InterTaskRequest autoFail;

  public:
    //! possible UI drawing states
    enum class State {none, //!< no UI return value (yet)
                      reject, //!< UI doesn't use this trigger
                      done, //!< UI update from currentTrigger is complete
                      next, //!< no change to display, can do next step    
                      push, //!< sprite changed, can push to display
                      busy, //!< busy pushing to display
                      abandon, //!< abandon UI, return no result to caller
                      accept,  //!< accept UI result, return to caller
                     } state;
                     
  protected:
    TFT_eSprite* pSprite;
    colours_t    colours;
    int          which{0}; // strip number for scribble UIs, or 0 for main LCD
    int          phase{0};
    Trigger      currentTrigger{Trigger::eTriggerType::notrigger,0};
    elapsedMicros interval; // polling interval timer
    static constexpr const char* bks{""};
#define BKS (char*) bks    

    StripColours&  getStripColours(void)  { return faderMonsterSettings.stripsConfig.colours[which]; }
    StripControls& getStripControls(void) { return faderMonsterSettings.stripsConfig.controls[which]; }
    float toAngle(float pot) { return (pot + 1.0f) * (ea - sa) / 2.0f; }
    float toPotval(float angle) { return angle*2.0f/(ea-sa) - 1.0f; }

    // standard drawing methods
    void drawArc(float s, float e, uint16_t fg, uint16_t bg);
    void drawTouchEllipse(int thickness = -1);
    void drawTouch(TouchStatus::eStatus estatus);
    void setText(char* buf, bool setFont = true);

    // higher-level methods: can tell when item has changed
    bool setArc(float newPot, float& lastPot);
    bool setText(char* buf, char* lastString, size_t sizeofLastString, bool setFont = true);
    bool setFloat(float potPos, char* lastString, size_t sizeofLastString);
    bool setTouch(TouchStatus* pTouch, TouchStatus::eStatus& lastTouch);

    void drawButton(int x, int y,
                    const image_4bit_info& img, const uint16_t* cmap,
                    const char* txt, int xoff, int yoff);
    bool isNewTouch(Trigger trigger);
    void drawHeader(const char* txt, int r = -1);
    void drawHeaderText(const char* txt, int x = 2, int y = 2);
    void shadeArea(int x, int y, int w, int h, uint16_t colour, uint8_t start, uint8_t end, bool vertical = true);
    void shadeXY(int x, int y, int w, int h, uint16_t colour0, uint16_t colourX, uint16_t colourY);
    void arrowH(int xs, int ys, int w, uint16_t colour);

    // utilities
    /**
     * Checks timeout, and resets it if it has been exceeded
     * \return true if timeout parameter was exceeded
     */
    bool intervalElapsed(uint32_t usecs) //!< timeout in microseconds
    {
        bool result = interval >= usecs;
        if (result)
        {
            interval -= usecs;
            if (interval > usecs) interval = 0;
        }

        return result;
    }

    // display writing methods
    InterTaskRequest& writeToMainLCD(void);
    InterTaskRequest& writeToScribble(void);

    // general utilities
    virtual State reject(Trigger t) { currentTrigger = t; return State::reject; }

  public:
    virtual State begin(TFT_eSprite& sprite, colours_t c, int _which) 
        { 
            pSprite = &sprite; 
            colours = c;
            which   = _which;

            pSprite->unloadFont();
            pSprite->setTextDatum(TL_DATUM);
            pSprite->resetViewport();

            return (state = State::done); 
        }
    virtual State begin(TFT_eSprite& sprite, colours_t c) { return begin(sprite, c, 0); }

    virtual State update(Trigger trigger) { return (state = State::done); }
    virtual InterTaskRequest& writeToDisplay(void) { return autoFail; }
    virtual uint32_t poll(void) { uint32_t result = interval; interval = 0; return result; }
    Trigger getCurrentTrigger(void) { return currentTrigger; }

    bool writeFinished(void);
    bool isDirty(void) { return pSprite->isDirty(); }
    bool isPushResult(void) { return State::accept == state || State::abandon == state; }
    void debugPrint(void);
    static uint16_t* makeCmap(uint16_t* cmap, uint16_t fg, uint16_t bg);

    static constexpr float POT_NOT_SET{-999.0f};
    static constexpr float sa{2*18.0f}, ea{360.0f - 2*18.0f}; // TFT_eSPI has zero at 6 o'clock
    static constexpr int BUF_SIZE{MAX_TEXT_LEN};
    static constexpr int ARC_OFF{+22};
    static constexpr int TITLE_HEIGHT{30};
    struct UIshared
    {
        int whichUI;
        SmartKnobConfig currentSKconfig;

        // text entry (push / pop to Qwert UI)
        char* text;
        bool (*updateHeader)(const char* et, char* ht){nullptr};
        enum Reason {none, nope, 
                     ctlName, 
                     renameFile, saveFile, deleteFile,
                     powerOff} 
             reason {none};

        // colour picker
        float hueAngle{PI/2}, textLevel{0.66f}, bgLevel{0.66f};

        // XYcontrol
        GTPoint screenPoint, rawPoint;

        // MIDI settings
        int strip, control;

        // scene filer
        int scrollDemoPos{-1};

        void setup(Reason reason, char* txt = nullptr, bool (*upd)(const char*,char*) = nullptr)
        {
            uiShared.reason = reason;
            uiShared.text = txt;
            uiShared.updateHeader = upd;
        }
        void unset(void) { setup(none); }
    };
    static UIshared uiShared;        

    InterTaskRequest updateReq;
    bool ownsSmartKnob{false};
};

/**
 * Derived class that allows constrol of SmartKnob
 */
class UIclassMain : public UIclass
{
  protected:
    SmartKnobConfig skConfig{DEFAULT_SK_CONFIG};
    const int SK_AT_CONSTRUCTION{-999'999'999};
    int skLastPosition{SK_AT_CONSTRUCTION};

    // SmartKnob methods
    void setSmartKnob(SmartKnobConfig cfg, bool usePosition = true);
    void setDefaultSmartKnob(void);
    void setSmartKnobFine(const char* legend, int initValue);
    void setSmartKnobBend(const char* legend);
    void setSmartKnobValue(int value);

    InterTaskRequest skReq;

    virtual UIclass::State begin(TFT_eSprite& sprite, colours_t c)
    {
        UIclass::State result =  UIclass::begin(sprite, c);
        setDefaultSmartKnob();
        return result;
    }
};

//==================================================================
//                             888             
//                             888             
//                             888             
//    888d888 .d88b.   .d8888b 888888 .d8888b  
//    888P"  d8P  Y8b d88P"    888    88K      
//    888    88888888 888      888    "Y8888b. 
//    888    Y8b.     Y88b.    Y88b.       X88 
//    888     "Y8888   "Y8888P  "Y888  88888P' 
//
template <class UI_CLASS> 
class AnyTestRects : public UI_CLASS 
{
    enum {idle, nearly, drawingRect};

    void randomRect(void)
    {
        int x,y, w, h;
        w = random(140); h = random(80);
        uint16_t colour = random(65536);

        do
        {
            x = random(UI_CLASS::pSprite->width());
            y = random(UI_CLASS::pSprite->height());
        } while (x+w > UI_CLASS::pSprite->width() || y+h > UI_CLASS::pSprite->height() - 25);

        UI_CLASS::pSprite->setViewport(x,y,w,h);
        UI_CLASS::pSprite->fillScreen(colour);

        char buf[50];
        sprintf(buf,"%dx%d @ %d,%d", w,h,x,y);
        
        UI_CLASS::pSprite->setTextColor(~colour);
        UI_CLASS::pSprite->setTextWrap(true);
        UI_CLASS::pSprite->drawString(buf,1,1);
        UI_CLASS::pSprite->resetViewport();
    }

  public:
    virtual UIclass::State begin(TFT_eSprite& sprite, colours_t c)
    {
        UI_CLASS::begin(sprite, c);
        sprite.fillScreen(c.bg);
        sprite.setTextFont(1);

        return UIclass::State::push; // need to update display
    }

    virtual uint32_t poll(void)
    {
        uint32_t result = UI_CLASS::interval;
        if (UI_CLASS::intervalElapsed(100'000)) // every 100ms
        {
            UI_CLASS::state = UIclass::State::next; // do next (and only) step
            UI_CLASS::phase = drawingRect;
        }
        return result;
    }

    virtual UIclass::State update(Trigger trigger)
    {
        UIclass::State result = UIclass::State::push; 

        switch (trigger.type)
        {
            default: // we don't react to that trigger type
                // Serial.print("meh ");
                result = UI_CLASS::reject(trigger);
                break;

            //----------------------------------------------------------------------
            case Trigger::eTriggerType::nextPhase:
                switch (UI_CLASS::phase)
                {
                    case nearly:
                        UI_CLASS::phase = idle;
                    default:    // nothing pending
                        result = UIclass::State::done;
                        break;
                        break;
                    case drawingRect:
                        UI_CLASS::phase = nearly;
                        randomRect();
                        break;
                }
                break;
        }

        UI_CLASS::state = result; // hang on to result for later

        return result;
    }
};


class MainTestRects : public AnyTestRects<UIclassMain>  
{
  public:
    virtual InterTaskRequest& writeToDisplay(void) { return writeToMainLCD(); }
};

class ScribbleTestRects : public AnyTestRects<UIclass> 
{
  public:
    virtual InterTaskRequest& writeToDisplay(void) { return writeToScribble(); }
};


//==================================================================
//             888                                          888    
//             888                                          888    
//             888                                          888    
//     .d88b.  888  .d88b.  88888b.d88b.   .d88b.  88888b.  888888 
//    d8P  Y8b 888 d8P  Y8b 888 "888 "88b d8P  Y8b 888 "88b 888    
//    88888888 888 88888888 888  888  888 88888888 888  888 888    
//    Y8b.     888 Y8b.     888  888  888 Y8b.     888  888 Y88b.  
//     "Y8888  888  "Y8888  888  888  888  "Y8888  888  888  "Y888 
// 
class UIelement
{
  protected:
    enum elementState_e {notDrawn, 
          drawnNormal, drawnHit, drawnLatched, drawnBlank,
           setNormal,   setHit,   setLatched,   setBlank} 
            state {notDrawn};
    bool lifted{true};  //!< touch was lifted rather than being slid out
    enum {none, free, smooth} fontType;
    static constexpr float VALUE_NOT_SET{-999999.0f},
                           MIN_ARC_DRAW{0.5f};
  public:
    TFTcolours colours; // copied from reference at construction time
    int x,y,w,h;
    const GFXfont* font{nullptr};
    const uint8_t* smoothFont{nullptr};

    UIelement(TFTcolours& _c,
            int _x, int _y, int _w, int _h,
            const GFXfont* _f, const uint8_t* _s)
        : colours{_c},
          x{_x}, y{_y}, w{_w}, h{_h},
          font{_f}, smoothFont{_s}
        {}

    virtual void begin(UIclass& owner)
    {
        setColours(ownerColours(owner));
        setFont(FontSetter::RADIO_LABEL);
        draw(ownerSprite(owner));
    }

    TFTcolours& ownerColours(UIclass& owner) { return owner.colours; }
    TFT_eSprite* ownerSprite(UIclass& owner) { return owner.pSprite; }

    virtual bool draw(TFT_eSprite*) = 0;
    virtual void setColours(TFTcolours c) {colours = c;}
    virtual void setFont(const GFXfont* f) { font = f; }
    virtual void setFont(const uint8_t* f) { smoothFont = f; }
    virtual void setFont(TFT_eSprite* pSprite)
    {
        if (nullptr != smoothFont)
        {
            FontSetter::loadFont(*pSprite, smoothFont);
            fontType = smooth;
        }
        else
        {
            FontSetter::setFreeFont(*pSprite, font); // nullptr is safe
            fontType = (nullptr == font)?none:free;
        }
    }

    virtual bool isIn(GTPoint& pt);
    bool isLifted(void)  { return lifted; }
};


class UIbulgyTop : public UIelement
{
    int bulge;
  public:
    UIbulgyTop(TFTcolours& _c,
            int _x = 0, int _y = 0 , int _w = 240, int _h = 68,
            int _bulge = 12)
        : UIelement{_c,_x,_y,_w,_h,nullptr,nullptr},
          bulge{_bulge}
        {}
    bool draw(TFT_eSprite*);
    void begin2(UIclass& owner, TFTcolours& c)
    {
        setColours(c); // could interpolate colours here
        draw(ownerSprite(owner));
    }
};


class UIpieSlice : public UIelement
{
    float zeroPos;  //!< degrees clockwise from 6 o'clock (library zero); -ve starts from 12 o'clock
    float value,    //!< current value, ±1.0 
          lastValue{VALUE_NOT_SET};
    static constexpr float MIN_DRAW_CHANGE{0.00005f};
  public:
    UIpieSlice(TFTcolours& _c,
            int _x = 9, int _y = 9, 
            int _r = 40, // one pixel at circumference is ~1.5°
            float _zeroPos = 18.0f*2)
        : UIelement{_c,_x,_y,_r*2,_r*2,nullptr,nullptr},
          zeroPos{_zeroPos}, value{0.65f}
        {}
    bool draw(TFT_eSprite*);

    void begin2(UIclass& owner, TFTcolours& c)
    {
        lastValue = VALUE_NOT_SET;
        setColours(c); // could interpolate colours here
        draw(ownerSprite(owner));
    }

    bool setValue(float v) 
    {
        bool result = fabs(v - lastValue) >= MIN_DRAW_CHANGE;
        if (result) value = v; 
        return result;
    }
    float getValue(void) { return value; }
};


class UIvBar : public UIelement
{
    int barH{0}; // last bar height drawn
    float value, //!< current value, ±1.0 
          lastValue{VALUE_NOT_SET};
    static constexpr float MIN_DRAW_CHANGE{0.001f};
  public:
    UIvBar(TFTcolours& _c, 
            int _x = 13, int _y = 83 , int _w = 54, int _h = 104)
        : UIelement{_c,_x,_y,_w,_h,nullptr,nullptr},
          value{0.65f}
        {}
    bool draw(TFT_eSprite*);

    void begin2(UIclass& owner, TFTcolours& c)
    {
        lastValue = VALUE_NOT_SET;
        setColours(c); // could interpolate colours here
        draw(ownerSprite(owner));
    }

    bool setValue(float v) 
    {
        bool result = fabs(v - lastValue) >= MIN_DRAW_CHANGE;        
        if (result) value = v; 
        return result;
    }
    float getValue(void) { return value; }
};


class UIbutRect : public UIelement
{
    float value, //!< current value, ±1.0 
          lastValue{VALUE_NOT_SET};
    static constexpr float THRESHOLD{0.0f};
    static constexpr int border{2};
  public:
    UIbutRect(TFTcolours& _c,
            int _x = 5, int _y = 200 , int _w = 70, int _h = 35)
        : UIelement{_c,_x,_y,_w,_h,nullptr,nullptr},
          value{-1.0f}
        {}
    bool draw(TFT_eSprite*);

    void begin2(UIclass& owner, TFTcolours& c)
    {
        lastValue = VALUE_NOT_SET;
        setColours(c); // could interpolate colours here
        draw(ownerSprite(owner));
    }

    bool setValue(float v) 
    {
        bool result = fabs(v - lastValue) >= 0.001f
                   //&& fabs(value - v) >= 0.0001f
                   ;
        
        if (result) value = v; 
        
        return result;
    }
    float getValue(void) { return value; }
};


class UItext : public UIelement
{
    char text[MAX_TEXT_LEN]{0};
    uint8_t datum;
    int16_t currentWidth{0};
  public:
    UItext(TFTcolours& _c,
            int _x = 0, int _y = 0 , int _w = 240, int _h = 68,
            uint8_t _datum = TL_DATUM,
            const GFXfont* _frf = nullptr, 
            const uint8_t* _smf = nullptr)
        : UIelement{_c,_x,_y,_w,_h,_frf,_smf}
         ,datum{_datum}
        {}
    bool draw(TFT_eSprite*);

    void begin2(UIclass& owner, TFTcolours& c)
    {
        TFT_eSprite* pSprite = ownerSprite(owner);
        setColours(c); // could interpolate colours here
        draw(pSprite);
    }

    char* getPtext(void) { return &text[0]; }
};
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
class UIbutton : public UIelement
{
  public:
    char* label; 
    int labXoff, labYoff;
  protected: 
    bool drawLabel(TFT_eSprite* pSprite, int datum, int x, int y, uint16_t txt, int bg = -1)
    {
        bool result = false;

        if (nullptr != label)
        {
            setFont(pSprite);
            pSprite->setTextDatum(datum);
            if (bg < 0) 
                pSprite->setTextColor(txt);
            else                
                pSprite->setTextColor(txt, bg, true);

            // not sure that smooth fonts honour the datum properly    
            if (smooth == fontType && CC_DATUM == datum)
                y += pSprite->fontHeight() / 3;
            pSprite->drawString(label,x,y);

            result = true;
        }
        return result;
    }

    /**
     * Set lifted and state values depending on whether touch is inside button.
     * \result true if touch is in, OR if just exited and re-draw is needed
     */
    bool setLifted(bool in,     //!< touch is in button's active area
                   GTPoint& pt) //!< touch point - used to see if touch just ended
    {
        // work out if a re-draw is indicated
        if (in)
        {
            if (drawnHit != state && drawnLatched != state)
            {
                state = setHit;
            }
        }

        if (!in || lifted) // out, sideways or upwards!
        {
            if (drawnNormal != state    // isn't already drawn in "out" state...
             && drawnLatched != state)  // ...and isn't supposed to stay latched
            {
                state = setNormal;
                in = true; // say we're "in", as re-draw is needed
            }
        } 

        return in;
    }

  public:
    UIbutton(TFTcolours& _c,
             int _x = 0, int _y = 0, int _w = 4, int _h = 4,
             char* _label = (char*) "!", const GFXfont *_f = &FONT_BUTTON, 
             int _labXoff = 0, int _labYoff = -3)
      : UIelement(_c, _x, _y, _w, _h, _f, nullptr),
        label{_label}, 
        labXoff{_labXoff}, labYoff{_labYoff}
        { }
    virtual bool draw(TFT_eSprite* pSprite);
    virtual bool isIn(GTPoint&);
    virtual bool isLifted(void) { bool result = lifted; lifted = false; return result; }    
    
    virtual void setColours(TFTcolours c) {colours = c;}

    virtual bool needsDrawing(void) 
    { 
        return setNormal == state || setHit == state || setLatched == state || notDrawn == state; 
    }

    /**
     * Force current drawing state towards normal, if it isn't already
     */ 
    void forceNormal(void) { if (drawnNormal != state) state = setNormal; } 

    /**
     * Change button from normal to latched state.
     * Does nothing if the state is not (about to be) hit.
     * \return true if state was changed
     */
    bool latch(void) 
    { 
        bool result = false; 
        switch (state)
        {
            case setHit:
                state = setLatched;
                result = true;
                break;
                
            case drawnHit:
                state = drawnLatched;
                result = true;
                break;

            default:
                break;                                
        }
        return result;
    }
};

class UIgraphicButton : public UIbutton
{
  protected:
    const image_4bit_info* pGraphic; // pointer: might want to change it
  public:    
    UIgraphicButton(TFTcolours& c,
             int _x, int _y, 
             char* _label, const image_4bit_info& _graphic,
             const GFXfont *_f = &FONT_BUTTON, 
             int _labXoff = 0, int _labYoff = 0)
        : UIbutton{c,_x,_y, _graphic.width, _graphic.height, _label,_f,_labXoff,_labYoff},
          pGraphic{&_graphic}
        {}
    virtual bool draw(TFT_eSprite* pSprite);
    virtual bool isIn(GTPoint& p) { return UIbutton::isIn(p); }
    virtual bool isIn(GTPoint& p, int threshold);
};


class UIvGradButton : public UIbutton
{
  public:    
    UIvGradButton(TFTcolours& c,
             int _x = 0, int _y = 0, int _w = 4, int _h = 4,
             char* _label = (char*) "#",
             const GFXfont *_f = &FONT_BUTTON, 
             int _labXoff = 0, int _labYoff = 0)
        : UIbutton{c,_x,_y,_w,_h, _label,_f,_labXoff,_labYoff}
        {}
    virtual bool draw(TFT_eSprite* pSprite);
};

class UIradioButton : public UIgraphicButton
{
  public:    
    uint16_t& selectedColour;
    uint32_t& groupFlags;
    int buttonNum;
  public:
    UIradioButton(TFTcolours& c,
             uint16_t& _selectedColour,
             uint32_t& _groupFlags,
             int _buttonNum,
             int _x = 0, int _y = 0, int _w = 4, int _h = 4,
             char* _label = (char*) "#", 
             const image_4bit_info& _graphic = radio_button_20_info, 
             const GFXfont *_f = &FONT_BUTTON)
        : UIgraphicButton(c, _x,_y, _label, _graphic, _f, _graphic.width+3),
          selectedColour{_selectedColour}, groupFlags{_groupFlags}, buttonNum{_buttonNum}
        { 
            w = _w; h = _h; 
            if (0 == groupFlags) 
            { 
                groupFlags = 1<<buttonNum; 
                state = setLatched;
            }
        }
    virtual bool draw(TFT_eSprite* pSprite);
    bool isActive(void) { return 0 != (groupFlags & (1<<buttonNum));}
    void setActive(void) { state = setLatched; groupFlags = 1<<buttonNum; }
    void setInactive(void) { forceNormal(); groupFlags &= ~(1<<buttonNum); }
    static bool processTouch(UIradioButton* buttons, int count, GTPoint& touch);
    static UIclass::State processDraw(TFT_eSprite* pSprite, UIradioButton* buttons, int count);
    static bool setActive(UIradioButton* buttons, int count, int which);
    int getActive(void) 
    { 
        return 0 != groupFlags
                 ?(31 - __builtin_clz(groupFlags))
                 :-1; 
    }
};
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
class UIslider : public UIelement
{
  protected:
    bool vertical;
  public:
    int kw,kh,   // slider knob
        cwh, r;  // column width or height; radii
    char* label; 
    int labXoff, labYoff;
  protected: 
    bool drawLabel(TFT_eSprite* pSprite, int datum, int x, int y, uint16_t txt, int bg = -1)
    {
        bool result = false;

        if (nullptr != label)
        {
            setFont(pSprite);
            pSprite->setTextDatum(datum);
            if (bg < 0) 
                pSprite->setTextColor(txt);
            else                
                pSprite->setTextColor(txt, bg);
            pSprite->drawString(label,x,y);

            result = true;
        }
        return result;
    }

    int value, oldValue;
  public:
    UIslider(TFTcolours& _c,
             char* _label = (char*) "!",
             // indicator bar dimensions
             int _x = 5, int _y = 3, int _w = 10, int _h = 127,
             // knob width and height; corner radii
             int _kw = 16, int _kh = 10, int _r = 4,
             const GFXfont *_f = &FONT_BUTTON, 
             int _labXoff = 0, int _labYoff = -3)
      : UIelement(_c, 
                 // adjust to make isIn() work
                  _x - ((_h > _w)?((_kw-_w)/2):(_kw/2)), 
                  _y - ((_h > _w)?(_kh/2):((_kh-_h)/2)), 
                  (_h > _w)?_kw:(_w + _kw), 
                  (_h > _w)?(_h + _kh):_kh, 
                  _f, nullptr),
        vertical{_h > _w},
        // knob and corners as provided
        kw{_kw}, kh{_kh}, r{_r}, 
        label{_label}, 
        labXoff{_labXoff}, labYoff{_labYoff}
        { 
            cwh = vertical?_w:_h; 
        }
    virtual bool draw(TFT_eSprite* pSprite);
    virtual bool isIn(GTPoint&);
    
    virtual bool needsDrawing(void) 
    { 
        return setNormal == state  || setHit == state || setLatched == state 
               || setBlank == state || notDrawn == state; 
    }

    void setViewport(TFT_eSprite* pSprite, int x, int y, int w, int h)
    {
        pSprite->setViewport(x,y,w,h, false);
    }

    void drawKnob(TFT_eSprite* pSprite, int pos, uint16_t colour)
    {
        if (vertical)
            pSprite->fillRoundRect(x, y+h-pos-kh ,kw,kh,r,colour);
        else
            pSprite->fillRoundRect(x+pos-kw, y,   kw,kh,r,colour);
    }

    void drawLevel(TFT_eSprite* pSprite, int pos, uint16_t colour)
    {
        if (vertical)
            pSprite->fillRoundRect(x+(kw-cwh)/2,y+h-kh/2-pos, cwh,pos, r,colour);
        else
            pSprite->fillRoundRect(x+kw/2,y+(kh-cwh)/2,       pos,cwh, r,colour);
    }

    void drawOutline(TFT_eSprite* pSprite, uint16_t colour)
    {
        if (vertical)
            pSprite->drawRoundRect(x+(kw-cwh)/2,y+kh/2, cwh,h-kh, r,colour);
        else
            pSprite->drawRoundRect(x+kw/2,y+(kh-cwh)/2, w-kw,cwh, r,colour);
    }

    void setPadding(TFT_eSprite* pSprite, char* oldText, char* newText)
    {
        int16_t oldWidth = pSprite->textWidth(oldText);
        int16_t newWidth = pSprite->textWidth(newText);
        if (newWidth < oldWidth)
        {
            pSprite->setTextPadding(oldWidth+2); // occasional dropped pixels - hack!
        }
    }

    /**
     * Draw the label.
     * Text should already have been created in the Textifier
     */
    bool drawValue(TFT_eSprite* pSprite, Textifier& t)
    {
        bool result = false;
        //char buf[20];
        //sprintf(buf, label, value);

        //if (0 != strcmp(buf, oldText))

        setFont(pSprite);
        pSprite->setTextDatum(vertical?BC_DATUM:CR_DATUM);

        // Now we know the font and datum, we can set the padding
        // and copy the new value to the label buffer
        result = t.setPadding(pSprite).toTarget();
        //setPadding(pSprite, oldText, buf);
        if (result) // only draw if text has changed
        {
            const int offset = 2; // default offset of text from slider graphic
            // position top centre or centre left, offset by a few  pixels (default 2)
            int px = vertical?(x+kw/2):x-offset,
                py = vertical?y-offset:(y+kh/2);
            pSprite->setTextColor(colours.txt, colours.bg, true);
            pSprite->drawString(t.get(),px + labXoff, py + labYoff);
        }
        pSprite->setTextPadding(0);

        //strcpy(oldText, buf);

        return result;
    }

    /**
     * Set a new slider value based on the touched point.
     * \return true if slider value has changed (state is also changed)
     */
    bool setValue(GTPoint& pt)
    {
        int newValue;
        if (vertical)
        {
            newValue = y+h-kh/2-pt.y;
            if (newValue < 0 || newValue > (h-kh))
                newValue = value;
        }
        else
        {
            newValue = pt.x-x-kw/2;
            if (newValue < 0 || newValue > (w-kw))
                newValue = value;
        }

        bool result = setValue(newValue);
        return result;
    }

    /**
     * Set a new slider value directly.
     * \return true if value was changed or redraw was forced
     */
    bool setValue(int newValue, bool redraw = false)
    {
        bool result = false;
        if (redraw || newValue != value || needsDrawing())
        {         
            if (!needsDrawing())    // if it's been drawn...
                oldValue = value;   // ...store old value for setting viewport
            value = newValue;
            state = redraw?notDrawn:setNormal;
            result = true;
        }
        return result;
    }

    /**
     * Set slider area to blank
     * \return true if it was changed
     */
    bool makeBlank(void)
    {
        bool result = false;

        if (drawnBlank != state)
        {
            state = setBlank;
            result = true;
        }
        return result;
    }

    /**
     * Force a complete re-draw of the slider.
     */
    void forceRedraw(void)
    {
        state = notDrawn;
    }

    /**
     * Get the current slider value
     */
    int getValue(void) { return value; }
};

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
class UIscroller : public UIelement
{
  private:
    TFT_eSprite* anSpr{nullptr};
    const int lc, lh, // line count and height
              ah{(lc+2)*lh}, // height of animation sprite used area
              maxLen; // maximum length of a text element
    char* pElements;  // array holding current text elements: must be (lc+2)*(maxLen+1) long

    int toRow(int e) { int r = (e+lc/2) % (lc+2); r += r<0?(lc+2):0; return r; }
    char* getPelement(int e) { return pElements + toRow(e)*(maxLen+1); }
    ScrollerResult (*rawGetElement)(int e, char* buffer, int maxl);

    /**
     * Fill in the text for a given element.
     */
    ScrollerResult getElement(int e)
    {
        ScrollerResult res = ScrollerResult::ok;
        char* buffer = getPelement(e); // toRow(n));
        bool wasBlank = 0 == *buffer;

        if (e >= 0) 
            res = (*rawGetElement)(e, buffer, maxLen);
        else
        {
            *buffer = 0;
            if (wasBlank)
                res = same;
        }

        if (ScrollerResult::fail == res)
        {
            *buffer = 0;
            if (wasBlank)
                res = sameFail;
        }

/*
if (ScrollerResult::ok == res || ScrollerResult::last == res || ScrollerResult::fail == res) 
    Serial.printf("Got element %d to %08X\n", n, (uint32_t) buffer);
*/

        return res;
    }

    int scrollPos{0}; // scroll position in pixels
    int lastItem{-1};
  public:
    UIscroller( TFTcolours& _c,
                int _x, int _y, int _w, int _lh, int _lc,
                char* _pElements, int _maxLen, 
                ScrollerResult _get(int, char*, int),
                const GFXfont* _f = nullptr, const uint8_t* _s = nullptr
              )
            : UIelement(_c, _x, _y, _w, _lh*_lc, _f, nullptr),
            lc{_lc}, lh{_lh}, ah{(lc+2)*lh}, maxLen{_maxLen},
            pElements{_pElements}, rawGetElement{_get}
            {}
    void begin(UIclass& owner) { Serial.println("wrong UIscroller begin()!"); } // never called but must be implemented
    void begin(TFT_eSprite& _anSpr, int& initPos);
    int  getScrollpos(void) { return scrollPos; }
    //int  getScrollError(void) { return scrollPos - (scrollPos/lh)*lh; }
    int  getScrollError(void) 
    { 
        int error = scrollPos - (scrollPos/lh)*lh; 
        if (error != 0) // amount and direction to correct to nearest
            error = (error < lh/2 ? 0 : lh) - error;
//if (error) Serial.printf("pos: %d; error: %d\n", scrollPos, error);

        return error;
    }
    ScrollerResult setScrollpos(int px, bool force = false); // update text and animation sprite
    bool drawElement(int e);         // draw the text for an element into the animation sprite
    char* getCurrentElement(void) { return getPelement(getCurrentElementNumber()); }
    int getCurrentElementNumber(void) { return (scrollPos+lh/2)/lh; }
    int getLastElementNumber(void) { return lastItem; }
    static ScrollerResult fixResult(ScrollerResult result, bool isLast)
    {
        if (isLast)
        {
            if (ScrollerResult::same == result)
                result = ScrollerResult::sameLast;
            else
            {
                result = ScrollerResult::last;
// Serial.println("Last line");
            }
        }
        return result;
    }
    bool isDifferent(ScrollerResult res) 
    { 
        return !(
               res == ScrollerResult::same
            || res == ScrollerResult::sameFail
            || res == ScrollerResult::sameLast
        );
    }

    // methods that need a screen sprite or UIclass
    bool draw(TFT_eSprite* pSprite); // draw animation sprite into screen sprite
    void shadeEnds(UIclass& uiClass, uint16_t colour, uint8_t start, uint8_t end, int eh = -1);
};

//==================================================================
/**
 * Set the colours for an array of buttons.
 * Has to be a template, since the various derived classes are different sizes.
 */
template<class B>
void setColours(B* buttons, int count, TFTcolours c)
{
    for (int i=0;i<count;i++) buttons[i].setColours(c);
}

/**
 * Make a button array into a grid or horizontal / vertical line.
 * The first button has the correct size and top left position,
 * subsequent buttons have the same size and fill top to bottom,
 * left to right.
 */
template<class B>
void makeGrid(B* buttons, int count, int columns, int spcX, int spcY = 0)
{
    int x = buttons[0].x, y = buttons[0].y,
        w = buttons[0].w, h = buttons[0].h;
    int rows = count / columns;
    int n = 0; // copies first button's size and position to itself, but easier!

    while (count > 0)
    {
        int yy = y;
        for (int i=0;i<rows && count > 0;i++)
        {
            buttons[n].x = x;
            buttons[n].y = yy;
            buttons[n].w = w;
            buttons[n].h = h;

            yy += spcY;
            n++;
            count--;
        }
        x += spcX;
    }
}


/**
 * Draw an array of buttons
 */
template<class B>
void drawAll(TFT_eSprite* pSprite, B* buttons, int count)
{
    for (int i=0;i<count;i++) buttons[i].draw(pSprite);
}

/**
 * Set font for array of buttons
 */
template<class B, class F>
void setFontAll(B* buttons, int count, F font)
{
    for (int i=0;i<count;i++) buttons[i].setFont(font);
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
class ScribblePotArc : public UIclass 
{
    enum {idle, drawingTitle, drawingArc, drawingNumber, drawingTouch, drawingBackground};
    char  lastText[MAX_TEXT_LEN]{0};
    float lastPot{POT_NOT_SET};
    char  scribbleText[MAX_TEXT_LEN]{0};
    TouchStatus::eStatus lastTouch{TouchStatus::eStatus::OFF};

    bool setArc(float newValue)
        { return UIclass::setArc(newValue, lastPot); }
        
    bool setArcLabel(void)
        {
            bool retVal{false};
            StripControls& ctls = getStripControls();
            Textifier t{lastText, MAX_TEXT_LEN};
            int ccValue = (lastPot + 1.0f)/2.0f
                        *(ctls.pot.maxVal - ctls.pot.minVal+0.99f) 
                        + ctls.pot.minVal;

            switch (ctls.pot.controlType)
            {
                default:
                    // here is where we choose the position:
                    pSprite->setViewport(55+10*(SCRIBBLE_DP - 3),  100+ARC_OFF, 
                                            140-15*(SCRIBBLE_DP - 3), 45);
                    retVal = UIclass::setFloat(currentTrigger.trigger.potValue, lastText, sizeof lastText);
                    break;

                case MIDIcontrolType::PC:
                    ccValue++; // program numbers are shown as 1 - 128
                case MIDIcontrolType::CC:
                case MIDIcontrolType::AT:
                case MIDIcontrolType::NOTE:
                {
                    retVal = t.i(ccValue).setPadding(pSprite).toTarget();
                    if (retVal)
                    {
                        pSprite->setViewport(50,  100+ARC_OFF, 
                                             pSprite->width() - 100, 45);
                        pSprite->setTextDatum(TC_DATUM);
                        setText(t.get());
                    }
                }
                    break;
            }                    
            pSprite->resetViewport();                        
            return retVal;
        }
    bool setTouch(void)
        { return UIclass::setTouch(currentTrigger.trigger.pTouchStatus, lastTouch); }

    bool setScribbleText(bool force = false);

  public:
    virtual State begin(TFT_eSprite& sprite, colours_t c, int _which);
    virtual State update(Trigger trigger);
    virtual InterTaskRequest& writeToDisplay(void) { return writeToScribble(); }
};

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
class ScribblePotPie : public UIclass 
{
    UIbulgyTop top{colours};
    UIpieSlice pie{colours};
    UItext label{colours,  100,  0,140, 80, ML_DATUM, nullptr, FontSetter::BIG_LABEL};
    UItext cc{colours,       0, 90,240, 50, MC_DATUM, nullptr, FontSetter::BIG_CC};
    UItext valText{colours,  0,140,240,100, MC_DATUM, nullptr, FontSetter::HUGE_VALUE};
    MIDIcontrolSetting* pCtl;
public:
    virtual State begin(TFT_eSprite& sprite, colours_t c, int _which);
    virtual State update(Trigger trigger);
    virtual InterTaskRequest& writeToDisplay(void) { return writeToScribble(); }
};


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
class ScribbleFaderBar : public UIclass 
{
    UIbulgyTop top{colours};
    UIvBar vbar{colours,5,5,54,234};
    UItext label{colours,   75,  0,165, 80, ML_DATUM, nullptr, FontSetter::BIG_LABEL};
    UItext cc{colours,      50, 90,190, 50, MC_DATUM, nullptr, FontSetter::BIG_CC};
    UItext valText{colours, 50,140,190,100, MC_DATUM, nullptr, FontSetter::HUGE_VALUE};
    MIDIcontrolSetting* pCtl;
public:
    virtual State begin(TFT_eSprite& sprite, colours_t c, int _which);
    virtual State update(Trigger trigger);
    virtual InterTaskRequest& writeToDisplay(void) { return writeToScribble(); }
};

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
class ScribbleTwoPart : public UIclass 
{
    UIpieSlice pie{colours};
    UIvBar     vBar{colours,20,95,54,142};

    UItext potLabel{colours, 100,  0,140, 60, ML_DATUM, nullptr, FontSetter::BIG_LABEL};
    UItext potText{colours,  100, 60,140, 60, MC_DATUM, nullptr, FontSetter::BIG_VALUE};
    UItext fadLabel{colours, 100,120,140, 60, ML_DATUM, nullptr, FontSetter::BIG_LABEL};
    UItext fadText{colours,  100,180,140, 60, MC_DATUM, nullptr, FontSetter::BIG_VALUE};
    StripControls* pCtls;
public:
    virtual State begin(TFT_eSprite& sprite, colours_t c, int _which);
    virtual State update(Trigger trigger);
    virtual InterTaskRequest& writeToDisplay(void) { return writeToScribble(); }
};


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
class ScribbleThreePart : public UIclass 
{
    UIpieSlice pie{colours,5,5,35};
    UIvBar     vBar{colours};
    UIbutRect  butRect{colours}; 

    UItext potLabel{colours, 100,  0,140, 80, ML_DATUM, nullptr, FontSetter::BIG_LABEL};
    UItext fadLabel{colours, 100, 85,140,100, ML_DATUM, nullptr, FontSetter::BIG_LABEL};
    UItext butLabel{colours, 100,190,140, 50, ML_DATUM, nullptr, FontSetter::BIG_LABEL};
    StripControls* pCtls;
public:
    virtual State begin(TFT_eSprite& sprite, colours_t c, int _which);
    virtual State update(Trigger trigger);
    virtual InterTaskRequest& writeToDisplay(void) { return writeToScribble(); }
};

//==================================================================
//==================================================================
class ScribbleDummy : public UIclass {};

#define SCRIBBLE_UI_LIST \
    SCRIBBLE_UI_ENTRY(ScribbleThreePart, threePart, 0) \
    SCRIBBLE_UI_ENTRY(ScribblePotPie,    potPie,    1) \
    SCRIBBLE_UI_ENTRY(ScribbleFaderBar,  faderBar,  2) \
    SCRIBBLE_UI_ENTRY(ScribbleTwoPart,   twoPart,   3) \
    SCRIBBLE_UI_ENTRY(ScribblePotArc,    potArc,    4) \
    SCRIBBLE_UI_ENTRY(ScribbleTestRects, testRects, 5) 

union ScribbleUI
{
    ScribbleDummy  dummy;
#define SCRIBBLE_UI_ENTRY(typ, nam, flg) typ nam;
    SCRIBBLE_UI_LIST
#undef SCRIBBLE_UI_ENTRY
};

enum {
#define SCRIBBLE_UI_ENTRY(typ, nam, flg) SCRIBBLE_UI_##typ = flg,
    SCRIBBLE_UI_LIST
#undef SCRIBBLE_UI_ENTRY
    SCRIBBLE_UI_COUNT
};

union ScribbleUIholder
{
    long long aligner;
    uint8_t space[sizeof(ScribbleUI)];
};

//==================================================================
//==================================================================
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


//                               .d888 d8b                       
//                              d88P"  Y8P                       
//                              888                              
//     .d8888b .d88b.  88888b.  888888 888 888d888 88888b.d88b.  
//    d88P"   d88""88b 888 "88b 888    888 888P"   888 "888 "88b 
//    888     888  888 888  888 888    888 888     888  888  888 
//    Y88b.   Y88..88P 888  888 888    888 888     888  888  888 
//     "Y8888P "Y88P"  888  888 888    888 888     888  888  888 
// 
class MainConfirm : public UIclassMain 
{
    enum {idle,
          pollButtons} phase{idle};
    static constexpr int boxX{50}, boxY{50}, boxR{8},
                         boxW{320-boxX*2}, boxH{240-boxY*2},
                         bw{80}; 
    
    // button positions are box-relative
    UIbutton yes {colours,      20,    50, bw,40, (char*) "Yes"};
    UIbutton no  {colours, boxW-20-bw, 50, bw,40, (char*) "No"};

    State returnState{UIclass::State::none}; // return value when user makes a choice

  public:
    virtual State begin(TFT_eSprite& sprite, colours_t c);
    virtual State update(Trigger trigger);
    virtual InterTaskRequest& writeToDisplay(void) { return writeToMainLCD(); }
    bool buttonDoAction(UIbutton&, GTPoint&, State&);
    void bodgeButton(UIbutton& but)
    {
        but.x += boxX; but.y += boxY;
    }
};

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
class MainSceneFiler : public UIclassMain 
{
    enum {idle, drawingScroll, drawingTouch, drawingHeader,
          pollButtons};
    void scrollUp(void);
    void drawHeaderText(void);
    
    static constexpr int lc{7}, lh{26}, theStep{2};

    int incr{0};
    bool incrementing{false};
    int limit{-1};
    int lastElementNum{-1};
    int lastHeaderWidth{0};
    int headerX, headerY; // set in begin()
    int touchStart{-1}; // starting Y for touch: -1 if not started
    char buffer[(MAX_NAME_LENGTH+1)*(lc+2)];

    UIscroller scroller{ColoursRGB, 
                        15,35+(240-lh*lc-35)/2,130, lh,lc,
                        buffer, MAX_NAME_LENGTH, fileSysTextGen};

    static constexpr int bx{160}, by{50}, bw{70}, bh{70}, bg{5};
    UIbutton load   {colours, bx,       by,       bw,bh, (char*) "Load"};
    UIbutton save   {colours, bx+bw+bg, by,       bw,bh, (char*) "Save"};
    UIbutton rename {colours, bx,       by+bh+bg, bw,bh, (char*) "Rename"};
    UIbutton delFile{colours, bx+bw+bg, by+bh+bg, bw,bh, (char*) "Delete"};

    bool buttonDoAction(UIbutton&, GTPoint&, char*, State&);

  public:
    virtual State begin(TFT_eSprite& sprite, colours_t c);
    virtual State update(Trigger trigger);
    virtual InterTaskRequest& writeToDisplay(void) { return writeToMainLCD(); }
    virtual uint32_t poll(void);

    void setScrollpos(int newPos);
};

//------------------------------------------------------------------
//                     888                           8888888b.  d8b          888                       
//                     888                           888   Y88b Y8P          888                       
//                     888                           888    888              888                       
//     .d8888b .d88b.  888  .d88b.  888  888 888d888 888   d88P 888  .d8888b 888  888  .d88b.  888d888 
//    d88P"   d88""88b 888 d88""88b 888  888 888P"   8888888P"  888 d88P"    888 .88P d8P  Y8b 888P"   
//    888     888  888 888 888  888 888  888 888     888        888 888      888888K  88888888 888     
//    Y88b.   Y88..88P 888 Y88..88P Y88b 888 888     888        888 Y88b.    888 "88b Y8b.     888     
//     "Y8888P "Y88P"  888  "Y88P"   "Y88888 888     888        888  "Y8888P 888  888  "Y8888  888     
// 
class MainColourPicker : public UIclassMain 
{
    enum {idle, doUnMarkHue, doMarkHue,  
                doGradients,
                doUnMarkText, doMarkText,
                doUnMarkBg, doMarkBg,  doDrawColours, doDrawExample,
                pollButtons,
                doDrawPoint};
    //GTPoint lastTouch;

    // working variables
    const int mr{13}; // hue marker radius
    const int hueX{120}, hueY{120}; // centre of hue circle
    float& textLevel{uiShared.textLevel}, &bgLevel{uiShared.bgLevel};
    int dx, dy, mx, my;
    float touchRadius, touchAngle, &oldAngle{uiShared.hueAngle}, newLevel;
    bool gradientOnly; // no hue change, just draw a gradient and example

    // the actual result!
    uint16_t hue, textColour, bgColour;
    TFTcolours colours; // for export

    static uint16_t angleToHue(int a);
    void hueCircle(int x, int y, int r, int ir, uint16_t bgcolour);
    void gradients(int x, int x2, int y, int w, int h, uint16_t c);
    int rad2TFT(float rad);
    void unMarkHue(
             int cx, int cy,  // selection ring centre...
             int cr,          // ...and radius:outer...
             int cri,         // ...and inner
             int mr,          // marker radius
             float a,         // conventional angle, ±pi
             int& mx,   // return screen position of marker
             int& my);

    uint16_t markHue(
             int cx, int cy,  // selection ring centre...
             int cr,          // ...and radius:outer...
             int cri,         // ...and inner
             int mr,          // marker radius
             float a,         // conventional angle, ±pi
             int& mx,   // return screen position of marker
             int& my);
    bool isOldAngle(float a); 
    void drawFatRect(int x, int y, int w, int h, int t, int colour);
    uint16_t getBlend(float l, uint16_t top, uint16_t hue);
    uint16_t markGradient(
                      int x, int y, int w, int h, // gradient rectangle
                      uint16_t hue, uint16_t top, // colours
                      int d,                 // depth of marker
                      float l, float& oldL); 
    bool isSameLevel(float level, float oldLevel, uint16_t hue, uint16_t top);                      
    void drawSettingsExample(void);
    void showColours(void);
    bool buttonDoAction(UIgraphicButton&, GTPoint& newPt, State&);

    TFTcolours coloursButtons{TFT_DARKERGREY, TFT_BLACK, TFT_LIGHTGREY};
    UIgraphicButton buttonRing{coloursButtons, 0,0, (char*) "Ring", tl_button_info, &FreeSans9pt7b, -15,-25};
    UIgraphicButton buttonTFT{coloursButtons, 0,239-bl_button_info.height, (char*)"TFT", bl_button_info, &FreeSans9pt7b, -15,20};
    UIgraphicButton buttonKey{coloursButtons, 239-br_button_info.width,239-br_button_info.height, (char*)"Key", br_button_info, &FreeSans9pt7b, +15,20};

  public:
    virtual State begin(TFT_eSprite& sprite, colours_t c);
    virtual State update(Trigger trigger);
    virtual InterTaskRequest& writeToDisplay(void) { return writeToMainLCD(); }
};

//------------------------------------------------------------------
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
class MainQwerty : public UIclassMain 
{
    enum {idle, drawingKeyboard, drawingBlank, drawingKey, 
          drawingBuffer, drawingHeader};
    int kbd{0}, kbdTop;
    char currentKey{0};    //!< last key pressed
    bool keyIsActioned{true}; //!< key has been actioned
    char entryBuffer[MAX_TEXT_LEN]{0};
    uint16_t* tempCmap{nullptr};
    static constexpr int kWidth{28}, kHeight{28}, kPadding{1},
                         kXoff{3}, 
                         xo{5}, yo{30}, xh{32}, yh{36};

    void drawRow(const char* keys, int row, int off);
    void drawKeyboard(int& n);
    bool drawEntry(char* s);
    char whichKey(int x, int y);
    const image_4bit_info* getKeyCap(char c);
    void blankTheChar(void) { pSprite->fillRect(xo,yo,xh,yh, colours.bg); }
    void actionKey(char theKey) { currentKey = theKey; keyIsActioned = false;}

  public:
    virtual State begin(TFT_eSprite& sprite, colours_t c);
    virtual State update(Trigger trigger);
    virtual InterTaskRequest& writeToDisplay(void) { return writeToMainLCD(); }
};

//------------------------------------------------------------------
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
class MainExprTune : public UIclassMain 
{
    enum {idle,
          drawCurrent, drawScaled, 
          drawMin, drawMax, 
          drawBar, drawGain,
          pollButtons} phase{idle};
    static constexpr int barX{10}, barY{50}, barW{300}, barH{20}, 
                     textW{60}, textH{25}, textLen{10};
    UIclass::State drawBarTo(float pos);
    UIclass::State _setFloat(float f, char* stash);
    void clearBar(void)
    {
        pSprite->fillRect(barX, barY, barW, barH, colours.bg);
        max = min = last;
    }
    bool buttonDoAction(UIbutton&, GTPoint&, State&);

    UIbutton set    {colours,   20,    180, 80,40, (char*) "Set"};
    UIbutton clear  {colours, 160- 40, 180, 80,40, (char*) "Clear"};
    UIbutton autocal{colours, 320-100, 180, 80,40, (char*) "Cal"};

    float min{0.0f}, max{0.0f}, last{0.0f};
    char minText[textLen]{0}, maxText[textLen]{0}, 
         curText[textLen]{0}, scaledText[textLen]{0};

  public:
    virtual State begin(TFT_eSprite& sprite, colours_t c);
    virtual State update(Trigger trigger);
    virtual InterTaskRequest& writeToDisplay(void) { return writeToMainLCD(); }
    virtual uint32_t poll(void);
};

//------------------------------------------------------------------
//                                                
//    .d8888b   .d8888b .d88b.  88888b.   .d88b.  
//    88K      d88P"   d8P  Y8b 888 "88b d8P  Y8b 
//    "Y8888b. 888     88888888 888  888 88888888 
//         X88 Y88b.   Y8b.     888  888 Y8b.     
//     88888P'  "Y8888P "Y8888  888  888  "Y8888  
//
class MainSceneLoad : public UIclassMain 
{
    enum {idle, pollButtons} phase{idle};
    static constexpr int barXspc{150}, barYspc{40},
                     numScenes{10}, nameLength{14};

    char sceneNames[numScenes][nameLength+1];
    colours_t buttonColours;
    UIvGradButton sceneButtons[numScenes] 
    {
           {buttonColours,  20,35, 130, 24, }, // top left button
           {buttonColours}, 
           {buttonColours}, {buttonColours}, {buttonColours}, {buttonColours}, 
           {buttonColours}, {buttonColours}, {buttonColours}, {buttonColours}
        }; 

  public:
    virtual State begin(TFT_eSprite& sprite, colours_t c);
    void setButtonColours(colours_t bc) { buttonColours = bc; }
    virtual State update(Trigger trigger);
    virtual InterTaskRequest& writeToDisplay(void) { return writeToMainLCD(); }
};

//------------------------------------------------------------------
//    888b     d888 8888888 8888888b. 8888888 
//    8888b   d8888   888   888  "Y88b  888   
//    88888b.d88888   888   888    888  888   
//    888Y88888P888   888   888    888  888   
//    888 Y888P 888   888   888    888  888   
//    888  Y8P  888   888   888    888  888   
//    888   "   888   888   888  .d88P  888   
//    888       888 8888888 8888888P" 8888888 
//
class MainMIDIsettings : public UIclassMain 
{
    enum {idle,
          pollCtls, pollStrips, pollSelect,
          drawingCCnumSlider, drawingCCnumLabel,
          drawingChannelNumSlider, drawingChannelNumLabel,
        } phase{idle};
    static constexpr int stripXspc{25}, ccYspc{24},
                     ctlsPerStrip{NUM_STRIP_CONTROLS}, numCtlSrcs{ctlsPerStrip+4},
                     numCtlTypes{7}, // should pick this up somehow...
                     ctlSrcX{20}, ctlSrcY{62}, ctlSrcdY{25},
                     MIDIchX{ctlSrcX+25+20}, ctlTypeX{MIDIchX + 50}, ccNumX{ctlTypeX + 115};
    // strip select
#define FMS_SC(n) faderMonsterSettings.stripsConfig.colours[n].scribble, \
                  faderMonsterSettings.stripsConfig.colours[n].scribble.fg
    uint32_t stripFlags{0};
    UIradioButton stripSelectButtons[NUM_POTS]  
    {
        {FMS_SC(0), stripFlags, 0, 5, 35, 22, 22, nullptr}, // top left button
        {FMS_SC(1), stripFlags, 1, 0,0,0,0, nullptr}, 
        {FMS_SC(2), stripFlags, 2, 0,0,0,0, nullptr}, 
        {FMS_SC(3), stripFlags, 3, 0,0,0,0, nullptr}, 
        {FMS_SC(4), stripFlags, 4, 0,0,0,0, nullptr}, 
        {FMS_SC(5), stripFlags, 5, 0,0,0,0, nullptr}, 
        {FMS_SC(6), stripFlags, 6, 0,0,0,0, nullptr},
        {FMS_SC(7), stripFlags, 7, 0,0,0,0, nullptr}
    }; 
#undef FMS_SC

    // MIDI control type selection
    colours_t buttonColours;
    uint16_t  rimColour;
    uint32_t groupFlags{0};
    UIradioButton ctlTypeButtons[numCtlTypes]  
    {
        {buttonColours, rimColour, groupFlags, 0, ctlTypeX, ctlSrcY, 80, 22, (char*) MIDIcontrolNames[1]}, // top left button
        {buttonColours, rimColour, groupFlags, 1, 0,0,0,0, (char*) MIDIcontrolNames[2]}, 
        {buttonColours, rimColour, groupFlags, 2, 0,0,0,0, (char*) MIDIcontrolNames[3]}, 
        {buttonColours, rimColour, groupFlags, 3, 0,0,0,0, (char*) MIDIcontrolNames[4]}, 
        {buttonColours, rimColour, groupFlags, 4, 0,0,0,0, (char*) MIDIcontrolNames[5]}, 
        {buttonColours, rimColour, groupFlags, 5, 0,0,0,0, (char*) MIDIcontrolNames[6]}, 
        {buttonColours, rimColour, groupFlags, 6, 0,0,0,0, (char*) MIDIcontrolNames[7]}
    }; 


    // control sources (pot / fader / button / pedal / smartknob / X / Y)
    uint32_t midiCtlFlags{0};
    UIradioButton ctlSelectButtons[numCtlSrcs]  
    {
        {buttonColours, rimColour, midiCtlFlags, 0, ctlSrcX, ctlSrcY + ctlSrcdY*0, 22, 22, nullptr, },
        {buttonColours, rimColour, midiCtlFlags, 1, ctlSrcX, ctlSrcY + ctlSrcdY*1, 22, 22, nullptr, fader_button_info},
        {buttonColours, rimColour, midiCtlFlags, 2, ctlSrcX, ctlSrcY + ctlSrcdY*2, 22, 22, nullptr, button_button_info},
        {buttonColours, rimColour, midiCtlFlags, 3, ctlSrcX, ctlSrcY + ctlSrcdY*3, 22, 22, nullptr, pedal_button_22_info},
        {buttonColours, rimColour, midiCtlFlags, 4, ctlSrcX, ctlSrcY + ctlSrcdY*4, 22, 22, nullptr, smartknob_button_22_info},
        {buttonColours, rimColour, midiCtlFlags, 5, ctlSrcX, ctlSrcY + ctlSrcdY*5, 22, 22, nullptr, xctl_button_22_info},
        {buttonColours, rimColour, midiCtlFlags, 6, ctlSrcX, ctlSrcY + ctlSrcdY*6, 22, 22, nullptr, yctl_button_22_info}
    };

    void initSlider(UIslider& s, Textifier& t)
    {
        s.setColours(colours);
        s.setFont(FontSetter::SLIDER_LABEL);
        s.drawValue(pSprite, t);
    }

    //-----------------------------------------------------------------
    char channelNumText[10]{0};
    UIslider channelNumSlider{buttonColours,channelNumText, MIDIchX,95, 10, 79};
    /**
     * Set the channel number slider label according to the current control
     */
    void setChannelNumLabel(Textifier& t)
    {
        t.s("Ch ").i(pControl->channel+1);
    }

    UIclass::State drawChannelNumSlider(void)
    {
        return channelNumSlider.draw(pSprite)
                    ?State::push
                    :State::next;
    }

    UIclass::State drawChannelNumLabel(void)
    {
        Textifier t{channelNumText, 10};
        setChannelNumLabel(t);
        return channelNumSlider.drawValue(pSprite, t)
                ?State::push
                :State::next;
    }

    //-----------------------------------------------------------------
    char ccNumText[10]{0};
    UIslider ccNumSlider{buttonColours,ccNumText, ccNumX,95};
    /**
     * Set the control slider label according to the current control
     */
    void setCCnumLabel(Textifier& t)
    {
        if (ccNumSliderVisible())
        {
            t.s(MIDIcontrolNames[(int) pControl->controlType]).c(' ');
            if (MIDIcontrolType::NOTE == pControl->controlType)
                t.n(pControl->controlNum);
            else 
                t.i(pControl->controlNum);
        }
        else
            t.z(); // zap to empty string            
    }

    bool ccNumSliderVisible(void)
    {
        return MIDIcontrolType::CC == pControl->controlType
            || MIDIcontrolType::RPN == pControl->controlType
            || MIDIcontrolType::NRPN == pControl->controlType
            || MIDIcontrolType::NOTE == pControl->controlType;
    }

    UIclass::State drawCCnumSlider(void)
    {
        UIclass::State result = State::next;

        if (ccNumSliderVisible())
        {
            if (ccNumSlider.draw(pSprite))
                result = State::push;
        }
        else
        {
            if (ccNumSlider.makeBlank()
             && ccNumSlider.draw(pSprite))
                result = State::push;
        }

        return result;
    }

    UIclass::State drawCCnumLabel(void)
    {
        UIclass::State result = State::next;
        Textifier t{ccNumText, 10};
        setCCnumLabel(t);
        if (ccNumSlider.drawValue(pSprite, t))
            result = State::push;

        return result;
    }
    //-----------------------------------------------------------------


    MIDIcontrolSetting* pControl;

  public:
    virtual State begin(TFT_eSprite& sprite, colours_t c);
    void setButtonColours(colours_t bc) { buttonColours = bc; }
    void setRimColour(uint16_t rc) { rimColour = rc; }
    virtual State update(Trigger trigger);
    virtual InterTaskRequest& writeToDisplay(void) { return writeToMainLCD(); }
    void selectStrip(int n, int which = 0) 
    { 
        if (which < 3 && n < 0) // no current strip, but selected a strip control source
            n = 0;

        uiShared.strip = n;
        uiShared.control = which;
        StripControls& ctls = faderMonsterSettings.stripsConfig.controls[n];

        UIradioButton::setActive(stripSelectButtons, NUM_POTS, which<4?n:-1);
        UIradioButton::setActive(ctlSelectButtons, numCtlSrcs, which);
        switch (which)
        {
            case 0: pControl = &ctls.pot; break;
            case 1: pControl = &ctls.fader; break;
            case 2: pControl = &ctls.button; break;
            case 3: pControl = &faderMonsterSettings.miscControls.pedal; break;
            case 4: pControl = &faderMonsterSettings.miscControls.smartknob; break;
            case 5: pControl = &faderMonsterSettings.miscControls.touchX; break;
            case 6: pControl = &faderMonsterSettings.miscControls.touchY; break;
        }
        UIradioButton::setActive(ctlTypeButtons, numCtlTypes, 
                                 (int) pControl->controlType - 1);
        ccNumSlider.setValue(pControl->controlNum, true); // complete re-draw needed
        channelNumSlider.setValue(pControl->channel*5, true);
    }
};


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
class MainXYcontrol : public UIclassMain 
{    
    enum {idle, unDrawCircle, drawCircle} phase{idle};
    TFT_eSprite* pAnimationSprite;
    
    const int CIRCLE_RADIUS{30};
    void _unDrawCircle(GTPoint& pt);
    void _drawCircle(GTPoint& pt);
  public:
    MainXYcontrol(void);
    virtual State begin(TFT_eSprite& sprite, colours_t c);
    virtual State update(Trigger trigger);
    virtual InterTaskRequest& writeToDisplay(void) { return writeToMainLCD(); }
};

//==================================================================
//==================================================================
class MainDummy : public UIclassMain {};
class MainFlipLimit : public UIclassMain {};

//     MAIN_UI_ENTRY(MainTestRects, testRects)

#define MAIN_UI_LIST \
    MAIN_UI_ENTRY(MainColourPicker, colourPicker) \
    MAIN_UI_ENTRY(MainXYcontrol, XYcontrol) \
    MAIN_UI_ENTRY(MainTestRects, testRects) \
    MAIN_UI_ENTRY(MainSceneFiler, testScroller) \
    MAIN_UI_ENTRY(MainExprTune, expr) \
    MAIN_UI_ENTRY(MainSceneLoad, scene) \
    MAIN_UI_ENTRY(MainMIDIsettings, midiSet) \
    MAIN_UI_ENTRY(MainFlipLimit, flipLimit) \
    MAIN_UI_ENTRY(MainConfirm, confirm)  \
    MAIN_UI_ENTRY(MainQwerty, qwerty) 

union MainUI
{
    MainDummy  dummy;
#define MAIN_UI_ENTRY(typ, nam) typ nam;
    MAIN_UI_LIST
#undef MAIN_UI_ENTRY
};

enum {
#define MAIN_UI_ENTRY(typ, nam) MAIN_UI_##typ,
    MAIN_UI_LIST
#undef MAIN_UI_ENTRY
    MAIN_UI_COUNT
};

union MainUIholder
{
    long long aligner;
    uint8_t space[sizeof(MainUI)];
};


#undef BKS

#endif // 0

#endif // !defined(_UI_H_)
