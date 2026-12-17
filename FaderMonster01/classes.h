#if !defined(_CLASSES_H_)
#define _CLASSES_H_

//           d8888 88888888888  d8888   .d8888b.   .d88888b. 88888888888 .d8888b.   d888    .d8888b.   .d8888b.  
//          d88888     888     d8P888  d88P  Y88b d88P" "Y88b    888    d88P  Y88b d8888   d88P  Y88b d88P  Y88b 
//         d88P888     888    d8P 888         888 888     888    888           888   888          888 888    888 
//        d88P 888     888   d8P  888       .d88P 888     888    888         .d88P   888        .d88P 888    888 
//       d88P  888     888  d88   888   .od888P"  888     888    888     .od888P"    888    .od888P"  888    888 
//      d88P   888     888  8888888888 d88P"      888 Y8b 888    888    d88P"        888   d88P"      888    888 
//     d8888888888     888        888  888"       Y88b.Y8b88P    888    888"         888   888"       Y88b  d88P 
//    d88P     888     888        888  888888888   "Y888888"     888    888888888  8888888 888888888   "Y8888P"  
//                                                       Y8b                                                     
//                                                                                                               
//
/*
 * Class to deal with AT42QT2120 touch chip
 */
class AT42QT2120_Wire
{
    TwoWire& theWire;
    int addr;
  public:
    AT42QT2120_Wire(TwoWire& _tw, int _addr) 
    : theWire{_tw}, addr{_addr}
    {}
    void begin(uint32_t frequency = 0);
    bool write(uint8_t* buf, int n);
    bool read(uint8_t* buf, int n);
};

class AT42QT2120_Wire_Async
{
    I2CMaster& theWire;
    int addr{0x55};

    bool finish(uint32_t timeout_millis = 50);
  public:
    AT42QT2120_Wire_Async(I2CMaster& _tw, int _addr) 
    : theWire{_tw}, addr{_addr}
    {}
    void begin(uint32_t frequency = 0);
    bool write(uint8_t* buf, int n);
    bool read(uint8_t* buf, int n);
};

template<class AT42QT2120_I2C>
class AT42QT2120
{
public:    
    AT42QT2120_I2C& theWire;
    uint8_t status[6];
    uint16_t oldK, newK, chg, mask;
  public:
    AT42QT2120(AT42QT2120_I2C& _wire, uint16_t _mask) 
        : theWire{_wire}, mask{_mask} 
        {}

    bool probe(int32_t freq)
    {
        uint8_t dummy{0x42};
        theWire.begin(freq);
        return theWire.write(&dummy,1);
    }

    void prepReadKeys(void)
    {
        uint8_t buf[6]{0};
        theWire.write(buf,1);
        theWire.read(buf,sizeof buf);
    }

    void readKeys(void)
    {
        uint8_t newKeys[2]{3};

        theWire.write(newKeys,1);
        theWire.read(newKeys, sizeof newKeys);

        oldK = (status[4]  << 8) | status[3];
        newK = (newKeys[1] << 8) | newKeys[0];
        chg = (newK ^ oldK) & mask; // ignore unimplemented bits

        status[3] = newKeys[0];
        status[4] = newKeys[1];
    }

    void calibrate(void)
    {
        uint8_t calibrate[]{6,1};
        theWire.write(calibrate,sizeof calibrate);
    }

    void setTouchRecalDelay(uint8_t theDelay)
    {
        uint8_t cmd[]{12,theDelay};
        theWire.write(cmd,sizeof cmd);
    }

    // get info on next changed key; returns false if no changes
    bool getChangedKey(int& keyNum, bool& state)
    {
        bool result = false;
        if (0 != chg)
        {
            uint32_t lsK = ((~chg) + 1) & chg; // find a changed key bit
            keyNum = 31 - __builtin_clz(lsK); // get key number
            state = (newK & lsK) != 0; // what it changed to
            chg &= ~lsK; // mark as dealt with
            result = true;
        }
        return result;
    }
};


//    888      8888888b.   .d8888b.  
//    888      888   Y88b d88P  Y88b 
//    888      888    888 888    888 
//    888      888   d88P 888        
//    888      8888888P"  888        
//    888      888 T88b   888    888 
//    888      888  T88b  Y88b  d88P 
//    88888888 888   T88b  "Y8888P"  
// 
#define LRC_ITEMS \
    LRC_ITEM(invalid, INVALID, -1) \
    LRC_ITEM(Rehearse, REHEARSE, 76) \
    LRC_ITEM(Auto Record, AUTORECORD, 126) \
    LRC_ITEM(Loop End, LOOPEND, 177) \
    LRC_ITEM(Loop Start, LOOPSTART, 228) \
    LRC_ITEM(Auto Loop, AUTOLOOP, 279) \
    LRC_ITEM(Punch In, PUNCHIN, 330) \
    LRC_ITEM(Punch Out, PUNCHOUT, 381) \
    LRC_ITEM(Set Locate, SETLOCATE, 432) \
    LRC_ITEM(Play+Stop, PLAYSTOP, 496) \
    LRC_ITEM(Play+Rewind, PLAYREWIND, 596) \
    LRC_ITEM(Play+F Fwd, PLAYFFWD, 696) \
    LRC_ITEM(Rec+Play, RECPLAY, 796) \
    LRC_ITEM(Play, PLAY, 899) \
    LRC_ITEM(Stop, STOP, 1008) \
    LRC_ITEM(Rewind, REWIND, 1107) \
    LRC_ITEM(F Fwd, FFWD, 1207) \
    LRC_ITEM(Record, RECORD, 1307) \
    LRC_ITEM(idle, IDLE, 1406) 

class LRC
{
  public:
    enum eButton
    {
#define LRC_ITEM(t,e,r) e,
        LRC_ITEMS
#undef LRC_ITEM        
    };    
    struct sButton
    {
        const char* name;
        eButton button;
        int resistance;
    };
  private:
    static constexpr int BUTTON_COUNT{19};
    static constexpr sButton buttons[BUTTON_COUNT]
    {
#define LRC_ITEM(t,e,r) {#t, e, r},
        LRC_ITEMS
#undef LRC_ITEM        
    };
  public:
    static const sButton& getButton(int r)
    {
        const sButton* result = buttons;
        for (int i=0;i<BUTTON_COUNT;i++)
        {
            if (abs(buttons[i].resistance - r) < 20)
            {
                result = buttons+i;
                break;
            }
        }

        return *result;
    }
};
//                           888          888 
//                           888          888 
//                           888          888 
//    88888b.   .d88b.   .d88888  8888b.  888 
//    888 "88b d8P  Y8b d88" 888     "88b 888 
//    888  888 88888888 888  888 .d888888 888 
//    888 d88P Y8b.     Y88b 888 888  888 888 
//    88888P"   "Y8888   "Y88888 "Y888888 888 
//    888                                     
//    888                                     
//    888                                     
//
// Support an expression / dual footswitch pedal on the 
// Premium Pro Pedal Board v1.34 (at the time of writing...)
class ExpressionPedal : public ResponsiveAnalogRead
{
    MCP4018 mcp4018;
    int  (*ADCread)(void);
    void (*setTRCTL)(bool);
    void (*pullupRS_IN)(bool);
    bool (*getRS_IN)(void);
    bool (*getSENSE)(void);

