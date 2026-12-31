#include "header.h"
//#include "usb_desc.h"

//================================================================
//    888b     d888 8888888 8888888b. 8888888  .d8888b.  
//    8888b   d8888   888   888  "Y88b  888   d88P  Y88b 
//    88888b.d88888   888   888    888  888          888 
//    888Y88888P888   888   888    888  888        .d88P 
//    888 Y888P 888   888   888    888  888    .od888P"  
//    888  Y8P  888   888   888    888  888   d88P"      
//    888   "   888   888   888  .d88P  888   888"       
//    888       888 8888888 8888888P" 8888888 888888888  
// 
#if defined(MIDI2_INTERFACE)
// convert 0-0x7FFF'FFFF to expected range for...
#define SHIFT1(x) ((x)>>24) // ... MIDI 1.0 CC etc
#define SHIFT1BEND(x) ((x)>>17) // ... MIDI 1.0 pitch bend, [N]RPN
#define SHIFT2(x) (((uint32_t)(x))<<1) // ... MIDI 2.0 CC
#define SHIFT2VEL(x) (((uint32_t)(x))>>15) // ...MIDI 2.0 16-bit (velocity)
// from examples/teensy41-midi2/src/teensy41_midi2.cpp
namespace teensy41 {

void Backend::begin(uint16_t jrHeartbeatMs)
{
	dev_.setWriteFn([](const uint32_t *words, size_t count) -> size_t {
		return (size_t)usbMIDI2.write(words, (uint8_t)count);
	});
	dev_.setNowFn([]() -> uint32_t { return millis(); });
	dev_.setMounted(true); // Teensy native USB is always-on once enumerated
	dev_.begin();
	if (jrHeartbeatMs > 0) {
		dev_.enableJRHeartbeat(jrHeartbeatMs);
	}
}

void Backend::task()
{
	dev_.setAltSetting(usbMIDI2.altSetting());
	uint32_t words[4];
	uint8_t  count;
	while (usbMIDI2.read(words, &count)) {
		dev_.feedRx(words, count);
	}
	dev_.task();
}

} // namespace teensy41

static teensy41::Backend backend;
static midi2::Device&    midi2dev{backend.device()};
static midi2::m2ci       ci{midi2dev};

static const uint8_t  kMfrId[3]    = {0x7D, 0x00, 0x00};
static const uint16_t kFamilyId    = 0x0001;
static const uint16_t kModelId     = 0x0001;
static const uint32_t kVersion     = 0x00000400;
static const uint8_t  kProfileGm[5] = {0x7E, 0x00, 0x00, 0x01, 0x00};
static const char     kDeviceInfo[] =
    "{\"manufacturerId\":[125,0,0],\"familyId\":[1,0],\"modelId\":[1,0],\"versionId\":[0,0,4,0],\"manufacturer\":\"MusioTech\","
    "\"family\":\"Teensy\","
    "\"model\":\"FaderMonster\","
    "\"version\":\"0.0\"}";
static const char     kChannelList[] =
    "[{\"title\":\"Main\",\"channel\":1}]";


// Boot MUID entropy: cycle counter + ADC noise (no TRNG on i.MX RT1062).
static uint32_t plat_rng() {
    uint32_t s = micros();
    for (int i = 0; i < 8; ++i) {
        s = (s << 3) ^ analogRead(A0) ^ ARM_DWT_CYCCNT;
    }
    return s;
}

