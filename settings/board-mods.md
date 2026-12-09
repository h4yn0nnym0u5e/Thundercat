# Development modifications #
## Main PCB v 1.12 ##
 - I: R56 -> 9k1; reduce spurious +6V_PGOOD LED illumination 
 - II: I + R18 / R51 / R54 / R55 / R17 / R50 / R81 -> 33R (or 36R or 39R) - speed up SPI edges; scribble now OK at 60MHz; main display OK on FlexIOSPI at 60MHz; MRAM OK (usually...)
 - III: drive R56 (now 9k1) from Teensy pin 24 (USB_T_3)

## Power switch ##
First batch incorrectly wired 

## Teensy 4.1 ##
Add PSRAM

## LED Ring v2.18c R1 ##
Check cable - power / DIN need swapping

## Scribble strip v1.06 ##
Check cable - top / bottom rows need swapping

## Main LCD v1.02 ##
Check cable - wiring reversed
- I: Change R10 / R11 to 2k2

## Pot board v1.03 ##
- I: Add 15pF series caps to touch lines

## Nav board v1.01 ##
Check cable - wiring reversed


# Notes #
The M-Audio EX-P _must_ have its trim dialled right down, but 
the switch position doesn't appear to matter (?).

Gain byte of 55 seems roughly optimal.