    static constexpr float UNSTABLE{42.0f}, THRESHOLD{0.01f},
                           EXPR_MIN{-0.5f}, EXPR_MAX{0.5f};
    static constexpr uint8_t ALESIS_GAIN{79};
    float getStableValue(int n, int d);
    int   gainSeek(float lower, float upper);
    float scaleValue(float val)
    {
        float mapped = map(val, scaleMin, scaleMax, -1.0f, +1.0f);
        return constrain(mapped, -1.0f, +1.0f);
    }

    static constexpr float R4{1000.0f}, R5{1000.0f}, 
                           openLRC{1406.0f}, softPot{10000.0f};
    float calcLRCpullup(void)
    {
        float rPot = softPot * gain / 127;  // resistance soft pot is set to
        ampGain = 1.0f + (rPot + R4)/R5;    // resulting gain of op-amp circuit
        float lrcCounts = raw / ampGain;    // counts we'd get without that gain
        LRCpullup = (float) ADCmax2*2 / lrcCounts * openLRC - openLRC;

        return LRCpullup;
    }

    bool  isOK{false};
    int   ADCmax2; // half the maximum expected reading
    int   gain;
    int   raw;
    float lastValue, lastResponsiveValue, smooth;
    float scaleMin, scaleMax;
    float LRCpullup{11111.0f}, // close, probably
          ampGain{8.22}, // maybe
          lastRes{1.0f};
    int resCount{0};          
    
  public:
    ExpressionPedal(TwoWire& _wire, 
                    float _mcpResistance,
                    int (*_ADCread)(void), int _ADCmax, 
                    void (*_setTRCTL)(bool),
                    void (*_pullupRS_IN)(bool),
                    bool (*_getRS_IN)(void),
                    bool (*_getSENSE)(void),
                    AnalogBufferDMA& _abdma
                    )
        : ResponsiveAnalogRead{-1, true}, // no assigned pin; sleep enabled
          mcp4018{_wire, _mcpResistance},
          ADCread{_ADCread}, setTRCTL{_setTRCTL},
          pullupRS_IN{_pullupRS_IN}, getRS_IN{_getRS_IN},
          getSENSE{_getSENSE},
          ADCmax2{_ADCmax/2},

          smooth{0.03125f}, scaleMin{-0.7f}, scaleMax{0.7f}
          {}
    
    operator bool() { return isOK && isPresent(); }
    bool begin(void) 
    { 
        bool result = mcp4018.begin(); 
        if (result)
        {
            mcp4018.setDelay(0);
            setGain(55); // middle-ish gain
            isOK = true;

            // ResponsiveAnalogRead settings
            setAnalogResolution(ADCmax2*2);
            setActivityThreshold((float) ADCmax2/2000.0f);
        }
        return result;
    }
    bool isPresent(void) { return (*getSENSE)(); }
    void setExprMode(bool b) 
    { 
        (*setTRCTL)(!b);
        while (IS_DIRTY(PEDAL_TRCTRL))
            vTaskDelay(1);
        (*pullupRS_IN)(!b); 
    }
    float getLRCpullup(void) { return LRCpullup; }
    float getLRCresistance(void)
    {
        float result = LRCpullup/((float) ADCmax2 / raw * 2.0f * ampGain - 1.0f);
        if (fabs(result - lastRes) > 20.0f)
            resCount++;
        else 
            resCount = 0;            
        return result;
    }
    bool isNewLRCbutton(void)
    {
        bool result = false;
        if (resCount > 2)
        {
            result = true;
            lastRes = getLRCresistance();
            resCount = 0;
        }
        return result;
    }
    float getValue(void) {return lastValue; };
    float getResponsiveValue(void) { return lastResponsiveValue; }
    int   getRaw(void)   {return raw; }; // truly raw: sum of multiple ADC readings
    float rawToFloat(int r) { return (float) r / ADCmax2 - 1.0f; } // raw, but mapped to ±1.0f
    void  setSmooth(float s) { smooth = s; }
    float setValue(void);
    void  setGain(uint8_t g) 
    { 
    // Serial.printf("gain: %d\n", g);
        mcp4018.setWiperByte(g); 
        gain = g;
    }
    void  setAlesisLRCgain(void) { setGain(ALESIS_GAIN); }
    int   getGain(void) { return gain; }
    bool  isPressed(int footSwitch);

    enum class eType {none, expression, singleSwitch, dualSwitch, alesisLRC} type;
    eType autoDetect(void);
    int   autoCalibrate(float target, float range = 0.05f);
    void  setScale(float min, float max) 
    { 
        if (max - min > 0.1f)
        {
            scaleMin = min; scaleMax = max;

            // prepare for re-start values save
            faderMonsterLast.pedalSettings.gain     = gain; 
            faderMonsterLast.pedalSettings.scaleMin = min; 
            faderMonsterLast.pedalSettings.scaleMax = max; 

            Serial.printf("Scaling set: %.3f - %.3f\n", scaleMin, scaleMax);
        }
    }
    float getScaled(void) { return scaleValue(lastValue); }
    float getResponsiveScaled(void) { return scaleValue(lastResponsiveValue); }
};

//                                             888                    
//                                             888                    
//                                             888                    
//    88888b.d88b.   .d88b.  88888b.  .d8888b  888888 .d88b.  888d888 
//    888 "888 "88b d88""88b 888 "88b 88K      888   d8P  Y8b 888P"   
//    888  888  888 888  888 888  888 "Y8888b. 888   88888888 888     
//    888  888  888 Y88..88P 888  888      X88 Y88b. Y8b.     888     
//    888  888  888  "Y88P"  888  888  88888P'  "Y888 "Y8888  888     
//
/*
 * Gather together all the components needed for
 * one of the Fader Monster's tasks
 */
extern void taskRoot(void* pfmt);
class FaderMonsterTask
{
        const char* name;
        configSTACK_DEPTH_TYPE stackDepth;
        UBaseType_t priority;
        uint32_t _sendMIDI; //!< task is allowed to send MIDI
    public:
        FaderMonsterTask(const char* _name, 
                         configSTACK_DEPTH_TYPE _stackDepth = 512, 
                         void* _params = nullptr,
                         UBaseType_t _priority = 2)
        : name{_name}, stackDepth{_stackDepth}, priority{_priority}, params{_params}
        {}
        