static void MIDI2setup()
{
	backend.begin();
	auto& midi = midi2dev;

	// UMP Stream identity (M2-104-UM Endpoint Discovery). The Teensy cores
	// fork is transport only, so the sketch answers Discovery itself.
	midi2dev.onEndpointDiscovery([&midi](uint8_t filter) {
		if (filter & 0x01)
			midi2dev.sendEndpointInfo(/*umpVerMajor*/1, /*umpVerMinor*/1,
			                      /*staticFb*/true, /*numFb*/1,
			                      /*midi2*/true, /*midi1*/true,
			                      /*rxJr*/false, /*txJr*/true);
		if (filter & 0x02) midi2dev.sendDeviceIdentity(kMfrId, kFamilyId, kModelId, kVersion);
		if (filter & 0x04) midi2dev.sendEndpointNameUpdate("Teensy41");
		if (filter & 0x08) midi2dev.sendProductInstanceIdUpdate("Teensy41-showcase-0001");
		if (filter & 0x10) midi2dev.sendStreamConfigNotify(/*protocol*/0x02);
	});
	midi2dev.onFbDiscovery([&midi](uint8_t fbNum, uint8_t filter) {
		uint8_t target = (fbNum == 0xFF) ? 0 : fbNum;
		if (target != 0) return;
		if (filter & 0x01)
			midi2dev.sendFbInfo(/*active*/true, /*fbNum*/0,
			                /*direction*/3 /*Bidirectional*/,
			                /*uiHint*/3   /*Bidirectional*/,
			                /*firstGroup*/0, /*numGroups*/1,
			                /*midiCiVer*/2, /*maxSysex8*/1);
		if (filter & 0x02) midi2dev.sendFbNameUpdate(0, "Main");
	});
	midi2dev.onStreamConfigRequest([&midi](uint8_t protocol) {
		midi2dev.sendStreamConfigNotify(protocol);
	});

	// Unsolicited identity at boot for hosts that captured enumeration early.
	midi2dev.sendEndpointInfo(1, 1, true, 1, true, true, false, true);
	midi2dev.sendDeviceIdentity(kMfrId, kFamilyId, kModelId, kVersion);
	midi2dev.sendEndpointNameUpdate("Teensy41");
	midi2dev.sendProductInstanceIdUpdate("Teensy41-showcase-0001");
	midi2dev.sendFbInfo(true, 0, 3, 3, 0, 1, 2, 1);
	midi2dev.sendFbNameUpdate(0, "Main");

	// MIDI-CI: identity + profile + 2 properties
	ci.setRngFn(plat_rng);
	ci.begin(kMfrId, kFamilyId, kModelId, kVersion);
	ci.addProfile(kProfileGm);
	ci.addPropertyStatic("DeviceInfo",  kDeviceInfo);
	ci.addPropertyStatic("ChannelList", kChannelList);
	ci.setPropertySubscribable("ChannelList", true);
	ci.addPropertyStatic("ProgramList", "[{\"title\":\"Default\",\"bankPC\":[0,0,0]}]");

	// Back the advertised Process Inquiry category with a MIDI report.
	ci.setMidiReport(0x01, 0x00000000FFFFFFFFull,
	                 0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull);
}


#else

#define SHIFT1(x) (x)
#define SHIFT2(x) (x)

// Some dummy objects which do nothing, so we can 
// simplify the code below.
static DummyBackend backend;
static DummyMIDI2 midi2dev;
static void MIDI2setup(void) {}

#endif // defined(MIDI2_INTERFACE)

//================================================================
// We add some extra serial buffer space to avoid stalling this
// high-priority task waiting for free space.
MIDI_CREATE_INSTANCE(HardwareSerialIMXRT, MIDI_SERIAL, SerialMIDI);
DMAMEM static uint8_t MIDIbuffer[MIDI_EXTRA_BUFFER];
void MIDIbegin(void)
{
    SerialMIDI.begin();
    MIDI_SERIAL.addMemoryForWrite(MIDIbuffer, MIDI_EXTRA_BUFFER);
    pinMode(NOT_MIDI_RX,arduino::INPUT); // restore Rx to normal operation

    MIDI2setup();
}

//================================================================
/* static */ int MIDItask::lastValues[(int) CTL_COUNT];
//================================================================
//                                                                                 
//                                                                                 
//    88888b.d88b.   .d88b.  .d8888b  .d8888b   8888b.   .d88b.   .d88b.  .d8888b  
//    888 "888 "88b d8P  Y8b 88K      88K          "88b d88P"88b d8P  Y8b 88K      
//    888  888  888 88888888 "Y8888b. "Y8888b. .d888888 888  888 88888888 "Y8888b. 
//    888  888  888 Y8b.          X88      X88 888  888 Y88b 888 Y8b.          X88 
//    888  888  888  "Y8888   88888P'  88888P' "Y888888  "Y88888  "Y8888   88888P' 
//                                                           888                   
//                                                      Y8b d88P                   
//
// At the time of writing the MIDI 2.0 library uses 0-based channel numbers,
// contrary to all the other ones which are 1-based (at the API, then subtract
// 1 inside the library).
//
// Sigh...
//
void MIDItask::sendControlChange(int ccNum, int toSend, int MIDIch) 
{ 
    SerialMIDI.sendControlChange(ccNum, SHIFT1(toSend), MIDIch);
    midi2dev.sendCC(MIDI2_GROUP, MIDIch-1, ccNum, SHIFT2(toSend)); 
#if defined(MIDI_INTERFACE)
    usbMIDI.sendControlChange(ccNum, SHIFT1(toSend), MIDIch); 
#endif // defined(MIDI_INTERFACE)
//Serial.printf("[%lu] CC,%d,%d,%d\n", millis(), ccNum, toSend, MIDI_SERIAL.availableForWrite());
}

