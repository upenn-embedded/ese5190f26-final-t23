#define F_CPU 16000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include <string.h>
#include "uart.h"
#include "ST7735.h"
#include "LCD_GFX.h"
#include "trill_bar.h"

#define ACK 0x06

/*
RGB pins:
R PD5 software PWM by Timer 1
G PD3 OC2B Timer 2
B PD2 OC3B Timer 3
*/
#define R PORTD5
#define G PORTD3
#define B PORTD2

// Button, active low, used for disabling taps
// Volume uses Trill Bar on PC4/PC5 (SDA/SCL), with no volume buttons
#define TAB_PIN PORTC2

// 1 tick is one timer 3 overflow, which is 1.024 ms
#define BUTTON_TICK 20

// Reuse Timer3, one slider update every 15 ticks
#define SLIDER_TICK 15

// Color change speed
#define COLOR_TICK 20
#define COLOR_STEP_TICK 20
#define COLOR_TOT_TICK 120

// RGB effect after the PC returns ACK, depends on the command
// Rainbow: next / previous song and resume, the full color wheel (about 2.5 s)
// Blue: volume change, one short blue breath (about 0.6 s)
// Red: pause, fade in to red (about 0.5 s), then stays red while paused
#define FLASH_RAINBOW 0
#define FLASH_BLUE 1
#define FLASH_RED 2
// Length of the blue effect in color steps, must be even
#define BLUE_TOT_TICK 30
// Length of the red fade in
#define RED_TOT_TICK 25
// Red PWM while paused, the same as the end of the red fade in
// 240 * 240 / 255 = 225 -> duty 225 * 100 / 240 = 93 % -> 255 * 93 / 100 = 237
#define RED_HOLD 237

#define INFO_MAX_L 64

// Info index
// Format: "00083,00215,1,045,Title (20 char),1432"
// current time, total time, playback state, volume, title, clock (HHMM)
#define TIME_START 0
#define TIME_END 4
#define TOT_TIME_START 6
#define TOT_TIME_END 10
#define STATE_INDEX 12
#define VOL_START 14
#define VOL_END 16
#define TITLE_START 18
#define TITLE_L 20
// Title ends at 37, ',' at 38, clock at 39 ~ 42
#define CLOCK_START 39

// Shown when the PC sends nothing for a while, state '3' = offline
// Title is 20 char, centered like the PC does: 3 spaces + "Not connected" + 4 spaces
// Clock "----" -> "--:--"
#define OFFLINE_INFO "00000,00000,3,000,   Not connected    ,----"
// No line from the PC for 3000 ticks (about 3 s) means offline
#define OFFLINE_TICK 3000

/*
LCD layout 160 x 128
Our LCD_drawString (lib/LCD_GFX.c) moves CHAR_W = 8 pixels per char (5 glyph + 3 empty)
LCD_drawChar only draws a char when x < 153, so 20 char * 8 = 160 fits only from x = 0

y 8   ~ 15   clock (left), state icon + state (right)
y 23         line
y 45  ~ 52   song title, centered
y 66  ~ 70   progress bar
y 77  ~ 84   current time (left), total time (right)
y 94         line
y 102 ~ 115  volume segments (left), tap badge (right)
*/
// Pixels per char in LCD_drawString, the lib uses x_pos + 8
#define CHAR_W 8
// Left and right edge of the drawing, 4 pixels from each side
#define LEFT_X 4
#define RIGHT_X 155
// A n char string drawn at x, last glyph pixel is x + (n - 1) * CHAR_W + 4
// So a n char string that ends at RIGHT_X starts at RIGHT_X - ((n - 1) * CHAR_W + 4)

// Top row: clock on the left, state (7 char) on the right
#define TOP_Y 8
#define STATE_X (RIGHT_X - (6 * CHAR_W + 4))
// 7 x 7 state icon, 4 pixels on the left of the state text
#define ICON_X (STATE_X - 11)

// Lines
#define LINE1_Y 23
#define LINE2_Y 94

