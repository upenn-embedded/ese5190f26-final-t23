#define F_CPU 16000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include <string.h>
#include "uart.h"
#include "ST7735.h"
#include "LCD_GFX.h"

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

// Buttons, all active low
#define TAB_PIN PORTC2
#define UP2 PORTC3
#define UP1 PORTC4
#define DN2 PORTC5
#define DN1 PORTD7

// 1 tick is one timer 3 overflow, which is 1.024 ms
#define BUTTON_TICK 20

// Color change speed
#define COLOR_TICK 20
#define COLOR_STEP_TICK 20
#define COLOR_TOT_TICK 120

#define INFO_MAX_L 64

// Info index
// Format: "00083,00215,1,045,Title (20 char)"
// current time, total time, playback state, volume, title
#define TIME_START 0
#define TIME_END 4
#define TOT_TIME_START 6
#define TOT_TIME_END 10
#define STATE_INDEX 12
#define VOL_START 14
#define VOL_END 16
#define TITLE_START 18

// LCD layout 160 x 128
#define STATE_Y 16
#define TITLE_Y 48
#define BAR_Y 88
#define BAR_X0 6
#define BAR_X1 153
// Half width of the position box
#define BOX_HALF 3
// "Vol:100%" = 8 char = 64 pixels, put volume at the right end
#define VOL_X (LCD_WIDTH - 64)

// LCD colors
#define BG_COLOR BLACK
#define TEXT_COLOR WHITE
#define BOX_COLOR CYAN


// Tap control, piezo on PC0 (ADC0)
// 1 tap PM / RM, 2 taps NT, 3 taps PT
// ADC value above this = tap
#define THRESHOLD 30
// Ignore the signal for 60 ticks after a tap
#define PROTECTION_TICK 160
// No new tap for 600 ticks means the gesture done
#define GESTURE_TICK 800

// Tap on / off at the bottom
#define TAP_Y 112


// Declare variables
// Button flags
volatile uint8_t up2_flag = 0;
volatile uint8_t up1_flag = 0;
volatile uint8_t dn2_flag = 0;
volatile uint8_t dn1_flag = 0;
volatile uint8_t tap_flag = 0;


// Color counters
volatile uint8_t color_ticks = 0;
volatile uint8_t rgb_tick = COLOR_TOT_TICK;

// Last pin values, used to find which button is pressed
volatile uint8_t last_pinc = 0xFF;
volatile uint8_t last_pind = 0xFF;

// Counters for port C and port D buttons
// Prevent button bouncing or input too rapid
volatile uint8_t c_ticks = BUTTON_TICK;
volatile uint8_t d_ticks = BUTTON_TICK;

// UART receive, one line from the PC ends with '\n'
volatile char info_buf[INFO_MAX_L];      
volatile uint8_t info_index = 0;
volatile uint8_t info_drop = 0;        
volatile char info[INFO_MAX_L];        
volatile uint8_t info_ready = 0;   

// For tap control
volatile uint8_t tap_on = 1;
// number of tap in this gesture
volatile uint8_t tap_count = 0;
// number of ticks to ignor input
volatile uint8_t protection = PROTECTION_TICK;
// Ticks since the last tap
volatile uint16_t no_input = 0;
// Number of taps when gesture complete
volatile uint8_t tap_gesture = 0;