void MIDItask::sendProgramChange(int toSend, int MIDIch)
{
    SerialMIDI.sendProgramChange(SHIFT1(toSend), MIDIch);
    midi2dev.sendProgram(MIDI2_GROUP, MIDIch-1, SHIFT1(toSend)); // program # is still 7-bit
#if defined(MIDI_INTERFACE)
    usbMIDI.sendProgramChange(SHIFT1(toSend), MIDIch);
#endif // defined(MIDI_INTERFACE)
}

void MIDItask::sendAfterTouch(int toSend, int MIDIch)
{
    SerialMIDI.sendAfterTouch(SHIFT1(toSend), MIDIch);
    midi2dev.sendChannelPressure(MIDI2_GROUP, MIDIch-1, SHIFT2(toSend)); // 7.4.10: AfterTouch -> Channel Pressure
#if defined(MIDI_INTERFACE)
    usbMIDI.sendAfterTouch(SHIFT1(toSend), MIDIch);
#endif // defined(MIDI_INTERFACE)
}

void MIDItask::sendNoteOn(int noteNum, int velocity, int MIDIch)
{
    SerialMIDI.sendNoteOn(noteNum, SHIFT1(velocity), MIDIch);
    midi2dev.sendNoteOn(MIDI2_GROUP, MIDIch-1, noteNum, SHIFT2VEL(velocity)); // 7.4.2: note number still 7-bit, 16-bit velocity
#if defined(MIDI_INTERFACE)
    usbMIDI.sendNoteOn(noteNum, SHIFT1(velocity), MIDIch);
#endif // defined(MIDI_INTERFACE)
}

void MIDItask::sendNoteOff(int noteNum, int velocity, int MIDIch)
{
    SerialMIDI.sendNoteOff(noteNum, SHIFT1(velocity), MIDIch);
    midi2dev.sendNoteOff(MIDI2_GROUP, MIDIch-1, noteNum, SHIFT2VEL(velocity));
#if defined(MIDI_INTERFACE)
    usbMIDI.sendNoteOff(noteNum, SHIFT1(velocity), MIDIch);
#endif // defined(MIDI_INTERFACE)
}

void MIDItask::sendPitchBend(int toSend, int MIDIch)
{
    SerialMIDI.sendPitchBend(SHIFT1BEND(toSend), MIDIch);
    midi2dev.sendPitchBend(MIDI2_GROUP, MIDIch-1, SHIFT2(toSend)); // toSend in range ±8191
#if defined(MIDI_INTERFACE)
    usbMIDI.sendPitchBend(SHIFT1BEND(toSend), MIDIch); // toSend in range ±8191
#endif // defined(MIDI_INTERFACE)
}

void MIDItask::sendActiveSensing(void)
{
    SerialMIDI.sendActiveSensing();
    midi2dev.sendActiveSensing(MIDI2_GROUP);
#if defined(MIDI_INTERFACE)
    usbMIDI.sendActiveSensing();
#endif // defined(MIDI_INTERFACE)
}

//================================================================
//
//             888    d8b 888          
//             888    Y8P 888          
//             888        888          
//    888  888 888888 888 888 .d8888b  
//    888  888 888    888 888 88K      
//    888  888 888    888 888 "Y8888b. 
//    Y88b 888 Y88b.  888 888      X88 
//     "Y88888  "Y888 888 888  88888P' 
//
static elapsedMillis em;
int& MIDItask::lastSent(MIDI_e control, int strip)
{
    int* pResult = lastValues;

    switch (control)
    {
        case CTL_POT:    pResult = lastValues + (strip * NUM_STRIP_CONTROLS + 0); break;
        case CTL_FADER:  pResult = lastValues + (strip * NUM_STRIP_CONTROLS + 1); break;
        case CTL_BUTTON: pResult = lastValues + (strip * NUM_STRIP_CONTROLS + 2); break;
        default:
            pResult = lastValues + (int) control; 
            break;
    }
    return *pResult;
}