        virtual BaseType_t create(const char* actualName) // creates task; may do other stuff
        { 
            return xTaskCreate(taskRoot, actualName, stackDepth, this, priority, &handle); 
        } 

        virtual BaseType_t create(void) { return create(name); }

        // Code that actually runs the task
        virtual void run(void) = 0;
        virtual bool sendMIDI(bool b) 
        { 
            // simple flag for now; could do a stack, maybe?
            if (b) 
                _sendMIDI |= 1;
            else 
                _sendMIDI &= ~1;

            return 0 != _sendMIDI;
        }
        bool sendingMIDI(void) { return 0 != _sendMIDI; }

        TaskHandle_t handle;
        void* params;
};

/*
class GenericTask : public FaderMonsterTask
{ 
  public:
    GenericTask(const char* _name, 
              configSTACK_DEPTH_TYPE _stackDepth, 
              void* _params,
              UBaseType_t _priority)
    : FaderMonsterTask{_name, _stackDepth, _params, _priority}
    {}
    
    void run(void) override;
};
*/

//    888b     d888 8888888 8888888b. 8888888 
//    8888b   d8888   888   888  "Y88b  888   
//    88888b.d88888   888   888    888  888   
//    888Y88888P888   888   888    888  888   
//    888 Y888P 888   888   888    888  888   
//    888  Y8P  888   888   888    888  888   
//    888   "   888   888   888  .d88P  888   
//    888       888 8888888 8888888P" 8888888 
// 

enum MIDI_e
{
    CTL_NOT_STRIP=-1,
    CTL_POT=0, CTL_FADER, CTL_BUTTON,
    // these are set thus to allow indexing the lastValues[] array!
    CTL_PEDAL=NUM_POTS*NUM_STRIP_CONTROLS, CTL_SMARTKNOB, CTL_SCREEN_X, CTL_SCREEN_Y,
    CTL_COUNT
};

struct MIDImessage
{
    int    strip;   // strip (0-7) or CTL_NOT_STRIP
    MIDI_e control; // determines the control settings to use
    //float  value;   // ±1.0f, scaled according to control settings
    MIDIcontrolSetting* pSettings;
    int toSend;
    bool   noteOff; // true if it's a note control and we want off
};

struct MIDIscale
{
    uint32_t mask, repeat;
};

class MIDItask : public FaderMonsterTask
{
    //------------------------------------------------------------------------
    // stuff to deal with async requests from another task:
    //typedef InterTaskRequest::Result (MIDItask::* RequestExecutor)(void*);
    struct requestPayload
    {
        MIDImessage message;
    };
    RequestQueue<MIDItask, requestPayload> reqQueue;

    InterTaskRequest::Result doSendMIDI(MIDImessage& msg, uint32_t reqTime);
    //------------------------------------------------------------------------
    static constexpr uint32_t senseInterval{300};
    elapsedMillis sensingTimer{0};

    void sendControlChange(int ccNum, int toSend, int MIDIch);
    void sendProgramChange(int toSend, int MIDIch);
    void sendAfterTouch(int toSend, int MIDIch);
    void sendNoteOn(int noteNum, int velocity, int MIDIch);
    void sendNoteOff(int noteNum, int velocity, int MIDIch);
    void sendPitchBend(int toSend, int MIDIch);
    void sendActiveSensing(void);
    
  public:
    MIDItask(const char* _name, 
              configSTACK_DEPTH_TYPE _stackDepth, 
              void* _params,
              UBaseType_t _priority,
            
              int _reqQlen)
    : FaderMonsterTask{_name, _stackDepth, _params, _priority},
      reqQueue{_reqQlen}
    {}
    
    void run(void) override;
    MIDIcontrolSetting& findSettings(MIDI_e control, int strip, FaderMonsterSettings& settings = faderMonsterSettings);
    static int toInt(MIDIcontrolSetting& ctl, float value);
    static void setControlType(MIDIcontrolSetting& ctl, MIDIcontrolType t);
    static int lastValues[(int) CTL_COUNT];
    int& lastSent(MIDI_e control, int strip);
    bool sendRaw(float value, MIDIreq& midiReq, int n, MIDI_e ctlSource, bool noteOff = false);
    InterTaskRequest::Result sendMIDImessage(InterTaskRequest& req, MIDImessage& msg)
    {
        InterTaskRequest::Result result = InterTaskRequest::Result::done;
        requestPayload payload{msg};
        RequestQueue<MIDItask, requestPayload>::queueEntry entry{&req, payload};

        result = reqQueue.request(entry, 0);

        return result;
    }
};
extern MIDItask midiTask; // needed here for use by subsequent classes

//                                                
//    .d8888b  888  888 88888b.   .d88b.  888d888 
//    88K      888  888 888 "88b d8P  Y8b 888P"   
//    "Y8888b. 888  888 888  888 88888888 888     
//         X88 Y88b 888 888 d88P Y8b.     888     
//     88888P'  "Y88888 88888P"   "Y8888  888     
//                      888                       
//                      888                       
//                      888                       
//                                                
class SuperTask : public FaderMonsterTask
{ 
public:    
    //------------------------------------------------------------------------
    // stuff to deal with async requests from another task:
    typedef InterTaskRequest::Result (SuperTask::* RequestExecutor)(void*);
    struct requestPayload
    {
        RequestExecutor requestExecutor;
        void* context;
    };
    RequestQueue<SuperTask, requestPayload> reqQueue;

    //InterTaskRequest::Result doCalibrateTouch(void*);
    InterTaskRequest::Result doUpdateMainTouch(void* pGTPoint);
    InterTaskRequest::Result doProcessSmartKnob(void* pSKreport);
    InterTaskRequest::Result doTouchChange(void* pTouch);
    InterTaskRequest::Result doButtonChange(void* pButtonWithLED);
    //------------------------------------------------------------------------

    void loopFn(void);
    InterTaskRequest touchCalibrationRequest, saveSettingsRequest, generalRequest,
                     touchReq, buttonReq;

    // display UI
    MainUIholder _ui;
    UIclass& ui;
    bool flipui;
    int whichUI, targetUI;
    int UIstack[MAIN_UI_STACK_SIZE];
    int UIstackIndex{0};
    uint32_t doneFlags{UINT32_MAX}; // everything is done
    bool processUI(void);
    void copyName(char* name);

    // power
    bool powerOffRequested{false};
    void powerOff(void);
    void rearmPowerButton(void);

    // SmartKnob
    void forceSmartKnobPosition(int n);

  public:
    SuperTask(const char* _name, 
              configSTACK_DEPTH_TYPE _stackDepth = 512, 
              void* _params = nullptr,
              UBaseType_t _priority = 2,
            
              int _queueLength = 1)
    : FaderMonsterTask{_name, _stackDepth, _params, _priority},
      reqQueue{_queueLength},
      ui{*((UIclass*) _ui.space)}, flipui{false}, whichUI{0}
    {}
    
