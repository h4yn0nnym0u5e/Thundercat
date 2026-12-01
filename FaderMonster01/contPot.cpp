/*
  Analog Input

  Two channels, continuous pot.
  Fundamentally scaled to a "raw" range of ±1.0
  Raw value processed to "current" range with 
  [optional] user-set limits, scaling and acceleration
*/
#include "header.h"
#include "contPot.h"

extern char dbgBuffer[];
extern bool dbgWritten;
static int offset;
//#define DBG(x) if (debug) { Serial.printf(#x ": %.34f; ", x); }

//#define DBG(x) if (debug) { Serial.printf(" %.4f ", x); }
//#define NL if (debug) { Serial.println(); Serial.flush(); }
#define TS(x) if (debug) { offset += sprintf(dbgBuffer+offset, "[%lu]: ", millis()); }
#define DBG(x) if (debug) { offset += sprintf(dbgBuffer+offset, " %.6f ", x); }
#define NL if (debug) { offset += sprintf(dbgBuffer+offset, "\n"); dbgWritten = true; offset = 0; }

FLASHMEM
float ContinuousPot::dualToSingle(float a1, float a2)
{
TS(x);
  // map ADC range to ±1.0
  a1 = map(a1, 0.0f, adcMax,ch1Pol,-ch1Pol);
  a2 = map(a2, 0.0f, adcMax,ch2Pol,-ch2Pol);
//DBG(a1); DBG(a2); 

  // map readings to angle in range ±1.0:
  float t1 = (a2>0.0f?(a1 - 1.0f):(1.0f - a1))*0.5f;
  float t2 = (a1<0.0f?(a2 - 2.0f):(0.0f - a2))*0.5f;
  if (t2 < -1.0) t2 += 2.0f;
//DBG(t1); DBG(t2); 
//NL;


  // map out pot dead zones:
  float weight = 1.0f + deadZone - fabs(a1*(1.0f + 2.0f * deadZone));
  if (weight < 0.0f) weight = 0.0f;
  if (weight > 1.0f) weight = 1.0f;
  float t3 = t1 * weight + t2 * (1.0f - weight);
//DBG(weight); DBG(t3);

  return t3;
}

FLASHMEM
float ContinuousPot::applyAccelerationAndScale(float t3)
{
  // decouple absolute position from output value:
  float delta = t3 - raw; // change since last update
  if (delta < -1.8f) delta += 2.0f; // jumped clockwise...
  if (delta >  1.8f) delta -= 2.0f; // ...or anticlockwise
  rate = delta * 500000.0 / updateInterval; // rate of change
DBG(delta);

  // accelerate fast moves:
  float accel = fabs(rate) - accelThreshold;
  if (0 == accelDisable && accelFactor > 0.0f && accel > 0.0f)
    delta *= 1.0f + accel * accel * accelFactor;
DBG(delta);
  
  if (accelDisable > 0)
    accelDisable--;
    
  // apply accelerated and scaled change:
  float newVal = current + delta * scale;
  updateInterval = 0;

  return newVal;
}


FLASHMEM
float GenericPot::applyLimits(float newVal, float t3)
{
DBG(newVal);  
  newVal = newVal * smooth + current * (1.0f - smooth);
DBG(newVal - current);
  float oldVal = current; // used to check if we've changed the value
  bool limited = false;
  // deal with floating point inaccuracies tending to cause drift:
  if (fabs(newVal - current) > minChange)
  {
DBG(current);

    // limit output as requested (soft stops):
    if (limitsApplied)
    {
      if (newVal > maxLimit) { limited = true; newVal = maxLimit; }
      if (newVal < minLimit) { limited = true; newVal = minLimit; }
    }

    current = newVal; // one point of update - safe for RTOS
  }

  if (forceCurrent)
  {
    forceCurrent = false;
    changed = true;
    current = oldVal;
    raw = t3;
  }
  else
    changed = current != oldVal;

  // stash values ready for next update:
  if (current != oldVal || limited)
    raw = t3; // only if user-facing value was changed - deal with super-slow rotation

NL;  
  return current;  
}


FLASHMEM
float ContinuousPot::update(float a1, float a2)
{
  float t3 = dualToSingle(a1, a2); // convert two readings to a single new position
  float newVal = applyAccelerationAndScale(t3); // accelerate (comparing to old position), and scale

  return applyLimits(newVal, t3); // limit overall result to allowed range and return
}


FLASHMEM
float FaderPot::update(float a1)
{
  // map ADC range to ±1.0
  float newVal = map(a1, adcMin,adcMax, -ch1Pol,ch1Pol);

  return applyLimits(newVal,a1);
}