MIDIcontrolSetting& MIDItask::findSettings(MIDI_e control, int strip, FaderMonsterSettings& settings /* FaderMonsterSettings */)
{
    MIDIcontrolSetting* ctlSetting{&settings.stripsConfig.controls[0].pot};
    switch (control)
    {
        default: break;

        // miscellaneous controls
        case CTL_PEDAL:     ctlSetting = &settings.miscControls.pedal;     break;
        case CTL_SMARTKNOB: ctlSetting = &settings.miscControls.smartknob; break;
        case CTL_SCREEN_X:  ctlSetting = &settings.miscControls.touchX;    break;
        case CTL_SCREEN_Y:  ctlSetting = &settings.miscControls.touchY;    break;
            
        // strip controls
        case CTL_POT:    ctlSetting = &settings.stripsConfig.controls[strip].pot;    break;
        case CTL_FADER:  ctlSetting = &settings.stripsConfig.controls[strip].fader;  break;
        case CTL_BUTTON: ctlSetting = &settings.stripsConfig.controls[strip].button; break;
    }

    return *ctlSetting;
}


/**
 * This is for MIDI 1.0
 */
int MIDItask::toInt(MIDIcontrolSetting& ctl, float value)
{
    // map full control range to desired output range
    int result = (value + 1.0f)/2.0f
               *(ctl.maxVal - ctl.minVal+0.99f) 
               + ctl.minVal;

    switch (ctl.controlType)
    {
        default:
        // fundamentally 0-127
        case MIDIcontrolType::CC:
        case MIDIcontrolType::PC:
        case MIDIcontrolType::AT:
        case MIDIcontrolType::NOTE:
            if (ctl.minVal < 0) // using -64 to +63 range? Guessing a bit here...
                result += 64; 
            result = constrain(result, 0, 127);
            break;

        case MIDIcontrolType::RPN:
        case MIDIcontrolType::NRPN:
        case MIDIcontrolType::BEND:
            if (ctl.minVal < 0) // using -8192 to +8191 range? Guessing a bit here...
                result += 8192; 
            result = constrain(result, 0, 16383);
            break;
    }

    return result;
}

/**
 * This is for MIDI 2.0
 * We convert to a positive 32-bit integer, which can shift up one for
 * MIDI 2.0 or down 24 for MIDI 1.0
 * \return value in range 0-0x7FFF'FFFF
 */