// Title, 20 char, centered on the screen: (160 - 20 * 8) / 2 = 0
#define TITLE_X ((LCD_WIDTH - TITLE_L * CHAR_W) / 2)
#define TITLE_Y 45

// Progress bar, 5 pixels thick, from LEFT_X to RIGHT_X
#define BAR_Y0 66
#define BAR_Y1 70

// Time text under the bar, both are 7 char
#define TIME_Y 77
#define TIME_L 7
#define TOT_TIME_X (RIGHT_X - (6 * CHAR_W + 4))

// Volume: "VOL" + 10 segments + number (3 char)
// Each segment is 3 pixels wide with 1 pixel gap, 10 segments = 40 pixels
#define VOL_Y 105
#define VOL_SEG_X0 (LEFT_X + 3 * CHAR_W + 2)
#define VOL_SEG_W 3
#define VOL_SEG_STEP 4
#define VOL_SEG_N 10
#define VOL_NUM_X (VOL_SEG_X0 + VOL_SEG_N * VOL_SEG_STEP + 4)

// LCD colors
// Text is white, a function that is on is yellow, off is gray
#define BG_COLOR BLACK      // black (0, 0, 0)
#define TEXT_COLOR WHITE    // white (255, 255, 255)
#define ON_COLOR 0xFE40      // yellow (255, 200, 0)
#define OFF_COLOR 0x6B6D     // gray (110, 110, 110)

// Tap control, piezo on PC0 (ADC0)
// 1 tap PM / RM, 2 taps NT, 3 taps PT
// ADC value above this = tap
#define THRESHOLD 50
// Ignore the signal for 160 ticks after a tap
#define PROTECTION_TICK 160
// No new tap for 800 ticks means the gesture done
#define GESTURE_TICK 800

// Tap on / off badge at the bottom right
// "TAP OFF" is 7 char = 6 * 8 + 5 = 53 pixels, 2 pixels on each side
#define TAP_X0 (RIGHT_X - (6 * CHAR_W + 4) - 2)
#define TAP_X1 RIGHT_X
#define TAP_Y0 102
#define TAP_Y1 115
#define TAP_TEXT_X (TAP_X0 + 2)
#define TAP_TEXT_Y VOL_Y


// Declare variables
// Tap flag, set by the PC2 interrupt, processed by the main loop
volatile uint8_t tap_flag = 0;

// Timer3 schedules reads, the main loop owns I2C and gesture state
// A pending flag discards missed reads instead of queuing
volatile uint8_t slider_flag = 0;
volatile uint8_t slider_ticks = 0;

// Color counters
volatile uint8_t color_ticks = 0;
volatile uint8_t rgb_tick = COLOR_TOT_TICK;
// Which effect is running and how many color steps it has
volatile uint8_t rgb_mode = FLASH_RAINBOW;
volatile uint8_t rgb_total = COLOR_TOT_TICK;
// 1 = music is paused, the LED stays red when no effect is running
volatile uint8_t hold_red = 0;
// RGB effect for the next ACK, set by the main loop before a command is sent
// Read by the UART ISR when the ACK arrives
volatile uint8_t flash_mode = FLASH_RAINBOW;

// Previous port C input, used to detect falling edge on PC2
volatile uint8_t last_pinc = 0xFF;
// Debounce counter for PC2 button
volatile uint8_t c_ticks = BUTTON_TICK;

// UART receive, one line from the PC ends with '\n'
volatile char info_buf[INFO_MAX_L];
volatile uint8_t info_index = 0;
volatile uint8_t info_drop = 0;
volatile char info[INFO_MAX_L];
volatile uint8_t info_ready = 0;

// For tap control
volatile uint8_t tap_on = 1;
// number of taps in this gesture
volatile uint8_t tap_count = 0;
// number of ticks to ignore input
volatile uint8_t protection = PROTECTION_TICK;
// Ticks since the last tap
volatile uint16_t no_input = 0;
// Number of taps when gesture complete
volatile uint8_t tap_gesture = 0;

// PC connection
// Ticks since the last line from the PC, start as offline
volatile uint16_t pc_ticks = OFFLINE_TICK;
// Set once when pc_ticks reaches OFFLINE_TICK
volatile uint8_t offline_flag = 0;

