#if !defined(_CONT_POT_H_)
#define _CONT_POT_H_

//! Generic pot status class.
class GenericPot
{
  protected:
    float adcMax,                //!< maximum expected ADC reading (volts)
          ch1Pol;                //!< channel 1 polarity
    float minLimit{-1.0f},       //!< lowest allowed value for current position
          maxLimit{+1.0f};       //!< highest allowed value for current position
    float raw,                   //!< position in range -1.0 to 1.0 
          current{0.0f};         //!< current value
    float minChange{0.000002f},  //!< minimum reported change
          smooth{0.1f};          //!< smoothing factor for de-jittering
    bool limitsApplied{false};   //!< true to apply limits to current value
    bool changed{false};         //!< true if value change is greater than minChange
    bool forceCurrent{false};    //!< force reading to currently set value

  public:
    GenericPot(float _adcMax, float _ch1Pol)
      : adcMax{_adcMax}, ch1Pol{_ch1Pol}
      {}

    bool available(void) { bool result = changed; changed = false; return result; }

    //! \return physical position: ±1.0
    float     getRaw(void) { return raw; }  

    //! \return logical position (scaled / accelerated / limited / de-jittered)
    float getCurrent(void) { return current; } 

    //! [re]set logical position
    void  setCurrent(float c) //!< new position
      { current = c; forceCurrent = true; } 

    //! set limits of logical position
    void setLimits(float l, float h) { minLimit = l; maxLimit = h; } 

    //! limit new value
    float applyLimits(float newVal, float t3);
    
    //! optionally apply limits to logical position
    void applyLimits(bool b) { limitsApplied = true; }

    //! set minimum change that will show a new reading
    float setMinChange(float m) 
    { 
      float result = minChange; 
      if (m > 0.0f)
      {
        minChange = m;
      }
      return result;
    }

    //! reading-to-reading smoothing
    void setSmooth(float s) { smooth = s; }
    
    bool debug{false};   //!< set true to enable serial debug output (development only!)

};

//! Continuous pot status class.
// Each pot has two ADC channels in quadrature. Readings are 
// scaled and converted into a convenient range, typically
// ±1.0. 
class ContinuousPot : public GenericPot
{
    float ch2Pol,   //!< channel 2 polarity
          deadZone; //!< width of "dead zone" at the end of a channel's travel
    float rate;     //!< rate of change 

          // change "feel" of pot
    float scale,          //!< scale up fundamental ±1.0 position to give greater range
          accelThreshold, //!< threshold at which acceleration starts
          accelFactor,    //!< factor to accelerate by
          smooth;         //!< eliminate jitter
    int accelDisable;     //!< true to disable acceleration
    elapsedMicros updateInterval; //!< interval since last update (microseconds)
  public:
    ContinuousPot(float _adcMax, float _ch1Pol, float _ch2Pol, float _deadZone)
      : GenericPot{_adcMax, _ch1Pol}, 
        ch2Pol{_ch2Pol}, deadZone{_deadZone},
        rate{0.0f},
        scale{1.0f}, accelThreshold{0.0f}, accelFactor{0.0f}, 
        accelDisable{5}, updateInterval{0}
      {}

    //! convert dual ADC readings to ±1.0f range
    float dualToSingle(float a1,  //!< channel 1 reading
                       float a2); //!< channel 2 reading

    //! Apply acceleration to pot continuous reading
    float applyAccelerationAndScale(float);

    //! update from new ADC readings
    float update(float a1,  //!< channel 1 reading
                 float a2); //!< channel 2 reading

    //! \return rate of change: turns/sec
    float    getRate(void) { return rate; }

    //! scale physical to logical position
    void setScale(float s) //!< scale factor
      { scale = s; } 

    //! accelerate changes if turned quickly
    void setAccel(float thr, //!< threshold: turn rate below this is not accelerated
                  float fac) //!< factor: amount to accelerate by
      { accelThreshold = thr; accelFactor = fac; }

};

//! Fader pot status class.
// Readings are scaled and converted into a convenient
// range, typically ±1.0. 
class FaderPot : public GenericPot
{
    float adcMin;
  public:
    FaderPot(float _adcMin, float _adcMax, float _ch1Pol)
      : GenericPot{_adcMax, _ch1Pol}, adcMin{_adcMin}
      {}

    //! update from new ADC readings
    float update(float a1);  //!< channel 1 reading
};

#endif // !defined(_CONT_POT_H_)