    void run(void) override;
    bool flipUI(bool force = false) { return (0 == UIstackIndex || force)?(flipui = true):false; }
    void flipTo(int ui = -1, bool force = false) 
    { 
        if (ui < 0)
            ui = whichUI+1;

        if (flipUI(force)) 
        { 
            int newUI = ui % MAIN_UI_COUNT;

            if (whichUI != newUI)
                targetUI = newUI;
            else
                flipui = false;
        } 
    }
    void pushUI(int ui);
    void popUI(void);
    void requestPowerOff(void) { powerOffRequested = true; }

    //------------------------------------------------------------------------
    // stuff for UI to do actions
    void loadSettings(char* name);
    void saveSettings(char* name);
    void deleteSettings(char* name);
    void renameSettings(FileMatch&);
    //------------------------------------------------------------------------
    // stuff to allow another task to make async requests:
    InterTaskRequest& updateMainTouch(InterTaskRequest& req, GTPoint& touchPoint, TickType_t timeout = 0);
    InterTaskRequest& sendSmartKnobReport(InterTaskRequest& req, SmartKnobReport& SKreport, TickType_t timeout = 0);
    bool touchChanged(TouchStatus& touch)
    {
        requestPayload payload{&SuperTask::doTouchChange, &touch};
        RequestQueue<SuperTask, requestPayload>::queueEntry entry{&touchReq, payload};

        return reqQueue.request(entry, 0) <= InterTaskRequest::done;
    }

    void buttonChanged(ButtonWithLED& button)
    {
        requestPayload payload{&SuperTask::doButtonChange, &button};
        RequestQueue<SuperTask, requestPayload>::queueEntry entry{&buttonReq, payload};

        reqQueue.request(entry, 0);
    }

    virtual bool sendMIDI(bool b); 

    char headerText[40]{0}; // header for main LCD screen
    char enteredText[40]{0};
    bool isRunning{false};
};

//    888                              888      
//    888                              888      
//    888                              888      
//    888888 .d88b.  888  888  .d8888b 88888b.  
//    888   d88""88b 888  888 d88P"    888 "88b 
//    888   888  888 888  888 888      888  888 
//    Y88b. Y88..88P Y88b 888 Y88b.    888  888 
//     "Y888 "Y88P"   "Y88888  "Y8888P 888  888 
//
typedef AT42QT2120<AT42QT2120_Wire_Async> touchChipDriverAsync;
class TouchTask : public FaderMonsterTask
{
    //------------------------------------------------------------------------
    // stuff to deal with async requests from another task:
    typedef InterTaskRequest::Result (TouchTask::* RequestExecutor)(void*);
    struct requestPayload
    {
        RequestExecutor requestExecutor;
        void* context;
    };
    RequestQueue<TouchTask, requestPayload> reqQueue;

    InterTaskRequest::Result doCalibrateTouch(void*);
    InterTaskRequest GT911req, potTouchReq;
    MIDIreq midiReqX, midiReqY;

    uint8_t pendingStripTouch{0}, pendingSuperTouch{0};
    //------------------------------------------------------------------------

    void initTouch(void);
    void updateTouch(void);
    void pollTouch(void);
    void updateKeyStatuses(touchChipDriverAsync& touch);

    void startGT911(TaskHandle_t owner);
    uint8_t updateGT911(void);
    void processGT911(int n);

    bool touchIsReset{false};   // weird reset sequence is completed
    bool touchReady{false};     // touch is ready
  public:
    static constexpr uint32_t touchFlag = 1;
    static constexpr uint32_t GT911Flag = 2;

    TouchTask(const char* _name, 
              configSTACK_DEPTH_TYPE _stackDepth, 
              void* _params,
              UBaseType_t _priority,

              int _queueLength,
              touchChipDriverAsync& _atq
            )
            : FaderMonsterTask{_name, _stackDepth, _params, _priority},
              reqQueue{_queueLength}, touchChip{_atq}
        {}
    void run(void) override;
            
    //------------------------------------------------------------------------
    // stuff to allow another task to make async requests:
    InterTaskRequest::Result requestCalibration(InterTaskRequest& req)
    {
        requestPayload payload{&TouchTask::doCalibrateTouch, nullptr};
        RequestQueue<TouchTask, requestPayload>::queueEntry entry{&req, payload};
        return reqQueue.request(entry);
    }
    //------------------------------------------------------------------------
    
    touchChipDriverAsync& touchChip;

    // CTP touch screen stuff
    GTPoint lastTouch, lastRawTouch;
    uint32_t lastTouchTime;
    void waitForReset(TickType_t pollInterval) { while (!touchIsReset) vTaskDelay(pollInterval); }

    /**
     * Return raw touch position.
     * Values are X<->Y swapped, in the range 0-959, 
     * with X bottom to top, Y left to right
     */
    GTPoint getLastRawTouch(void) 
    {
        GTPoint result;

        taskENTER_CRITICAL();
        result = lastRawTouch;
        taskEXIT_CRITICAL();
        
        return result;
    }

    bool supplyValid{false};
    bool checkChange{true}; // public: set by ISR
    static TouchStatus keyStatuses[NUM_POTS];
    int whichTouch(TouchStatus& tch) 
    { 
        return TouchStatus::whichTouch(tch, keyStatuses);
    }
    UBaseType_t messagesWaiting(void) { return reqQueue.messagesWaiting(); }
};

//    888                              888             d8888 8888888b.   .d8888b.  
//    888                              888            d88888 888  "Y88b d88P  Y88b 
//    888                              888           d88P888 888    888 888    888 
//    888888 .d88b.  888  888  .d8888b 88888b.      d88P 888 888    888 888        
//    888   d88""88b 888  888 d88P"    888 "88b    d88P  888 888    888 888        
//    888   888  888 888  888 888      888  888   d88P   888 888    888 888    888 
//    Y88b. Y88..88P Y88b 888 Y88b.    888  888  d8888888888 888  .d88P Y88b  d88P 
//     "Y888 "Y88P"   "Y88888  "Y8888P 888  888 d88P     888 8888888P"   "Y8888P"  
//
typedef AT42QT2120<AT42QT2120_Wire> touchChipDriverWire;
class BacklightControl
{
    // update slowly-ish; 2 steps every 5ms is good
    void _update(void)
    {
        if (current != target)
        {
            int amount = lastUpdate * 2 / 5000;
            if (amount >= 1)
            {
                lastUpdate -= amount * 5000 / 2;
                if (current > target)
                {
                    amount = -amount;
                    current += amount;
                    if (current < target) current = target;
                }
                else 
                {
                    current += amount;
                    if (current > target) current = target;
                }
                analogWrite(pin, current);
            }
        }
    }
  public:
    BacklightControl(int _pin, int _current)
        : pin{_pin}, current{_current}, target{_current}
        {
            pinMode(pin, arduino::OUTPUT);
            analogWrite(pin, current);
        }
    int pin;
    int current, target;
    elapsedMicros lastUpdate;

