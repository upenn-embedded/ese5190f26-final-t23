#ifndef TRILL_BAR_H
#define TRILL_BAR_H

#include <stdint.h>

#define TRILL_BAR_ADDRESS 0x20      // Address of trill bar, currently ADDR0/1 both NC.
#define TRILL_BAR_NO_TOUCH 0xFFFF   // Returns 0xFFFF when trill bar is not touched.

// 0 for distance strategy, 1 for region strategy.
#define TRILL_BAR_STRATEGY 1
// Strategy 0, 800 = 1/4 of the slider range.
// 400 produces a level-1 gesture, while 800 is level-2.
#define TRILL_BAR_STEP 400
// Strategy 1, split the bar into regions.
#define TRILL_BAR_REGION_MIN 800    // Returned position valid minimum.
#define TRILL_BAR_REGION_MAX 3200   // Returned position valid maximum.
#define TRILL_BAR_REGION_COUNT 5

// Set to -1 to reverse the direction of volume change.
#define TRILL_BAR_DIRECTION 1

// Initialize trill bar. Call once before sei().
// No finger should be on the slider during startup.
void trill_bar_init(void);

// Touch position 0 - 3200. TRILL_BAR_NO_TOUCH if no touch is detected.
// Detects one single finger. Other touches / touth sizes are not read.
uint16_t trill_bar_read(void);

// Make sure call interval > 10 ms (hardware process takes 10ms in this setup).
// Return 0 while touching, while idle, or for gesture shorter than one unit.
// Return on release, +1/-1 for one unit, +2/-2 for two or more units.
int8_t trill_bar_update(void);

#endif
