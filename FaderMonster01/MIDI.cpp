#include "header.h"
//#include "usb_desc.h"

[[maybe_unused]] static void setDriveStrength(void)
{
	const struct digital_pin_bitband_and_config_table_struct *p;
    uint8_t pin = MIDI_TX;

	if (pin >= CORE_NUM_DIGITAL) return;
	p = digital_pin_to_info_PGM + pin;

    Serial.printf("MIDI output pad was: %08X\n", *(p->pad));
    *(p->pad) = IOMUXC_PAD_DSE(7); // high drive, low speed and slew rate
    Serial.printf("MIDI output pad is: %08X\n", *(p->pad));
}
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
}

//================================================================
/* static */ int MIDItask::lastValues[(int) CTL_COUNT];
//================================================================

void MIDItask::sendControlChange(int ccNum, int toSend, int MIDIch) 
{ 
    SerialMIDI.sendControlChange(ccNum, toSend, MIDIch);
#if defined(MIDI_INTERFACE)
    usbMIDI.sendControlChange(ccNum, toSend, MIDIch); 
#endif // defined(MIDI_INTERFACE)
//Serial.printf("[%lu] CC,%d,%d,%d\n", millis(), ccNum, toSend, MIDI_SERIAL.availableForWrite());
}

void MIDItask::sendProgramChange(int toSend, int MIDIch)
{
    SerialMIDI.sendProgramChange(toSend, MIDIch);
#if defined(MIDI_INTERFACE)
    usbMIDI.sendProgramChange(toSend, MIDIch);
#endif // defined(MIDI_INTERFACE)
}

void MIDItask::sendAfterTouch(int toSend, int MIDIch)
{
    SerialMIDI.sendAfterTouch(toSend, MIDIch);
#if defined(MIDI_INTERFACE)
    usbMIDI.sendAfterTouch(toSend, MIDIch);
#endif // defined(MIDI_INTERFACE)
}

void MIDItask::sendNoteOn(int noteNum, int velocity, int MIDIch)
{
    SerialMIDI.sendNoteOn(noteNum, velocity, MIDIch);
#if defined(MIDI_INTERFACE)
    usbMIDI.sendNoteOn(noteNum, velocity, MIDIch);
#endif // defined(MIDI_INTERFACE)
}

void MIDItask::sendNoteOff(int noteNum, int velocity, int MIDIch)
{
    SerialMIDI.sendNoteOff(noteNum, velocity, MIDIch);
#if defined(MIDI_INTERFACE)
    usbMIDI.sendNoteOff(noteNum, velocity, MIDIch);
#endif // defined(MIDI_INTERFACE)
}

void MIDItask::sendPitchBend(int toSend, int MIDIch)
{
    SerialMIDI.sendPitchBend(toSend, MIDIch);
#if defined(MIDI_INTERFACE)
    usbMIDI.sendPitchBend(toSend, MIDIch); // toSend in range ±8191
#endif // defined(MIDI_INTERFACE)
}

void MIDItask::sendActiveSensing(void)
{
    SerialMIDI.sendActiveSensing();
#if defined(MIDI_INTERFACE)
    usbMIDI.sendActiveSensing();
#endif // defined(MIDI_INTERFACE)
}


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


InterTaskRequest::Result MIDItask::doSendMIDI(MIDImessage& msg, uint32_t reqTime)
{
    MIDIcontrolSetting& ctl = *msg.pSettings;
    char buf[20];
    Textifier t{buf,20};
    int& last = lastSent(msg.control, msg.strip);
    //int toSend = toInt(ctl, msg.value);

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
    int toSend = toInt(ctl, (float) newValue / ROUND_TO);

    if (midiReq.lastValue != toSend)
    {
        if (midiReq.lastTime >= 1000)
        {
            midiReq.lastTime = 0; // try not to overwhelm Serial (for now)
            midiReq.lastValue = toSend;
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
    }
}

// sending MIDI is the most important thing we do!
MIDItask midiTask{"MIDI", 512, nullptr, configMAX_PRIORITIES-1, NUM_POTS*4};