    void set(int t) { target = t; lastUpdate = 0; }
    void update(void) { _update(); }
};

class TouchADCtask : public FaderMonsterTask
{
public:    
    //------------------------------------------------------------------------
    // stuff to deal with async requests from another task:
    typedef InterTaskRequest::Result (TouchADCtask::* RequestExecutor)(void*);
    struct requestPayload
    {
        RequestExecutor requestExecutor;
        void* context;
    };
    RequestQueue<TouchADCtask, requestPayload> reqQueue;

    InterTaskRequest::Result doCalibrateTouch(void*);
    InterTaskRequest::Result doPedalSettings(void*);
    InterTaskRequest saveSettingsReq;

    uint8_t pendingStripTouch{0}, pendingSuperTouch{0};
    //------------------------------------------------------------------------

    void initTouch(void);
    void updateTouch(void);
    void pollTouch(void);
    void pollPedal(void);
    void updateKeyStatuses(touchChipDriverWire& touch);

  public:
    static constexpr uint32_t touchFlag = 1;

    TouchADCtask(const char* _name, 
              configSTACK_DEPTH_TYPE _stackDepth, 
              void* _params,
              UBaseType_t _priority,

              int _queueLength,
              touchChipDriverWire& _atq,
              ExpressionPedal& _expr
            )
            : FaderMonsterTask{_name, _stackDepth, _params, _priority},
              reqQueue{_queueLength}, touchChip{_atq},
              expressionPedal{_expr}
        {}
    void run(void) override;
            
    //------------------------------------------------------------------------
    // stuff to allow another task to make async requests:
    InterTaskRequest::Result requestCalibration(InterTaskRequest& req)
    {
        requestPayload payload{&TouchADCtask::doCalibrateTouch, nullptr};
        RequestQueue<TouchADCtask, requestPayload>::queueEntry entry{&req, payload};
        return reqQueue.request(entry);
    }
    
    InterTaskRequest::Result setPedalSettings(InterTaskRequest& req, PedalSettings& settings)
    {
        requestPayload payload{&TouchADCtask::doPedalSettings, &settings};
        RequestQueue<TouchADCtask, requestPayload>::queueEntry entry{&req, payload};
        return reqQueue.request(entry);
    }
    
    //------------------------------------------------------------------------
    
    touchChipDriverWire& touchChip;
    BacklightControl mainBacklight{MAINLCD_BL, 0};
    BacklightControl scribbleBacklight{SCRIBBLE_BL, 0};

    bool checkChange{true}; // public: set by ISR
    static TouchStatus keyStatuses[NUM_POTS];
    int whichTouch(TouchStatus& tch) 
    { 
        return TouchStatus::whichTouch(tch, keyStatuses);
    }
    UBaseType_t messagesWaiting(void) { return reqQueue.messagesWaiting(); }
    void saveSettings(void);

    //------------------------------------------------------------------------
    bool pedalPresent{false};
    elapsedMillis em, detectEm;

    uint32_t enablePedalPrint{0};//{10};
    ExpressionPedal& expressionPedal;
    bool tuningPedal{false}; // true if UI is set to "tuning pedal"

    MIDIreq pedalMIDIreq;
};


//            d8b                   888      8888888888 8888888b.           
//            Y8P                   888      888        888  "Y88b          
//                                  888      888        888    888          
//    888d888 888 88888b.   .d88b.  888      8888888    888    888 .d8888b  
//    888P"   888 888 "88b d88P"88b 888      888        888    888 88K      
//    888     888 888  888 888  888 888      888        888    888 "Y8888b. 
//    888     888 888  888 Y88b 888 888      888        888  .d88P      X88 
//    888     888 888  888  "Y88888 88888888 8888888888 8888888P"   88888P' 
//                              888                                         
//                         Y8b d88P                                         
//                          "Y88P"                                          
//  
class RingLEDsTask : public FaderMonsterTask
{ 
  public:
    RingLEDsTask(const char* _name, 
              configSTACK_DEPTH_TYPE _stackDepth, 
              void* _params,
              UBaseType_t _priority)
    : FaderMonsterTask{_name, _stackDepth, _params, _priority}
    {}
    
    void run(void) override;
};

//                              d8b 888      888      888          
//                              Y8P 888      888      888          
//                                  888      888      888          
//    .d8888b   .d8888b 888d888 888 88888b.  88888b.  888  .d88b.  
//    88K      d88P"    888P"   888 888 "88b 888 "88b 888 d8P  Y8b 
//    "Y8888b. 888      888     888 888  888 888  888 888 88888888 
//         X88 Y88b.    888     888 888 d88P 888 d88P 888 Y8b.     
//     88888P'  "Y8888P 888     888 88888P"  88888P"  888  "Y8888  
// 
class ScribbleTask : public FaderMonsterTask
{ 
    //------------------------------------------------------------------------
    // stuff to deal with async requests from another task:
    typedef InterTaskRequest::Result (ScribbleTask::* RequestExecutor)(void*);
    struct requestPayload
    {
        RequestExecutor requestExecutor;
        void* context;
    };
    RequestQueue<ScribbleTask, requestPayload> reqQueue;

    InterTaskRequest::Result doUpdateDirty(void* pScribble);
    //------------------------------------------------------------------------

    static TFT_TYPE tft1, tft2, tft3, tft4, 
                    tft5, tft6, tft7, tft8;
    static TFT_TYPE* scribbles[NUM_POTS];
    static InterTaskRequest updateDirtyReq;
    static bool initComplete;
    uint16_t* DMAbuffer;

    void setDMAcompletionISR(void (*isr)(TFT_eSPI& which))
    {
        for (int i=0; i<NUM_POTS; i++)
            scribbles[i]->dmaAttachCompletionISR(isr);
    }

    void init(void); // task startup; separate so we can put it it FLASHMEM

    void initDisplayPins(void);
    bool doAphase(int i, int& phase);
    void phasedInit(void);
    void fillUnique(TFT_TYPE& tft, int i);

  public:
    ScribbleTask(const char* _name, 
              configSTACK_DEPTH_TYPE _stackDepth, 
              void* _params,
              UBaseType_t _priority,
            
              int _queueLength)
    : FaderMonsterTask{_name, _stackDepth, _params, _priority},
      reqQueue{_queueLength},
      DMAbuffer{nullptr}
    {}
   
    static TFT_TYPE& getTFT(uint8_t n) { return *scribbles[n % NUM_POTS]; }
    
    void run(void) override;
    void setDMAbuffer(uint16_t* buf) { DMAbuffer = buf; }
    static bool tftInitComplete(void) { return initComplete; }

    //------------------------------------------------------------------------
    // stuff to allow another task to make async requests:
    InterTaskRequest& updateDirty(InterTaskRequest& req, TFT_eSprite& scribble, TickType_t timeout = 0);
};

