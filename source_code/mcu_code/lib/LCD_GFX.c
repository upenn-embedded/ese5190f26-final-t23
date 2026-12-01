/*
 * LCD_GFX.c
 *
 * Created: 9/20/2021 6:54:25 PM
 *  Author: You
 */ 

#include "LCD_GFX.h"
#include "ST7735.h"

/******************************************************************************
* Local Functions
******************************************************************************/

static void LCD_drawValidPixel(int16_t x, int16_t y, uint16_t color) {
    // Check whether pixel coordinates are valid before drawing.
    if (x >= 0 && x < LCD_WIDTH && y >= 0 && y < LCD_HEIGHT) {
        LCD_drawPixel((uint8_t)x, (uint8_t)y, color);
    }
}

/******************************************************************************
* Global Functions
******************************************************************************/

/**************************************************************************//**
* @fn           uint16_t rgb565(uint8_t red, uint8_t green, uint8_t blue)
* @brief        Convert RGB888 value to RGB565 16-bit color data.
* @note
*****************************************************************************/
uint16_t rgb565(uint8_t red, uint8_t green, uint8_t blue) {
    return ((((31*(red+4))/255)<<11) | (((63*(green+2))/255)<<5) | ((31*(blue+4))/255));
}

/**************************************************************************//**
* @fn           void LCD_drawPixel(uint8_t x, uint8_t y, uint16_t color)
* @brief        Draw a single pixel of 16-bit rgb565 color to the x & y coordinate.
* @note
*****************************************************************************/
void LCD_drawPixel(uint8_t x, uint8_t y, uint16_t color) {
    LCD_setAddr(x, y, x, y);
    SPI_ControllerTx_16bit(color);
}

/**************************************************************************//**
* @fn           void LCD_drawChar(uint8_t x, uint8_t y, uint16_t character, uint16_t fColor, uint16_t bColor)
* @brief        Draw a character starting at the point with foreground and background colors.
* @note         Each character is sized 5*8, but might need a 1 pixel margin when drawing strings.
*****************************************************************************/
void LCD_drawChar(uint8_t x, uint8_t y, uint16_t character, uint16_t fColor, uint16_t bColor) {
    // Map invalid ASCII to '?' before checking the table.
    if (character < 0x20 || character > 0x7F) character = '?';
    // Determine row of ASCII table starting at space.
    uint16_t row = character - 0x20;
    int i, j;
    // A character occupies columns x - x+4 and rows y - y+7.
    if ((x + 4 < LCD_WIDTH) && (y + 7 < LCD_HEIGHT)) {
        for(i = 0; i < 5; i++) {
            //Go through the list of pixels.
            uint8_t pixels = ASCII[row][i];
            for(j = 0; j < 8; j++) {
                if ((pixels >> j) & 1) LCD_drawPixel(x + i, y + j, fColor);
                else LCD_drawPixel(x + i, y + j, bColor);
            }
        }
    }
}

/******************************************************************************
* LAB 4 TO DO. COMPLETE THE FUNCTIONS BELOW.
* You are free to create and add any additional files, libraries, and/or helper function.
* All code must be authentically yours.
******************************************************************************/

/**************************************************************************//**
* @fn           void LCD_drawCircle(uint8_t x0, uint8_t y0, uint8_t radius, uint16_t color)
* @brief        Draw a colored circle of set radius at coordinates.
* @note         Using Midpoint circle algorithm.
*****************************************************************************/
void LCD_drawCircle(uint8_t x0, uint8_t y0, uint8_t radius, uint16_t color) {
    // Walk one octant from the axis to the diagonal, and draw the other seven octants using symmetry.
    // Within the 45 to 90 octant, the absolute slope never crosses 1.
    int16_t x = 0;
    int16_t y = radius;
    // For each step, check whether the next point (x+1, y-1/2) is in the circle.
    // Error: (x+1)^2 + (y-1/2)^2 - r^2 = (x+1)^2 + y^2 - y - r^2 + 1/4. Ignore 1/4 as it changes nothing.
    // The difference of error for each step: 2 * x' + 1 + ((y')^2 - y') - (y^2 - y).
    int16_t error = 1 - y;  // Initial point check (0, r).
    
    while (x <= y) {
        LCD_drawValidPixel(x0 + x, y0 + y, color);
        LCD_drawValidPixel(x0 - x, y0 + y, color);
        LCD_drawValidPixel(x0 + x, y0 - y, color);
        LCD_drawValidPixel(x0 - x, y0 - y, color);
        LCD_drawValidPixel(x0 + y, y0 + x, color);
        LCD_drawValidPixel(x0 - y, y0 + x, color);
        LCD_drawValidPixel(x0 + y, y0 - x, color);
        LCD_drawValidPixel(x0 - y, y0 - x, color);
        
        // Error < 0, y is kept the same, no change in error for y term.
        // Error >=0, y -= 1, error += ((y - 1)^2 - (y - 1)) - (y^2 - y) = -2 * (y - 1).
        if (error >= 0) {
            --y;
            error -= 2 * y;
        }
        // There is always an x term in error change: error += 2 * (x + 1) + 1.
        ++x;
        error += 2 * x + 1;
    }
}