void button_init(void){
    // Set PC2 ~ PC5 as input and enable pull up resistor
    DDRC &= ~((1 << DDC2) | (1 << DDC3) | (1 << DDC4) | (1 << DDC5));
    PORTC |= (1 << PORTC2) | (1 << PORTC3) | (1 << PORTC4) | (1 << PORTC5);

    // Set PD7 as input and enable pull up resistor
    DDRD &= ~(1 << DDD7);
    PORTD |= (1 << PORTD7);

    // Enable interrupt on PC2 ~ PC5 
    PCMSK1 |= (1 << PCINT10) | (1 << PCINT11) | (1 << PCINT12) | (1 << PCINT13);
    // Enable interrupt on group 1
    PCICR |= (1 << PCIE1);

    // Enable interrupt on PD7 (PCINT23)
    PCMSK2 |= (1 << PCINT23);
    // Enable interrupt on group 2
    PCICR |= (1 << PCIE2);

    // Save the starting pin values
    last_pinc = PINC;
    last_pind = PIND;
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
    // Set PD5 as output, and init at low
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

void flash_start(void){
    // Reset the 20 ms counter, so the first step is a full 20 ms
    rgb_tick = 0;

    color_ticks = 0;
    rgb_on();
}

void color_change(uint8_t tick){
    uint16_t light_intensity;
    int red, green, blue;

    uint8_t state = tick / COLOR_TICK;

    // Find how long times in one color
    // Range from 0 to 19
    // Close to 255 mapping (MAX 20 * 12 = 240)
    uint8_t step = (tick %  COLOR_TICK) * 12;

    // light intensity adjustment
    // dark -> bright -> dark
    if (tick < (COLOR_TOT_TICK / 2)){
        // 0 ~ 236
        light_intensity = tick * 4;
    } else{
        // 240 ~ 4
        light_intensity = (COLOR_TOT_TICK - tick) * 4;
    }

    // Slow light intensity in the early stage and end stage
    // Looks better in presentation
    light_intensity = (light_intensity * light_intensity) / 240;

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


    if (state == 0){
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

    // Set the duty
    // Change top for Timer 1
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
    // Button counter
    // Prevent bouncing and rapid input
    if (c_ticks < BUTTON_TICK){
        c_ticks++;
    }
    if (d_ticks < BUTTON_TICK){
        d_ticks++;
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

    // color state change for every 20 ms
    color_ticks++;

    if (color_ticks == COLOR_STEP_TICK){
        color_ticks = 0;

        if (rgb_tick < COLOR_TOT_TICK){
            color_change(rgb_tick);
            rgb_tick++;

            // color change finished, turn off the LED
            if (rgb_tick == COLOR_TOT_TICK){
                rgb_off();
            }
        }
    }
}

ISR(PCINT1_vect){
    uint8_t current_pin = PINC;

    // Pins that went from high to low 
    // will mark as 1
    uint8_t falling = last_pinc & ~current_pin;
    last_pinc = current_pin;

    // Only raise the flag if there was no edge in the last 20 ms
    if (c_ticks >= BUTTON_TICK){
        if (falling & (1 << TAB_PIN)){
            tap_flag = 1;
        }
        if (falling & (1 << UP2)){
            up2_flag = 1;
        }
        if (falling & (1 << UP1)){
            up1_flag = 1;
        }
        if (falling & (1 << DN2)){
            dn2_flag = 1;
        }
    }

    // Any edge will restart the counter
    c_ticks = 0;
}

ISR(PCINT2_vect){
    uint8_t current_pin = PIND;

    // PD7 went from high to low 
    uint8_t falling = last_pind & ~current_pin;
    last_pind = current_pin;

    // Only raise the flag if there was no edge in the last 20 ms
    if (d_ticks >= BUTTON_TICK){
        if (falling & (1 << DN1)){
            dn1_flag = 1;
        }
    }

    // Any edge will restarts the counter
    d_ticks = 0;
}

// Uart interrupt for receieve song info
ISR(USART0_RX_vect){
    int i;
    char c = UDR0;

    if (c == '\n'){
        // End of line, take the info out of the buffer
        // Only if it was not too long 
        // and previous info is taken
        if (info_drop == 0 && info_ready == 0){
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
        // Save the char
        // leave 1 index for '\0'
        info_buf[info_index] = c;
        info_index++;
    }else{
        // info is too long
        // discard the current info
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
    char vol_str[9];
    uint8_t box_x;

    time = get_number(info, TIME_START, TIME_END);
    tot_time = get_number(info, TOT_TIME_START, TOT_TIME_END);
    volume = get_number(info, VOL_START, VOL_END);

    // Playback state on the left
    if (info[STATE_INDEX] == '1'){
        LCD_drawString(0, STATE_Y, "Playing", TEXT_COLOR, BG_COLOR);
    }else if (info[STATE_INDEX] == '2'){
        LCD_drawString(0, STATE_Y, "Paused ", TEXT_COLOR, BG_COLOR);
    }else{
        LCD_drawString(0, STATE_Y, "Stopped", TEXT_COLOR, BG_COLOR);
    }

    // Volume on the right, 45 -> "Vol: 45%"
    sprintf(vol_str, "Vol:%3d%%", volume);
    LCD_drawString(VOL_X, STATE_Y, vol_str, TEXT_COLOR, BG_COLOR);

    // Song title, PC sends 20 char
    // one full line on the screen
    LCD_drawString(0, TITLE_Y, info + TITLE_START, TEXT_COLOR, BG_COLOR);

    // Box position = start of bar + bar length * (time / total time)
    // PC sends total time 0 when no music, keep the box at the start
    if (tot_time > 0){
        box_x = BAR_X0 + (time * (BAR_X1 - BAR_X0)) / tot_time;
    }else{
        box_x = BAR_X0;
    }

    // Erase the old bar and box
    LCD_drawBlock(0, BAR_Y - BOX_HALF, LCD_WIDTH - 1, BAR_Y + BOX_HALF, BG_COLOR);

    // Progress bar
    LCD_drawLine(BAR_X0, BAR_Y, BAR_X1, BAR_Y, TEXT_COLOR);

    // Current position, a small box centered on the bar
    LCD_drawBlock(box_x - BOX_HALF, BAR_Y - BOX_HALF, box_x + BOX_HALF, BAR_Y + BOX_HALF, BOX_COLOR);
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
    if (tap_on){
        LCD_drawString(0, TAP_Y, "Tap: On ", TEXT_COLOR, BG_COLOR);
    }else{
        LCD_drawString(0, TAP_Y, "Tap: Off", TEXT_COLOR, BG_COLOR);
    }
}


void Initialize(void){
    uart_init();
    uart_rx_interrupt_init();
    button_init();
    red_init();
    green_init();
    blue_init();
    lcd_init();
    LCD_setScreen(BG_COLOR);
    adc_init();
    draw_tap();
    sei();
}

int main(void){
    // PC2 toggle: 1 -> send PM, 0 -> send RM
    uint8_t send_pm = 1;

    Initialize();

    while (1){
        if (tap_gesture >= 1){
            if (tap_gesture == 1){
                if (send_pm){
                    printf("PM\n");
                }else{
                    printf("RM\n");
                }

                send_pm = !send_pm;
            }else if (tap_gesture == 2){
                printf("NT\n");
            }else if (tap_gesture == 3){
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

        if (up2_flag){
            up2_flag = 0;
            printf("+2\n");
        }

        if (up1_flag){
            up1_flag = 0;
            printf("+1\n");
        }

        if (dn2_flag){
            dn2_flag = 0;
            printf("-2\n");
        }

        if (dn1_flag){
            dn1_flag = 0;
            printf("-1\n");
        }

        // A full line from the PC is ready
        if (info_ready){

            // ACK means the PC got the command
            // start to flash
            if (info[0] == ACK){
                flash_start();
            }else{
                // Otherwise it is the song info
                draw_info((char *)info);
            }

            // flag for ready to receive the next info
            info_ready = 0;
        }
    }

    return 0;
}
