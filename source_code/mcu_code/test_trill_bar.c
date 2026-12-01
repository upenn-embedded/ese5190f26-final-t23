#include "I2C.h"
#include "trill_bar.h"
#include "uart.h"
#include <util/delay.h>

// 0: print a volume command once after each valid slide is released.
// 1: print touch positions, for checking wiring and slider direction.
#define TEST_POSITION 0

int main(void){
    uart_init();
    printf("\r\nTrill Bar standalone test.\r\n");
    printf("Keep the slider untouched during startup.\r\n");
    trill_bar_init();

#if TEST_POSITION
    uint8_t touching = 0;
    uint8_t print_ticks = 0;
    printf("Position mode: touch, slide, then release.\r\n");
    
    while (1){
        uint16_t position = trill_bar_read();
        
        if (position != TRILL_BAR_NO_TOUCH){
            // Print immediately on touch, then about every 100 ms.
            // Limit printing so UART traffic does not fill every poll.
            if (!touching || ++print_ticks >= 10){
                printf("Position: %u\r\n", (unsigned int)position);
                print_ticks = 0;
            }
            touching = 1;
        }else if (touching){
            printf("Released\r\n");
            touching = 0;
            print_ticks = 0;
        }
        _delay_ms(10);
    }
#else
    printf("Gesture mode: slide, then release to print.\r\n");
    printf("STEP=%d, DIRECTION=%d\r\n", TRILL_BAR_STEP, TRILL_BAR_DIRECTION);
    
    while (1){
        int8_t slide = trill_bar_update();
        if (slide == 2){
            printf("+2: volume +10%%\r\n");
        }else if (slide == 1){
            printf("+1: volume +5%%\r\n");
        }else if (slide == -2){
            printf("-2: volume -10%%\r\n");
        }else if (slide == -1){
            printf("-1: volume -5%%\r\n");
        }
        _delay_ms(10);
    }
#endif
}