// LCD, only used in the main loop
// Last drawn state, the icon is only redrawn when the state changes
char last_state = 0;


void button_init(void){
    // Set PC2 as input and enable internal pull-up resistor, active-low
    DDRC &= ~(1 << DDC2);
    PORTC |= (1 << PORTC2);
    
    // Enable interrupt on PC2 
    PCMSK1 |= (1 << PCINT10);
    // Enable interrupt on group 1
    PCICR |= (1 << PCIE1);
    
    // Save the initial input level before enabling global interrupts
    last_pinc = PINC;
}

void uart_rx_interrupt_init(void){
    // Enable uart receive complete interrupt
    UCSR0B |= (1 << RXCIE0);
}

void red_init(void){
    // Set PD5 as output, and init at low
    DDRD |= (1 << DDD5);
    PORTD &= ~(1 << R);
    
    // Set Timer 1 to 8 bit Fast PWM (Mode 5)
    // The PWM here is for the overflow and compare interrupts
    // Red LED will be turned on/off in ISR as COM1A/B are both occupied
    TCCR1A |= (1 << WGM10);
    TCCR1A &= ~(1 << WGM11);
    TCCR1B |= (1 << WGM12);
    TCCR1B &= ~(1 << WGM13);
    
    // Reset counter
    TCNT1 = 0;
    
    // frequency = 16 MHz / (64 * 256) = 977 Hz
    // Set Timer1 divided by 64
    TCCR1B |= (1 << CS10);
    TCCR1B |= (1 << CS11);
    TCCR1B &= ~(1 << CS12);
}

void green_init(void){
    // Set PD3 as output, and init at low
    DDRD |= (1 << DDD3);
    PORTD &= ~(1 << G);
    
    // Set Timer 2 to (Mode 3) Fast PWM
    TCCR2A |= (1 << WGM20);
    TCCR2A |= (1 << WGM21);
    TCCR2B &= ~(1 << WGM22);
    
    // Reset counter
    TCNT2 = 0;
    
    // frequency = 16 MHz / (64 * 256) = 977 Hz
    // Set Timer2 divided by 64
    TCCR2B &= ~(1 << CS20);
    TCCR2B &= ~(1 << CS21);
    TCCR2B |= (1 << CS22);
}

void blue_init(void){
    // Set PD2 as output
    DDRD |= (1 << DDD2);
    // Set Timer3 and Timer4 modulator to "AND"
    // Turn blue LED off at init
    PORTD &= ~(1 << B);
    
    // Set Timer3 to 8-bit Fast PWM (Mode 5)
    TCCR3A |= (1 << WGM30);
    TCCR3A &= ~(1 << WGM31);
    TCCR3B |= (1 << WGM32);
    TCCR3B &= ~(1 << WGM33);
    
    // Reset counter
    TCNT3 = 0;
    
    // Enable Timer3 overflow interrupt
    // Overflow time is 1.024 ms which is our tick
    TIMSK3 |= (1 << TOIE3);
    
    // frequency = 16 MHz / (64 * 256) = 977 Hz
    // Start Timer3 divided by 64
    TCCR3B |= (1 << CS30);
    TCCR3B |= (1 << CS31);
    TCCR3B &= ~(1 << CS32);
}

void rgb_on(void){
    // Red: enable Timer1 overflow and compare A interrupts
    TIMSK1 |= (1 << TOIE1) | (1 << OCIE1A);
    
    // Green: connect non-inverting PWM to PD3
    TCCR2A |= (1 << COM2B1);
    
    // Blue: PD2 is shared by OC3B and OC4B through a modulator
    TCCR3A |= (1 << COM3B1);
    PORTD |= (1 << B);
}

void rgb_off(void){
    // Red: disable Timer1 overflow and compare A interrupts
    TIMSK1 &= ~((1 << TOIE1) | (1 << OCIE1A));
    // Turn off red led
    PORTD &= ~(1 << R);
    
    // Green: disconnect PWM
    TCCR2A &= ~(1 << COM2B1);
    
    // Blue: disconnect PWM first
    TCCR3A &= ~(1 << COM3B1);
    PORTD &= ~(1 << B);
}