//    888b     d888          d8b          888      .d8888b.  8888888b.  
//    8888b   d8888          Y8P          888     d88P  Y88b 888  "Y88b 
//    88888b.d88888                       888     888    888 888    888 
//    888Y88888P888  8888b.  888 88888b.  888     888        888    888 
//    888 Y888P 888     "88b 888 888 "88b 888     888        888    888 
//    888  Y8P  888 .d888888 888 888  888 888     888    888 888    888 
//    888   "   888 888  888 888 888  888 888     Y88b  d88P 888  .d88P 
//    888       888 "Y888888 888 888  888 88888888 "Y8888P"  8888888P"  
//  
class MainLCDtask : public FaderMonsterTask
{ 
  private:
    //------------------------------------------------------------------------
    // stuff to deal with async requests from another task:
    typedef InterTaskRequest::Result (MainLCDtask::* RequestExecutor)(void*);
    struct requestPayload
    {
        RequestExecutor requestExecutor;
        void* context;
    };
    RequestQueue<MainLCDtask, requestPayload> reqQueue;

    InterTaskRequest& sendPayload(InterTaskRequest& req, requestPayload& payload, TickType_t timeout);

    InterTaskRequest::Result doUpdateDirty(void* pScribble);
    InterTaskRequest::Result doSaveSettings(void* fileName);
    InterTaskRequest::Result doLoadSettings(void* fileName);
    InterTaskRequest::Result doDeleteSettings(void* fileName);
    InterTaskRequest::Result doRenameSettings(void* fileMatch);
    InterTaskRequest::Result doUpdateFileList(void* fileMatch);
    //------------------------------------------------------------------------
    // TFT-related stuff
    TFT_TYPE& tft;
    TFT_eSprite& sprite;
    TFT_eSprite& animationSprite;
    //TFT_TYPE* ptft;
    InterTaskRequest updateDirtyReq, miscReq;
    bool initComplete;
    bool loadWasManual;
    uint16_t* DMAbuffer;

    void setDMAcompletionISR(void (*isr)(TFT_eSPI& which))
    {
        tft.dmaAttachCompletionISR(isr);
    }

    void init(void); // task startup; separate so we can put it it FLASHMEM

    void initDisplayPins(void);
    bool doAphase(int& phase);
    void phasedInit(void);
    bool TFTdmaWait(int pixels);

    //------------------------------------------------------------------------
    // LittleFS-related stuff
    bool initFS(void);
    bool recordLastSetting(const char* fileName, int tries = 1); // because more doesn't help...
    bool restoreLastSetting(void);
    //------------------------------------------------------------------------

    
  public:
    MainLCDtask(const char* _name, 
              configSTACK_DEPTH_TYPE _stackDepth, 
              void* _params,
              UBaseType_t _priority,
            
              TFT_TYPE& _tft,
              TFT_eSprite& _spr,
              TFT_eSprite& _aspr,
              int _queueLength)
    : FaderMonsterTask{_name, _stackDepth, _params, _priority},
      reqQueue{_queueLength},
      tft{_tft}, sprite{_spr}, animationSprite{_aspr},
      DMAbuffer{nullptr}
    {}
   
    TFT_TYPE& getTFT(void) { return tft; }
    
    void run(void) override;
    void setDMAbuffer(uint16_t* buf) { DMAbuffer = buf; }
    bool tftInitComplete(void) { return initComplete; }
    TFT_eSprite& getSprite(void) { return sprite; }
    TFT_eSprite& getAnimationSprite(void) { return animationSprite; }

    bool pauseOutput{false}; // temporary hack...
    bool zapScreen{false}; // as is this
    bool opIsSave;
    int timeoutCount, stallCount;
    UBaseType_t messagesWaiting(void) { return reqQueue.messagesWaiting(); }
   //------------------------------------------------------------------------
    // stuff to allow another task to make async requests:
    InterTaskRequest& updateDirty(InterTaskRequest& req, TFT_eSprite& scribble, TickType_t timeout = 0);
    InterTaskRequest& saveSettings(InterTaskRequest& req, char* fileName, TickType_t timeout = 0);
    InterTaskRequest& loadSettings(InterTaskRequest& req, char* fileName, TickType_t timeout = 0);
    InterTaskRequest& deleteSettings(InterTaskRequest& req, char* fileName, TickType_t timeout = 0);
    InterTaskRequest& renameSettings(InterTaskRequest& req, FileMatch& filesFromTo, TickType_t timeout = 0);
    InterTaskRequest& updateFileList(InterTaskRequest& req, FileMatch& match, TickType_t timeout = 0);
    
};

//             888            d8b          
//             888            Y8P          
//             888                         
//    .d8888b  888888 888d888 888 88888b.  
//    88K      888    888P"   888 888 "88b 
//    "Y8888b. 888    888     888 888  888 
//         X88 Y88b.  888     888 888 d88P 
//     88888P'  "Y888 888     888 88888P"  
//                                888      
//                                888      
//                                888      
//                                         
//
/*
 * Configuration for a strip
 * This is outside the strip, as we want a convenient method to
 * load it from the filesystem
 * /
struct colours_t {
    uint16_t fg,bg,txt;
};
*/

class StripConfig
{
  public:
    // ring LEDs
    struct {
        int colour; // colour
        int pattern[LEDS_PER_RING]; // pattern
    } ringLEDs;

    // scribble display
    struct {
        colours_t colours;
    } scribble;
};

// strip task
class StripTask : public FaderMonsterTask
{ 
    //------------------------------------------------------------------------
    // stuff to deal with async requests from another task:
    typedef InterTaskRequest::Result (StripTask::* RequestExecutor)(void*);
    struct requestPayload
    {
        RequestExecutor requestExecutor;
        void* context;
    };
    RequestQueue<StripTask, requestPayload> reqQueue;

    InterTaskRequest::Result doPotChange(void* pNothing);
    InterTaskRequest::Result doTouchChange(void* pNothing);
    InterTaskRequest::Result doFaderChange(void* pNothing);
    InterTaskRequest::Result doKeyChange(void* pNothing);
    InterTaskRequest::Result doTFTcolourChange(void* pNothing);
    InterTaskRequest::Result doSettingsChange(void* pNothing);
    
    //------------------------------------------------------------------------
    static StripTask* tasks[NUM_POTS];

    StripColours& cfg;

    float lastFader{-99999.0f};

    LEDring<NUM_POTS> ring;   // our LED ring
    ContinuousPot& pot;       // ...continuous pot...
    FaderPot& fader;          // ...and fader...
    TouchStatus& potTouch,    // ...and their pot 
               & faderTouch;  // and fader touch sensors...
    TFT_eSprite& scribble;    // ...scribble strip display...
    // Fader& fader;          // ...fader
    ButtonWithLED& button;    // ...button (control and LED)

