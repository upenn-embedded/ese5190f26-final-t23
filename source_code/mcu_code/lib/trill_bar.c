#include "I2C.h"
#include "trill_bar.h"
#include <util/delay.h>
#include "uart.h"

static uint8_t touching = 0;
static uint16_t start_position = 0;
static uint16_t last_position = 0;

void trill_bar_init(void){
    i2c_init();
    touching = 0;
    
    // Give the sensor some time for startup before the first transmission.
    _delay_ms(100);
    
    // Defaults: centroid mode, scan triggered by I2C reads.
    // Rev C payload starts at offset 4. Later reads all reuse this offset.
    i2c_start(TRILL_BAR_ADDRESS << 1);
    i2c_write(0x04);
    i2c_stop();
    
    // A read returns the previous scan stored in the buffer and triggers the next scan.
    // Read once and discard the first result to initialize,
    (void)trill_bar_read();
    _delay_ms(10);
}

uint16_t trill_bar_read(void){
    uint8_t high, low;
    
    // Rev C stores up to 5 touch points as [position H, position L, size H, size L].
    // Only the first position is needed for a single finger gesture for convenience.
    i2c_start((TRILL_BAR_ADDRESS << 1) | 1);
    high = i2c_read(1);
    low = i2c_read(0);
    i2c_stop();
    
    // Calculate the 16 bit position.
    // 0xFFFF means that this touch is inactive.
    return ((uint16_t)high << 8) | low;
}

#if TRILL_BAR_STRATEGY == 1
// Convert a valid touch position to a region index from 0 to 4.
static uint8_t position_to_region(uint16_t position){
    // Clamp input before subtraction to avoid false data.
    if (position <= TRILL_BAR_REGION_MIN){
        return 0;
    }else if (position >= TRILL_BAR_REGION_MAX){
        return TRILL_BAR_REGION_COUNT - 1;
    }
    
    return (uint32_t)(position - TRILL_BAR_REGION_MIN) * TRILL_BAR_REGION_COUNT
           / (TRILL_BAR_REGION_MAX - TRILL_BAR_REGION_MIN);
}
#endif

int8_t trill_bar_update(void){
    uint16_t position = trill_bar_read();
    int16_t change;
    
    // Current read is a valid touch.
    if (position != TRILL_BAR_NO_TOUCH){
        // Current read is a new touch, save start position.
        if (!touching){
            start_position = position;
            touching = 1;
        }
        // Keep saving current position.
        last_position = position;
        return 0;
    }
    
    // Current read detects no valid touch.
    // If there is no saved touch, keep idling.
    if (!touching){
        return 0;
    }
    
    // There is a saved touch, indicating a new finished gesture.
    // Reset touching so that the signal is emitted only once on release.
    touching = 0;
    
    // Use strategy 0 (distance) or strategy 1 (region).
#if TRILL_BAR_STRATEGY == 0
    // Signed division truncates toward zero: less than one distance unit gives 0.
    change = ((int16_t)last_position - (int16_t)start_position) / TRILL_BAR_STEP;
#elif TRILL_BAR_STRATEGY == 1
    // Only the initial and final regions matter, not the path between them.
    // printf("Start region: %d, last region: %d.\r\n", position_to_region(start_position), position_to_region(last_position));
    change = (int16_t)position_to_region(last_position) - (int16_t)position_to_region(start_position);
#else
#error "TRILL_BAR_STRATEGY must be 0 or 1"
#endif
    
    // Both strategies share direction and output handling.
    change *= TRILL_BAR_DIRECTION;
    if (change > 2){
        return 2;
    }else if (change < -2){
        return -2;
    }

    return (int8_t)change;
}