// Solid red while paused, green and blue off
void red_hold(void){
    rgb_off();
    OCR1A = RED_HOLD;
    TIMSK1 |= (1 << TOIE1) | (1 << OCIE1A);
}

// Light after an effect ends: red if paused, otherwise off
void rgb_idle(void){
    if (hold_red){
        red_hold();
    }else{
        rgb_off();
    }
}

// Only called from the UART ISR, interrupts are already off there,
// so the timer 3 ISR can not see a half changed effect
void flash_start(uint8_t mode){
    // Stop the old effect first, another color may still be on
    rgb_off();
    OCR1A = 0;
    OCR2B = 0;
    OCR3B = 0;

    rgb_mode = mode;

    // Reset the step counter, so the first color step is 20 ticks
    rgb_tick = 0;
    color_ticks = 0;

    // Only responsible for turning on RGB
    if (mode == FLASH_BLUE){
        // Blue only
        rgb_total = BLUE_TOT_TICK;
        TCCR3A |= (1 << COM3B1);
        PORTD |= (1 << B);
    }else if (mode == FLASH_RED){
        // Red only
        rgb_total = RED_TOT_TICK;
        TIMSK1 |= (1 << TOIE1) | (1 << OCIE1A);
        // Keep red after the fade in, the next song info corrects it
        // if the music did not really pause
        hold_red = 1;
    }else{
        rgb_total = COLOR_TOT_TICK;
        rgb_on();
    }
}

void color_change(uint8_t tick){
    // Actual breathing LED effect and turning off, done in timer ISR
    uint16_t light_intensity;
    int red, green, blue;
    
    uint8_t state = tick / COLOR_TICK;
    
    // States within in one color segment, ranges from 0 to 19
    // Close to 255 mapping (MAX 19 * 14 = 266, clipped to 255)
    uint16_t step = (tick %  COLOR_TICK) * 13;
    if (step > 255){
        step = 255;
    }
    
    // light intensity adjustment
    // dark -> bright -> dark, 0 ~ 240 ~ 0 for every effect length
    // Rainbow (120 steps): tick * 4, the same as before
    uint8_t half = rgb_total / 2;
    if (rgb_mode == FLASH_RED){
        // Red: fade in only, ends at 240, then red_hold() keeps it on
        light_intensity = ((tick + 1) * 240) / rgb_total;
    }else if (tick < half){
        light_intensity = (tick * 240) / half;
    } else{
        light_intensity = ((rgb_total - tick) * 240) / half;
    }
    
    // Slow light intensity in the early stage and end stage
    // Looks better in presentation
    light_intensity = (light_intensity * light_intensity) / 255;
    
    /*
    Color wheel: red -> yellow -> green -> cyan -> blue -> purple -> red
        yellow = red + green
        cyan   = green + blue
        purple = red + blue
    
    State   start -> end      R           G           B
    0       red -> yellow     255         0 -> 255    0
    1       yellow -> green   255 -> 0    255         0
    2       green -> cyan     0           255         0 -> 255
    3       cyan -> blue      0           255 -> 0    255
    4       blue -> purple    0 -> 255    0           255
    5       purple -> red     255         0           255 -> 0
    */
    
    if (rgb_mode == FLASH_BLUE){
        // One color only, no color wheel
        red = 0;
        green = 0;
        blue = 255;
    }else if (rgb_mode == FLASH_RED){
        red = 255;
        green = 0;
        blue = 0;
    }else if (state == 0){
        // red -> yellow
        red = 255;
        green = step;
        blue = 0;
    }else if (state == 1){
        // yellow -> green
        red = 255 - step;
        green = 255;
        blue = 0;
    }else if (state == 2){
        // green -> cyan
        red = 0;
        green = 255;
        blue = step;
    }else if (state == 3){
        // cyan -> blue
        red = 0;
        green = 255 - step;
        blue = 255;
    }else if (state == 4){
        // blue -> purple
        red = step;
        green = 0;
        blue = 255;
    }else{
        // purple -> red
        red = 255;
        green = 0;
        blue = 255 - step;
    }
    
    // Calculate duty precentage * 100
    uint8_t duty = (light_intensity * 100) / (240);
    
    // Set PWM compare values. Timer1 Mode 5 keeps TOP fixed at 255;
    // OCR1A controls the red software-PWM turn-off point, not TOP.
    OCR1A = (red * duty)/ 100;
    OCR2B = (green * duty) / 100;
    OCR3B = (blue * duty) / 100; 
}

