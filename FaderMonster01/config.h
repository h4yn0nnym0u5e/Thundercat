#if !defined(_CONFIG_H_)
#define _CONFIG_H_

// ============== USB strings ============
#undef MANUFACTURER_NAME
#undef MANUFACTURER_NAME_LEN
#undef PRODUCT_NAME
#undef PRODUCT_NAME_LEN

#define MANUFACTURER_NAME 'M','u','s','i','o','T','e','c','h'
#define MANUFACTURER_NAME_LEN 9
#define PRODUCT_NAME 'F','a','d','e','r','M','o','n','s','t','e','r'
#define PRODUCT_NAME_LEN 12

// ============== Pot board ==============
// common reset pin
// #define RST_PIN 6 // on a port expander now

// Pots touch controller
//*
#define TOUCH_WIRE       Wire1
#define TOUCH_WIRE_ASYNC Master1
#define TOUCH_ADDR 0x1C
#define CHANGE_PIN POTS_TOUCH_INT
/*/
// Temporary test for faders touch
#define TOUCH_WIRE FADERS_TOUCH_I2C
#define TOUCH_ADDR 0x1C
#define CHANGE_PIN FADERS_TOUCH_INT
//*/

// ADCs
#define ADC_SPI SPI1
#define ADC_CS  ADCS_COMMON_CS
#define ADC_CLK 15'000'000
#define ADC_CS_HIGH_NS (30+10) // 30ns + 10ns margin
#define CH1_POL -1.0f
#define CH2_POL +1.0f
#define NUM_POTS   8
#define FADER_POL +1.0f
#define NUM_FADERS 8
#define FADER_MIN_V 0.01f
#define FADER_MAX_V 4.00f
#define POT_MAP   {4,2,0,6}
#define FADER_MAP {2,3,4,1,0,7,6,5}
#define POT_READ_INTERVAL_US 1'000

#define NUM_STRIP_CONTROLS 3 // pot / fader / button


// ============== LED rings ==============
#define LEDS_PER_RING 20
#define LED_DRIVE_PIN 20
#define LED_TOP_OFFSET 8

// some basic colours
#define xRED    0xFF0000
#define xORANGE 0xC02000
#define xYELLOW 0xB09000
#define xGREEN  0x00A000 // be a bit conservative here
#define xCYAN   0x0080FF
#define xBLUE   0x0000FF
#define xPURPLE 0x2000C0
#define xPINK   0xC00060
#define xWHITE  0xC0C0C0
#define xGREY   0x101010 // "greyed-out"
#define xBLACK  0x000000

// ============== Scribble board ==============
#define MUX_A     SCRIBBLE_MUX_A
#define MUX_B     SCRIBBLE_MUX_B
#define MUX_C     SCRIBBLE_MUX_C
#define MUX_G     SCRIBBLE_CS

#define TFT_BLK   SCRIBBLE_BL
#define TFT_TYPE  TFT_eSPI

// TFT_RST should be set to -1 in hardware select file, 
// we need a different value
#if defined(TFT_RST)
#if TFT_RST >= 0
#error "TFT_eSPI will try to reset displays!"  
#endif
#undef TFT_RST
#endif // defined(TFT_RST)

// #define TFT_RST    8 // on a port expander now
// #define TFT_DC    10 // in user config file

#define SCRIBBLE_SPI SPI
#define TFT_ROTATION 0

// inherent in using SPI for scribble strip:
// #define TFT_SCK  13
// #define TFT_MISO 12
// #define TFT_MOSI 11

// ============== Main LCD ==============
#define MAIN_TFT_ROTATION 1
// animation sprite canvas size: 320x480 = 307,200 bytes (in PSRAM!)
#define ANIMATION_WIDTH   320
#define ANIMATION_HEIGHT  480

#define TFT_ORANGE2      0xFD00      /* 255, 160,   0 */

#define FONT_3DP FreeSansBold24pt7b
#define FONT_4DP FreeSansBold18pt7b
#define FONT_BUTTON FreeSans9pt7b
#define FMT_3DP "%6.3f"
#define FMT_4DP "%7.4f"

#define xFONT_DP(n) CONCAT(FONT_,n,DP)
#define xFMT_DP(n) CONCAT(FMT_,n,DP)
#define xCHG_DP(n) CONCAT(50.0e,-,n)

#define SCRIBBLE_DP 4
#define FONT_DP xFONT_DP(SCRIBBLE_DP)
#define FMT_DP xFMT_DP(SCRIBBLE_DP)
#define CHGTHR_DP xCHG_DP(SCRIBBLE_DP)

#define DEFAULT_SK_CONFIG SmartKnobConfig::COARSE_WEAK
#define MAIN_UI_STACK_SIZE   5
#define LAZY_FLIP_TIME_MS  500 // time taken to flip UI when touch ends

// -------------- FileSys --------------
// This is in the MainLCD file, because 
// it shares the FlexIOSPI bus
#define MAX_FILES     100  // allow loading up to this many file paths...
#define MAX_FILE_PATH  40  // ...of this length each
// need (4+MAX_FILE_PATH) * MAX_FILES storage; say 4400 bytes

// ============== Port expanders ==============
// expander pin assignments in expanders.h


// inherent in using SPI1 for expanders:
// #define DPEX_SCK  27
// #define DPEX_MISO  1
// #define DPEX_MOSI 26

// List of buttons-with-LED
// Similar but not identical to the one in expanders.h
#define BUTTON_WITH_LED_LIST \
	BUTTON_WITH_LED(REAR_FN, "Rear Fn") \
	BUTTON_WITH_LED(NAV_UP, "Nav Up") \
	BUTTON_WITH_LED(NAV_DN, "Nav Dn") \
	BUTTON_WITH_LED(NAV_OP, "Nav Op") \
	BUTTON_WITH_LED(NAV_XY, "Nav XY") \
	BUTTON_WITH_LED(MAIN_FN, "Main Fn") \
	BUTTON_WITH_LED(KEYSW1, "Key 1") \
	BUTTON_WITH_LED(KEYSW2, "Key 2") \
	BUTTON_WITH_LED(KEYSW3, "Key 3") \
	BUTTON_WITH_LED(KEYSW4, "Key 4") \
	BUTTON_WITH_LED(KEYSW5, "Key 5") \
	BUTTON_WITH_LED(KEYSW6, "Key 6") \
	BUTTON_WITH_LED(KEYSW7, "Key 7") \
	BUTTON_WITH_LED(KEYSW8, "Key 8")

#define BUTTON_LAST_MAIN BWL_MAIN_FN_IDX // this will be defined in basics.h

// ============== Power board control ==============
// mapped using 0R resistors
// signal names from USB+power schematic:
#define TOGGLE_POWER USB_X_1
#define SK_EN        USB_X_2
#define SOFT_POWER   USB_X_4
#define POWER_LED    USB_X_3
#define EN_6V        USB_T_4 // Teensy pin
#define REG_EN       USB_T_3 // Teensy pin

// ============== MIDI ==============
#define MAX_NAME_LENGTH 20
#define MIDI_EXTRA_BUFFER 1024

// ============== SmartKnob ==============
#define SK_CONFIG_STACK_SIZE 5


#endif // !defined(_CONFIG_H_)