    static constexpr float POT_NOT_SET{-999.0f};
    static constexpr float sa{2*18.0f}, ea{360.0f - 2*18.0f}; // TFT_eSPI has zero at 6 o'clock
    static constexpr int BUF_SIZE{30};

    InterTaskRequest updateReq; // used to monitor progress of display update

    // ring LEDs
    void setDot(float value, uint32_t colour);
    void setDotCurrent(void) { setDot(pot.getCurrent(), useRingPattern?RingLEDs<NUM_POTS>::USE_PATTERN:cfg.ringLEDs.colour); }

    // 
    void setKeyColour(void) 
    { 
        button.setPixel(0 == cfg.buttonLED.colour   // never been set...
                          ? cfg.ringLEDs.colour     // ..use ring colour
                          : cfg.buttonLED.colour);  // use configured colour
    }

    // display UI
    ScribbleUIholder _ui;
    UIclass& ui;

    bool flipui{false};
    int whichUI, targetUI; // task chooses initial value
    elapsedMillis flipTimer;

  public:
    StripTask(const char* _name, 
              configSTACK_DEPTH_TYPE _stackDepth, 
              void* _params,
              UBaseType_t _priority,
            
              int _num, int _reqQlen,
              RingLEDs<NUM_POTS>& _rings,
              ContinuousPot& _pot, 
              FaderPot& _fader, 
              TouchStatus& _potTouch, TouchStatus& _faderTouch,
              TFT_eSprite& _scribble,
              ButtonWithLED& _button,
              StripColours& _cfg
            )
    : FaderMonsterTask{_name, _stackDepth, _params, _priority},
      reqQueue{_reqQlen}, cfg{_cfg},
      ring{LEDring{_rings,_num}}, 
      pot{_pot}, fader{_fader}, 
      potTouch{_potTouch}, faderTouch{_faderTouch},
      scribble{_scribble},
      button{_button}, 
      ui{*((UIclass*) _ui.space)},
      num{_num}, bright{0},
      useRingPattern{false}
    { }
    static void CreateTasks(void);
    static StripTask& getStripTask(int n) { return *tasks[n]; }
    static TouchStatus& getStripPotTouch(int n) { return tasks[n]->potTouch; }
    static TouchStatus& getStripFaderTouch(int n) { return tasks[n]->faderTouch; }
    static ContinuousPot& getStripPot(int n) { return tasks[n]->pot; }
    static FaderPot& getStripFader(int n) { return tasks[n]->fader; }
    
    void run(void) override;

    //------------------------------------------------------------------------
    // stuff we use to make async requests to another task :
    InterTaskRequest::Result updateDisplay(ScribbleTask& scribbleTask)
    {
        return scribbleTask.updateDirty(displayReq, scribble, 0).status;
    }

    //------------------------------------------------------------------------
    // stuff to allow another task to make async requests:
    // called from potsTask to say our pot value has changed
    void potChanged(void)
    {
        requestPayload payload{&StripTask::doPotChange, nullptr};
        RequestQueue<StripTask, requestPayload>::queueEntry entry{&potReq, payload};

        reqQueue.request(entry, 0);
    }

    bool touchChanged(TouchStatus& touch)
    {
        requestPayload payload{&StripTask::doTouchChange, &touch};
        RequestQueue<StripTask, requestPayload>::queueEntry entry{&touchReq, payload};

        InterTaskRequest::Result itrr = reqQueue.request(entry, 3);
        return itrr <= InterTaskRequest::done;
    }

    void faderChanged(void)
    {
        requestPayload payload{&StripTask::doFaderChange, nullptr};
        RequestQueue<StripTask, requestPayload>::queueEntry entry{&faderReq, payload};

        reqQueue.request(entry, 0);
    }

    void keyChanged(ButtonWithLED& key)
    {
        requestPayload payload{&StripTask::doKeyChange, &key};
        RequestQueue<StripTask, requestPayload>::queueEntry entry{&keyReq, payload};

        reqQueue.request(entry, 0);
    }

    InterTaskRequest::Result tftColourChanged(void)
    {
        requestPayload payload{&StripTask::doTFTcolourChange, nullptr};
        RequestQueue<StripTask, requestPayload>::queueEntry entry{&uiReq, payload};

        return reqQueue.request(entry, 0);
    }

    InterTaskRequest::Result settingsChanged(void)
    {
        requestPayload payload{&StripTask::doSettingsChange, nullptr};
        RequestQueue<StripTask, requestPayload>::queueEntry entry{&uiReq, payload};

        return reqQueue.request(entry, 0);
    }

    bool flipUI(bool force = false) { return /* (0 == UIstackIndex || force)? */(flipui = true) /* :false */ ; }
    void flipTo(int ui = -1, bool force = false) 
    { 
        // make a valid UI number
        if (ui < 0)
            ui = whichUI+1;
        ui = ui % SCRIBBLE_UI_COUNT;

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

    int num; // which strip this is (0-7)
    static int globalBright;
    int bright;
    bool useRingPattern;
    InterTaskRequest displayReq,        // outgoing
                     potReq, touchReq,  // incoming
                     faderReq, keyReq, uiReq;
};

//                      888             
//                      888             
//                      888             
//    88888b.   .d88b.  888888 .d8888b  
//    888 "88b d88""88b 888    88K      
//    888  888 888  888 888    "Y8888b. 
//    888 d88P Y88..88P Y88b.       X88 
//    88888P"   "Y88P"   "Y888  88888P' 
//    888                               
//    888                               
//    888                               
// 

/**
    Pots task.
    pots, faders and port expanders are all on the
    same SPI bus, so need to be dealt with together
 */
class PotsTask : public FaderMonsterTask
{ 
    static MIDIreq potReqs[NUM_POTS];
    static MIDIreq faderReqs[NUM_FADERS];
    static MIDIreq buttonReqs[NUM_POTS];

    static ContinuousPot allPots[NUM_POTS];     //!< status for all pots
    static FaderPot    allFaders[NUM_FADERS];   //!< status for all faders
    static StripTask* stripTasks[NUM_POTS];     //!< pointers to strip tasks that "own" each pot
    
    //! Update ADC readings
    void updateADCs(void);

    //! Update button statuses
    void updateButtons(void);

    //! Convert raw ADC reading to volts
    // \return voltage level
    float raw2volts(uint16_t raw) //!< raw ADC reading
        { return (float) raw / 65535.0f * 5.0f; }

  public:
    PotsTask(const char* _name, //!< task name
              configSTACK_DEPTH_TYPE _stackDepth, //!< task stack size (in 32-bit words)
              void* _params, //!< parameters
              UBaseType_t _priority) //!< priority
    : FaderMonsterTask{_name, _stackDepth, _params, _priority}
    {}
    
    void run(void) override;    //!< FreeRTOS task