/**************************************************************************//**
* @fn           void LCD_drawLine(short x0, short y0, short x1, short y1, uint16_t c)
* @brief        Draw a line from and to a point with a color.
* @note         Using Bresenham algorithm.
*****************************************************************************/
void LCD_drawLine(short x0, short y0, short x1, short y1, uint16_t c) {
    // Use uint32_t for differences and the doubled error.
    // The distance between two int16_t can exceed int16_t.
    // Difference for x and y axes, dx = A = abs(x1 - x0), dy = -B = -abs(y1 - y0).
    int32_t dx = x0 < x1 ? (int32_t)x1 - x0 : (int32_t)x0 - x1;
    int32_t dy = y0 < y1 ? (int32_t)y0 - y1 : (int32_t)y1 - y0;
    // The changing direction for x and y axes.
    int8_t sx = x0 < x1 ? 1 : -1;
    int8_t sy = y0 < y1 ? 1 : -1;
    // x = x0 + sx * u, y = y0 + sy * v. Now (u, v) is uniformed from (0, 0) to (A, B).
    // Ideal (u, v) falls on B * u - A * v = 0. R = B * u - A * v.
    // For A >= B, B/A*(u+1) >= v+1/2 -> R+B-A/2 >= 0 -> 2*(A-B-R) <= A.
    // For B > A, A/B*(v+1) >= u+1/2 -> -R+A-B/2 >= 0 -> 2*(A-B-R) >= -B.
    int32_t error = dx + dy;    // Initially R = 0, error = A - B.
    
    for (;;) {
        LCD_drawValidPixel(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        
        int32_t error2 = 2 * error;
        if (error2 >= dy) { // 2*(A-B-R) >= -B.
            // Take a step in x, R += B -> error -= B.
            error += dy;
            x0 += sx;
        }
        if (error2 <= dx) { // 2*(A-B-R) <= A.
            // Take a step in y, R -= A -> error += A.
            error += dx;
            y0 += sy;
        }
    }
}

/**************************************************************************//**
* @fn           void LCD_drawBlock(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, uint16_t color)
* @brief        Draw a colored block at coordinates.
* @note         Make sure that x0/x1/y0/y1 are within limits and ordered upleft/bottomright.
*****************************************************************************/
void LCD_drawBlock(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, uint16_t color) {
    // Set x1 and y1 to LCD max size if they exceed the limit.
    if (x1 >= LCD_WIDTH) x1 = LCD_WIDTH - 1;
    if (y1 >= LCD_HEIGHT) y1 = LCD_HEIGHT - 1;
    // Abort if x0/y0 not ordered as upleft/bottomright.
    if (x0 > x1 || y0 > y1) return;
    
    // Draw pixels within the designated space.
    uint16_t count = (uint16_t)(x1 - x0 + 1) * (y1 - y0 + 1);
    LCD_setAddr(x0, y0, x1, y1);
    // Send date stream to set pixels all at once. 
    clear(LCD_PORT, LCD_TFT_CS);
    while (count != 0) {
        SPI_ControllerTx_16bit_stream(color);
        --count;
    }
    set(LCD_PORT, LCD_TFT_CS);
}

/**************************************************************************//**
* @fn           void LCD_setScreen(uint16_t color)
* @brief        Draw the entire screen to a color.
* @note
*****************************************************************************/
void LCD_setScreen(uint16_t color) {
    // Set screen is simply drawing a screen-sized block.
    LCD_drawBlock(0, 0, LCD_WIDTH - 1, LCD_HEIGHT - 1, color);
}

/**************************************************************************//**
* @fn           void LCD_drawString(uint8_t x, uint8_t y, char* str, uint16_t fg, uint16_t bg)
* @brief        Draw a string starting at the point with foreground and background colors.
* @note         Leave a 1 pixel margin for each character so that the characters are not sticked together.
*****************************************************************************/
void LCD_drawString(uint8_t x, uint8_t y, char* str, uint16_t fg, uint16_t bg) {
    // Draw one line of 5*8 characters with a 1 pixel margin.
    // Stop at the string terminator or when the next character is out of bound.
    if (y + 7 >= LCD_HEIGHT) return;
    while (*str != '\0' && x + 4 < LCD_WIDTH) {
        LCD_drawChar(x, y, (uint8_t)*str, fg, bg);
        if (x + 5 < LCD_WIDTH)
            LCD_drawBlock(x + 5, y, x + 5, y + 7, bg);
        x += 6;
        ++str;
    }
}