// Timer 1 overflow interrupt
ISR(TIMER1_OVF_vect){
    // Start of PWM period, turn red on
    if (OCR1A > 0){
        PORTD |= (1 << R);
    }
}

ISR(TIMER1_COMPA_vect){
    // Reach OCR1A, turn red off
    PORTD &= ~(1 << R);
}

ISR(TIMER3_OVF_vect){
    // Slider counter, tells main loop to update slider
    slider_ticks++;
    if (slider_ticks >= SLIDER_TICK){
        slider_ticks = 0;
        slider_flag = 1;
    }
    
    // Button counter
    // Prevent bouncing and rapid input
    if (c_ticks < BUTTON_TICK){
        c_ticks++;
    }
    
    if (tap_on){
        if (protection < PROTECTION_TICK){
            protection++;
        }else if (ADC > THRESHOLD){
            // Record new tap
            tap_count++;
            protection = 0;
            no_input = 0;
        }
        
        if (tap_count > 0){
            no_input++;
            
            if (no_input >= GESTURE_TICK){
                tap_gesture = tap_count;
                tap_count = 0;
                no_input = 0;
            }
        }
    }else{
        // Tap control off
        tap_count = 0;
        protection = PROTECTION_TICK;
        no_input = 0;
    }
    
    // PC connection timeout
    // pc_ticks is reset to 0 in the UART ISR when a line arrives
    if (pc_ticks < OFFLINE_TICK){
        pc_ticks++;
        
        if (pc_ticks == OFFLINE_TICK){
            offline_flag = 1;
        }
    }
    
    // color state change every 20 ticks
    color_ticks++;
    
    if (color_ticks == COLOR_STEP_TICK){
        color_ticks = 0;
        
        if (rgb_tick < rgb_total){
            color_change(rgb_tick);
            rgb_tick++;

            // color change finished, red if paused, otherwise turn off the LED
            if (rgb_tick == rgb_total){
                rgb_idle();
            }
        }
    }
}

ISR(PCINT1_vect){
    
    // Set the flag after at least 20 ticks
    if (c_ticks >= BUTTON_TICK){
            tap_flag = 1;
    }
    
    // Any edge will restart the counter
    c_ticks = 0;
}

// Uart interrupt for receieving ACK and song info
ISR(USART0_RX_vect){
    int i;
    char c = UDR0;
    
    if (c == '\n'){
        // Any full line (info or ACK) means the PC is still connected
        pc_ticks = 0;

        if (info_index > 0 && info_buf[0] == ACK){
            // ACK: start the RGB effect right here, not in the main loop
            // The main loop may still be drawing the last song info (about 50 ms),
            // an ACK waiting for it would be dropped or late
            flash_start(flash_mode);
        }else if (info_drop == 0 && info_ready == 0){
            // End of line, take the info out of the buffer
            // Only if it was not too long and previous info is taken
            for (i = 0; i < info_index; i++){
                info[i] = info_buf[i];
            }
            
            // Flag the info is ready
            info[info_index] = '\0';
            info_ready = 1;
        }
        
        // reset the current index and drop flag
        info_index = 0;
        info_drop = 0;
    }else if (info_index < INFO_MAX_L - 1){
        // Save the char, leave 1 index for '\0'
        info_buf[info_index] = c;
        info_index++;
    }else{
        // info is too long, discard the current info
        info_drop = 1;
    }
}


// Read a number from info
uint32_t get_number(char info[INFO_MAX_L], uint8_t start, uint8_t end){
    uint32_t number = 0;
    uint8_t i;
    
    for (i = start; i <= end; i++){
        // ASCII to binary
        number = number * 10 + (info[i] - '0');
    }
    
    return number;
}