    //! \return reference to a specific pot instance
    ContinuousPot& getPot(int n) //!< instance index
        { return allPots[n]; }

    //! \return reference to a specific pot instance
    FaderPot& getFader(int n) //!< instance index
        { return allFaders[n]; }

    //! Inform pots task of the strip task that "owns" a pot instance        
    void setOwner(StripTask* pTask, //!< pointer to a strip task instance
                  int n) //!< pot instance index
                  { stripTasks[n] = pTask; }

    //! Notify strip task that the pot it owns has changed value.
    //! Also sends a MIDI message if the value is different from the previous one.
    void notifyPotOwner(int n, bool retry = false) //!< pot instance index
    { 
        if (!retry && allPots[n].available())
        {
            if (nullptr != stripTasks[n]) 
                stripTasks[n]->potChanged(); 
            retry = true;
        }

        if (retry) midiTask.sendRaw(allPots[n].getCurrent(), potReqs[n], n, CTL_POT);
    }

    //! Notify strip task that the fader it owns has changed value.
    //! Also sends a MIDI message if the value is different from the previous one.
    void notifyFaderOwner(int n, bool retry = false) //!< fader instance index
    { 
        if (!retry && allFaders[n].available())
        {
            if (nullptr != stripTasks[n]) 
                stripTasks[n]->faderChanged(); 
            retry = true;
        }

        if (retry) midiTask.sendRaw(allFaders[n].getCurrent(), faderReqs[n], n, CTL_FADER);
    }

    // debug stuff
    static void printADCs(void);
    static void potsToRaw(void)
    {
        for (int i=0;i<NUM_POTS;i++)
        {
            allPots[i].setCurrent(allPots[i].getRaw());
        }
    }
};



//     .d8888b.                                 888    888    d8P                    888      
//    d88P  Y88b                                888    888   d8P                     888      
//    Y88b.                                     888    888  d8P                      888      
//     "Y888b.   88888b.d88b.   8888b.  888d888 888888 888d88K     88888b.   .d88b.  88888b.  
//        "Y88b. 888 "888 "88b     "88b 888P"   888    8888888b    888 "88b d88""88b 888 "88b 
//          "888 888  888  888 .d888888 888     888    888  Y88b   888  888 888  888 888  888 
//    Y88b  d88P 888  888  888 888  888 888     Y88b.  888   Y88b  888  888 Y88..88P 888 d88P 
//     "Y8888P"  888  888  888 "Y888888 888      "Y888 888    Y88b 888  888  "Y88P"  88888P"  
// 

class SmartKnobTask : public FaderMonsterTask
{
//public:    
    //------------------------------------------------------------------------
    // stuff to deal with async requests from another task:
    //typedef InterTaskRequest::Result (SmartKnobTask::* RequestExecutor)(void*);
    typedef InterTaskRequest::Result (SmartKnobTask::* RequestExecutor)(void*);
    struct requestPayload
    {
        RequestExecutor requestExecutor;
        void* context;
    };
    RequestQueue<SmartKnobTask, requestPayload> reqQueue;

    InterTaskRequest::Result doSetConfig(void* pCfg);
    InterTaskRequest::Result doPushConfig(void*);
    InterTaskRequest::Result doPopConfig(void*);
    InterTaskRequest::Result doSetPosition(void*);
    InterTaskRequest toMIDI, toSuper;
    //------------------------------------------------------------------------
    static void knobPacketHandler(const uint8_t* buffer, size_t size);
    void packetHandler(const uint8_t* buffer, size_t size);
    void sendReport(SmartKnobReport& report, bool force = false);
    bool knobSendConfig(const PB_SmartKnobConfig& cfg);
    void weirdStartup(void);

    PacketSerial_<COBS, 0, 512> knobSerial;
    size_t last_size;
    // last reported values
    const int LAST_POSITION_INVALID{-999'999'999};
    PB_SmartKnobState SKstate;
    float last_sub_position;
    SmartKnobReport report; // persistent report to which we can pass a pointer
    const uint32_t suspendFor{100}; // suspend reports for this many milliseconds after config change
    const uint32_t smoothAfter{300}; // start smoothing this many milliseconds after config change
    elapsedMillis lastConfigChange{0};
    uint32_t packetCount{0};
    static constexpr float smoothFactor = 0.1f;
    float smooth_sub_position; // used to reduce jitter in sub-position reports
    uint8_t tx_buffer_[300]; // should be enough...
    uint32_t tx_nonce;
    static SmartKnobTask* pThisTask;
    //const PB_SmartKnobConfig* pCurrentConfig{nullptr};
    SmartKnobConfigStackEntry configStack[SK_CONFIG_STACK_SIZE];
    int configStackPointer{0};
    bool configChangePending{false};

    MIDIreq midiReq;
    //------------------------------------------------------------------------

  public:
    SmartKnobTask(const char* _name, 
              configSTACK_DEPTH_TYPE _stackDepth, 
              void* _params,
              UBaseType_t _priority,
            
              int _reqQlen)
    : FaderMonsterTask{_name, _stackDepth, _params, _priority},
      reqQueue{_reqQlen}
    {}
    
    void run(void) override;
    InterTaskRequest& setConfig(InterTaskRequest& req, const PB_SmartKnobConfig& cfg);
    InterTaskRequest& pushConfig(InterTaskRequest& req, const PB_SmartKnobConfig& cfg);
    InterTaskRequest& popConfig(InterTaskRequest& req);
    InterTaskRequest& setPosition(InterTaskRequest& req, const int32_t position);

    static PB_SmartKnobConfig configs[5];
    int whichConfig;
    int last_position;
};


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
// ******* now in settings.h **********
// *** auto-built by configMaker.py ***

/**
 * Methods to save and load settings from CSV files
 */
class Settings
{
    static offsetResult testToOffset(char* str, CfgBaseOffset& cfgbo);
    static void testToCSV(Stream& s,
                        CfgBaseOffset& cfgbo, //!< structure to save
                        char* buf,            //!< text buffer: must be big enough!
                        const int bufOff=0);  //!< where to append
    static int loadFromCSV(File& s,
                        CfgBaseOffset& cfgbo); //!< structure to load)
  public:
    static void save(Stream& s, CfgBaseOffset& f);
    static int  load(File& s, CfgBaseOffset& f);
    static char* safe_strncpy(char* dst, const char* src, size_t num)
    {
        strncpy(dst, src, num-1);
        dst[num-1] = 0; // what should have been the case for the original
        return dst;
    }

    static char* safe_zapchar(char* dst, char was, char is)
    {
        char* p = strchr(dst, was);
        if (nullptr != p) *p = is;
        return dst;
    }

    static int safe_strlen(const char* s)
    {
        int result = -1;
        if (nullptr != s) result = (int) strlen(s);
        return result;
    }

};

#endif // !defined(_CLASSES_H_)