int MIDItask::toInt32(MIDIcontrolSetting& ctl, float value)
{
    int minVal = ctl.minVal, maxVal = ctl.maxVal;

    // here we re-interpret MIDI 1.0 limits as 
    // MIDI 2.0 ones: cater for 7- and 14-bit values
    if (maxVal < 128) // range is MIDI 1.0: 0x7F
    {
        // should scale 7 -> 32 bit, really
        minVal *= 0x0100'0000;
        maxVal *= 0x0100'0000;
    }
    else if (maxVal < 8192) // MIDI 1.0 bend range: 0x1FFF
    {
        // should scale 14 -> 32 bit, really
        minVal *= 0x0004'0000;
        maxVal *= 0x0004'0000;
    }
    // map full control range to desired output range
    int result = (value + 1.0f)/2.0f
               *(maxVal - minVal+0.99f) 
               + minVal;

    switch (ctl.controlType)
    {
        case MIDIcontrolType::PC:
            result &= 0x7F00'0000; // Program Change is only 7-bit
        default:
        case MIDIcontrolType::CC:
        case MIDIcontrolType::AT:
        case MIDIcontrolType::NOTE:
            //if (ctl.minVal < 0) // using -64 to +63 range? Guessing a bit here...
            //    result += 64; 
            result = constrain(result, 0, 0x7FFF'FFFF);
            break;

        case MIDIcontrolType::RPN:
        case MIDIcontrolType::NRPN:
        case MIDIcontrolType::BEND:
            //if (ctl.minVal < 0) // using -8192 to +8191 range? Guessing a bit here...
            //    result += 8192; 
            result = constrain(result, 0, 0x7FFF'FFFF);
            break;
    }

    return result;
}

void MIDItask::setControlType(MIDIcontrolSetting& ctl, MIDIcontrolType t)
{
    ctl.controlType = t;
    switch (t)
    {
        default: // MIDI 1.0 values for now
            ctl.minVal = 0x00;
            ctl.maxVal = 0x7F;
            break;

        case MIDIcontrolType::NRPN:
        case MIDIcontrolType::RPN:
        case MIDIcontrolType::BEND:
            ctl.minVal = -8192;
            ctl.maxVal = +8191;
            break;

    }
}


//================================================================
//
//    888                      888      
//    888                      888      
//    888                      888      
//    888888  8888b.  .d8888b  888  888 
//    888        "88b 88K      888 .88P 
//    888    .d888888 "Y8888b. 888888K  
//    Y88b.  888  888      X88 888 "88b 
//     "Y888 "Y888888  88888P' 888  888 
// 
InterTaskRequest::Result MIDItask::doSendMIDI(MIDImessage& msg, uint32_t reqTime)
{
    MIDIcontrolSetting& ctl = *msg.pSettings;
    char buf[20];
    Textifier t{buf,20};
    int& last = lastSent(msg.control, msg.strip);
    //int toSend = toInt(ctl, msg.value);

if (CTL_FADER == msg.control && 2 == msg.strip && em >= 250) { em=0; Serial.printf("last: %d; send: %d\n", last, msg.toSend); }

    if (last != msg.toSend && superTask.isRunning)
    {
        uint8_t MIDIch = ctl.channel+1; // MIDI library uses 1-based channels

        /* test code
        uint32_t took = micros() - reqTime;
        t.cc(ctl.controlType, ctl.controlNum).toTarget();
        Serial.printf("[%lu]: MIDI: channel %d, cmd = %s, value = %d; took %luus ",
                    micros(),        MIDIch,    buf,      toSend,     took);
        //*/ 
        
        // actual MIDI!
        bool resetSensing = true;
        switch (ctl.controlType)
        {
            default: Serial.print('?'); resetSensing = false; break;

            case MIDIcontrolType::CC:   sendControlChange(ctl.controlNum, msg.toSend, MIDIch); break;
            case MIDIcontrolType::PC:   sendProgramChange(msg.toSend, MIDIch); break;
            case MIDIcontrolType::AT:   sendAfterTouch(msg.toSend, MIDIch); break;
            case MIDIcontrolType::NOTE: 
                if (msg.noteOff)
                    sendNoteOff(ctl.controlNum, msg.toSend, MIDIch);
                else
                    sendNoteOn(ctl.controlNum, msg.toSend, MIDIch); 
                break;
//            case MIDIcontrolType::RPN:
//            case MIDIcontrolType::NRPN:
            case MIDIcontrolType::BEND: sendPitchBend(msg.toSend - 8192, MIDIch); break; // make 0-16383 into signed value
        }
        if (resetSensing)
            sensingTimer = 0;
        
        last = msg.toSend; 
//        Serial.println();                   
    }                    
    //*/
    return InterTaskRequest::Result::done;
}


// Send raw ±1.0 reading: MIDI task will use 
// scene settings to convert appropriately.
// We don't send changes of less than 1 part in 10,000; the MIDI
// task may decimate further depending on whether it's sending
// MIDI 1.0 or MIDI 2.0 messages.
bool MIDItask::sendRaw(float value, MIDIreq& midiReq, int n, MIDI_e ctlSource, bool noteOff /* false */)
{
    bool result = false;
    const float ROUND_TO{10000.0f};

    int newValue = (int) roundf(value * ROUND_TO);
    MIDIcontrolSetting& ctl = findSettings(ctlSource, n);
    int toSend = toInt32(ctl, (float) newValue / ROUND_TO); // convert to 0 - 0x7FFF'FFFF range

    if (fabs((midiReq.lastValue - value) * ROUND_TO) > 1.0f)
    {
        if (midiReq.lastTime >= 1000)
        {
            midiReq.lastTime = 0; // try not to overwhelm Serial (for now)
            midiReq.lastValue = value;
            //           strip, control, settings, value
            MIDImessage msg{n, ctlSource, &ctl,   toSend, noteOff};
            midiTask.sendMIDImessage(midiReq.req, msg);
// if (MIDIreq::idle != midiReq.pendingState) Serial.println("sent");
            midiReq.pendingState = MIDIreq::idle;
            result = true;
        }
        else // TODO: actually send pending reading!
        {
            midiReq.pendingState = MIDIreq::idle == midiReq.pendingState 
                                        ?MIDIreq::newPending
                                        :MIDIreq::isPending;
            midiReq.pendingValue = value;
// Serial.printf("%d %d pending...", (int) ctlSource, n);
        }
    }

    return result;
}

//================================================================
void MIDItask::run(void)
{
    //////////////////////////////////////////////////////////////////////
    // DO NOT initialise the MIDI serial here, as it will change the Rx //
    // pin mode, which we almost certainly don't want to occur          //
    //////////////////////////////////////////////////////////////////////

    while (1)
    {
        requestPayload payload;
        uint32_t reqTime;
        if (pdPASS == reqQueue.getPayload(payload, 10, &reqTime)) // got MIDI message
            doSendMIDI(payload.message, reqTime);

        if (sensingTimer >= senseInterval)
        {
            sensingTimer = 0;
            sendActiveSensing();
        }

        backend.task();
    }
}

// sending MIDI is the most important thing we do!
MIDItask midiTask{"MIDI", 512, nullptr, configMAX_PRIORITIES-1, NUM_POTS*4};