void draw_info(char info[INFO_MAX_L]){
    uint32_t time, tot_time;
    uint8_t volume;
    char clock_str[6];
    char title_str[TITLE_L + 1];
    char time_str[12];
    char vol_str[4];
    uint8_t bar_x, seg_x, lit;
    uint8_t i;
    
    time = get_number(info, TIME_START, TIME_END);
    tot_time = get_number(info, TOT_TIME_START, TOT_TIME_END);
    volume = get_number(info, VOL_START, VOL_END);
    
    // ----- Clock, top left -----
    // PC sends "1432", add ':' in the middle -> "14:32"
    // Offline sends "----" -> "--:--"
    // If the line has no clock (no ',' before it), show "--:--"
    if (info[CLOCK_START - 1] == ','){
        clock_str[0] = info[CLOCK_START];
        clock_str[1] = info[CLOCK_START + 1];
        clock_str[2] = ':';
        clock_str[3] = info[CLOCK_START + 2];
        clock_str[4] = info[CLOCK_START + 3];
    }else{
        clock_str[0] = '-';
        clock_str[1] = '-';
        clock_str[2] = ':';
        clock_str[3] = '-';
        clock_str[4] = '-';
    }
    clock_str[5] = '\0';
    LCD_drawString(LEFT_X, TOP_Y, clock_str, TEXT_COLOR, BG_COLOR);
    
    // ----- Playback state, top right -----
    // Icon only redrawn when the state changes, so it doesn't flicker
    if (info[STATE_INDEX] != last_state){
        last_state = info[STATE_INDEX];
        
        // Erase the old 7 x 7 icon
        LCD_drawBlock(ICON_X, TOP_Y, ICON_X + 6, TOP_Y + 6, BG_COLOR);
        
        if (last_state == '1'){
            // Play: triangle pointing right, made of 7 vertical lines
            // The line gets 1 pixel shorter at top and bottom every 2 columns
            for (i = 0; i <= 6; i++){
                LCD_drawLine(ICON_X + i, TOP_Y + i / 2, ICON_X + i, TOP_Y + 6 - i / 2, ON_COLOR);
            }
        }else if (last_state == '2'){
            // Pause: two bars, 2 x 7 each
            LCD_drawBlock(ICON_X + 1, TOP_Y, ICON_X + 2, TOP_Y + 6, OFF_COLOR);
            LCD_drawBlock(ICON_X + 4, TOP_Y, ICON_X + 5, TOP_Y + 6, OFF_COLOR);
        }else if (last_state == '0'){
            // Stop: 5 x 5 square
            LCD_drawBlock(ICON_X + 1, TOP_Y + 1, ICON_X + 5, TOP_Y + 5, OFF_COLOR);
        }
        // Offline: no icon
    }
    
    // All 7 char, so the new text covers the old one
    if (info[STATE_INDEX] == '1'){
        LCD_drawString(STATE_X, TOP_Y, "PLAYING", ON_COLOR, BG_COLOR);
    }else if (info[STATE_INDEX] == '2'){
        LCD_drawString(STATE_X, TOP_Y, "PAUSED ", OFF_COLOR, BG_COLOR);
    }else if (info[STATE_INDEX] == '0'){
        LCD_drawString(STATE_X, TOP_Y, "STOPPED", OFF_COLOR, BG_COLOR);
    }else{
        LCD_drawString(STATE_X, TOP_Y, "OFFLINE", OFF_COLOR, BG_COLOR);
    }
    
    // ----- Song title -----
    // PC already centered it with spaces, always 20 char
    // Copy only the 20 char, so ",1432" after it is not drawn
    // Stop at '\0' in case the line is shorter, fill the rest with spaces
    for (i = 0; i < TITLE_L; i++){
        if (info[TITLE_START + i] == '\0'){
            break;
        }
        title_str[i] = info[TITLE_START + i];
    }
    for (; i < TITLE_L; i++){
        title_str[i] = ' ';
    }
    title_str[TITLE_L] = '\0';
    LCD_drawString(TITLE_X, TITLE_Y, title_str, TEXT_COLOR, BG_COLOR);
    
    // ----- Progress bar -----
    // Played part in yellow, the rest in gray
    // drawBlock draws nothing when x0 > x1, so no flicker and no erase needed
    if (tot_time > 0 && time > 0){
        // End of the yellow part = LEFT_X + bar length * (time / total time)
        bar_x = LEFT_X + (time * (RIGHT_X - LEFT_X)) / tot_time;
        LCD_drawBlock(LEFT_X, BAR_Y0, bar_x, BAR_Y1, ON_COLOR);
        LCD_drawBlock(bar_x + 1, BAR_Y0, RIGHT_X, BAR_Y1, OFF_COLOR);
    }else{
        LCD_drawBlock(LEFT_X, BAR_Y0, RIGHT_X, BAR_Y1, OFF_COLOR);
    }
    
    // ----- Time -----
    // 83 s -> "1:23", then spaces at the end to make it 7 char
    // so a longer old string is always covered
    sprintf(time_str, "%u:%02u", (unsigned int)(time / 60), (unsigned int)(time % 60));
    for (i = strlen(time_str); i < TIME_L; i++){
        time_str[i] = ' ';
    }
    time_str[TIME_L] = '\0';
    LCD_drawString(LEFT_X, TIME_Y, time_str, TEXT_COLOR, BG_COLOR);
    
    // Total time, 7 char with spaces in front, so it lines up on the right
    sprintf(time_str, "%4u:%02u", (unsigned int)(tot_time / 60), (unsigned int)(tot_time % 60));
    LCD_drawString(TOT_TIME_X, TIME_Y, time_str, TEXT_COLOR, BG_COLOR);
    
    // ----- Volume -----
    // 10 segments, each one is 10 %, round to the nearest: 35 -> 4
    lit = (volume + 5) / 10;
    for (i = 0; i < VOL_SEG_N; i++){
        seg_x = VOL_SEG_X0 + i * VOL_SEG_STEP;
        
        if (i < lit){
            LCD_drawBlock(seg_x, VOL_Y, seg_x + VOL_SEG_W - 1, VOL_Y + 7, ON_COLOR);
        }else{
            LCD_drawBlock(seg_x, VOL_Y, seg_x + VOL_SEG_W - 1, VOL_Y + 7, OFF_COLOR);
        }
    }
    
    // Number on the left, spaces at the end: 5 -> "5  "
    sprintf(vol_str, "%-3u", volume);
    LCD_drawString(VOL_NUM_X, VOL_Y, vol_str, TEXT_COLOR, BG_COLOR);
}

void adc_init(void){
    // Setup for ADC (10-bit = 0-1023)
    // Clear power reduction bit for ADC
    PRR0 &= ~(1 << PRADC);
    // Select Vref = 1.1 V
    ADMUX |= (1 << REFS0);
    ADMUX |= (1 << REFS1);
    
    // Set the ADC clock div by 128
    // 16 MHz / 128 = 125 kHz
    ADCSRA |= (1 << ADPS0);
    ADCSRA |= (1 << ADPS1);
    ADCSRA |= (1 << ADPS2);
    
    // Select channel ADC0 (pin PC0)
    ADMUX &= ~(1 << MUX0);
    ADMUX &= ~(1 << MUX1);
    ADMUX &= ~(1 << MUX2);
    ADMUX &= ~(1 << MUX3);
    
    // Enable Auto triggering
    ADCSRA |= (1 << ADATE);
    
    // Free running mode
    ADCSRB &= ~(1 << ADTS0);
    ADCSRB &= ~(1 << ADTS1);
    ADCSRB &= ~(1 << ADTS2);
    
    // Disable digital input buffer on ADC pin
    DIDR0 |= (1 << ADC0D);
    
    // Enable ADC
    ADCSRA |= (1 << ADEN);
    
    // Start conversion
    ADCSRA |= (1 << ADSC);
}

void draw_tap(void){
    // Yellow badge with black text when on, gray badge with white text when off
    if (tap_on){
        LCD_drawBlock(TAP_X0, TAP_Y0, TAP_X1, TAP_Y1, ON_COLOR);
        LCD_drawString(TAP_TEXT_X, TAP_TEXT_Y, "TAP ON ", BG_COLOR, ON_COLOR);
    }else{
        LCD_drawBlock(TAP_X0, TAP_Y0, TAP_X1, TAP_Y1, OFF_COLOR);
        LCD_drawString(TAP_TEXT_X, TAP_TEXT_Y, "TAP OFF", TEXT_COLOR, OFF_COLOR);
    }
}

void draw_layout(void){
    // Draw the parts that never change, only once at start
    LCD_setScreen(BG_COLOR);
    
    // Two lines, under the top row and above the bottom row
    LCD_drawLine(LEFT_X, LINE1_Y, RIGHT_X, LINE1_Y, OFF_COLOR);
    LCD_drawLine(LEFT_X, LINE2_Y, RIGHT_X, LINE2_Y, OFF_COLOR);
    
    // Volume label
    LCD_drawString(LEFT_X, VOL_Y, "VOL", TEXT_COLOR, BG_COLOR);
    
    // Offline screen before the PC sends anything
    draw_info(OFFLINE_INFO);
    draw_tap();
}

// Called after the LCD shows a new state
// Paused ('2') -> keep the LED red, anything else -> off
void update_hold_red(void){
    uint8_t paused = (last_state == '2');

    if (paused == hold_red){
        return;
    }

    // The timer 3 ISR also uses these, change them all at once
    cli();
    hold_red = paused;
    // No effect running: change the light now
    // Otherwise the ISR does it when the effect ends
    if (rgb_tick >= rgb_total){
        rgb_idle();
    }
    sei();
}

void Initialize(void){
    uart_init();
    uart_rx_interrupt_init();
    button_init();
    trill_bar_init();
    red_init();
    green_init();
    blue_init();
    lcd_init();
    draw_layout();
    adc_init();
    sei();
}


int main(void){
    Initialize();

    // flash_mode is set before each command is sent,
    // so it is ready when the ACK comes back to the UART ISR
    while (1){
        if (tap_gesture >= 1){
            if (tap_gesture == 1){
                // The LCD state comes from the PC, so we know what 1 tap does
                // Playing now -> PM (pause music), red
                // Paused or stopped -> RM (resume music), rainbow
                if (last_state == '1'){
                    flash_mode = FLASH_RED;
                    printf("PM\n");
                }else{
                    flash_mode = FLASH_RAINBOW;
                    printf("RM\n");
                }
            }else if (tap_gesture == 2){
                flash_mode = FLASH_RAINBOW;
                printf("NT\n");
            }else if (tap_gesture == 3){
                flash_mode = FLASH_RAINBOW;
                printf("PT\n");
            }
            
            tap_gesture = 0;
        }
        
        // PC2 button, turn tap control on / off
        if (tap_flag){
            tap_flag = 0;
            tap_on = !tap_on;
            draw_tap();
        }
        
        // Poll independently of tap_on, so disabling taps keeps volume active
        // The ISR only sets a flag, I2C runs here with interrupts enabled
        if (slider_flag){
            slider_flag = 0;
            
            // update() returns 0, then +/-1 or +/-2 once on release
            // A long slide is capped with +/-2, and without an earlier +/-1
            int8_t volume_change = trill_bar_update();
            if (volume_change){
                // Only print result here
                // LCD volume comes from PC status, RGB starts only on ACK
                flash_mode = FLASH_BLUE;
                printf("%+d\n", volume_change);
            }
        }
        
        // No line from the PC for 3 s, show the offline screen
        if (offline_flag){
            offline_flag = 0;
            draw_info(OFFLINE_INFO);
            update_hold_red();
        }
        
        // A full song info line from the PC is ready
        // (ACK lines never get here, the UART ISR handles them)
        if (info_ready){
            draw_info((char *)info);
            update_hold_red();

            // flag for ready to receive the next info
            info_ready = 0;
        }
    }
    
    return 0;
}