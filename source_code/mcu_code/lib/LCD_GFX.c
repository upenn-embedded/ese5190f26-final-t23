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



/******************************************************************************
* Global Functions
******************************************************************************/

/**************************************************************************//**
* @fn			uint16_t rgb565(uint8_t red, uint8_t green, uint8_t blue)
* @brief		Convert RGB888 value to RGB565 16-bit color data
* @note
*****************************************************************************/
uint16_t rgb565(uint8_t red, uint8_t green, uint8_t blue)
{
	return ((((31*(red+4))/255)<<11) | (((63*(green+2))/255)<<5) | ((31*(blue+4))/255));
}

/**************************************************************************//**
* @fn			void LCD_drawPixel(uint8_t x, uint8_t y, uint16_t color)
* @brief		Draw a single pixel of 16-bit rgb565 color to the x & y coordinate
* @note
*****************************************************************************/
void LCD_drawPixel(uint8_t x, uint8_t y, uint16_t color) {
	LCD_setAddr(x,y,x,y);
	SPI_ControllerTx_16bit(color);
}

/**************************************************************************//**
* @fn			void LCD_drawChar(uint8_t x, uint8_t y, uint16_t character, uint16_t fColor, uint16_t bColor)
* @brief		Draw a character starting at the point with foreground and background colors
* @note
*****************************************************************************/
void LCD_drawChar(uint8_t x, uint8_t y, uint16_t character, uint16_t fColor, uint16_t bColor){
	uint16_t row = character - 0x20;		//Determine row of ASCII table starting at space
	int i, j;
	if ((LCD_WIDTH-x>7)&&(LCD_HEIGHT-y>7)){
		for(i=0;i<5;i++){
			uint8_t pixels = ASCII[row][i]; //Go through the list of pixels
			for(j=0;j<8;j++){
				if ((pixels>>j)&1==1){
					LCD_drawPixel(x+i,y+j,fColor);
				}
				else {
					LCD_drawPixel(x+i,y+j,bColor);
				}
			}
		}
	}
}


/******************************************************************************
* LAB 4 TO DO. COMPLETE THE FUNCTIONS BELOW.
* You are free to create and add any additional files, libraries, and/or
*  helper function. All code must be authentically yours.
******************************************************************************/

/**************************************************************************//**
* @fn			void LCD_drawCircle(uint8_t x0, uint8_t y0, uint8_t radius,uint16_t color)
* @brief		Draw a colored circle of set radius at coordinates
* @note
*****************************************************************************/
void LCD_drawCircle(uint8_t x0, uint8_t y0, uint8_t radius,uint16_t color)
{
	int top;
	int x_left, x_right, y_top, y_bot;
	int delta_x, delta_y, r;
	int i, j;

	int inner_radius = radius - 1;
	int inner_radius_2 = inner_radius * inner_radius;

	if ((x0 < LCD_WIDTH) && (x0 >= 0) && (y0 < LCD_HEIGHT) && (y0 >= 0)){
		top = y0 + radius;
		r = radius;
		for (i = y0; i < (top + 1); i++){
			delta_y  = i - y0;


			// Check if the point is inside of the circle or not
			while (r * r + delta_y * delta_y > radius * radius){
				r--;
			}

			for (j = r; j > -1; j--){
				delta_x = j;
				if (j * j + delta_y * delta_y < inner_radius_2){
					break;
				}
				x_left = x0 - delta_x;
				x_right = x0 + delta_x;
				y_top = y0 + delta_y;
				y_bot = y0 - delta_y;

				if ((x_left < LCD_WIDTH) && (x_left >= 0)){
					if ((y_top < LCD_HEIGHT) && (y_top >= 0)){
						LCD_drawPixel(x_left,y_top,color);
					}

					if ((y_bot < LCD_HEIGHT) && (y_bot >= 0)){
						LCD_drawPixel(x_left,y_bot,color);
					}
				}

				if ((x_right < LCD_WIDTH) && (x_right >= 0)){
					if ((y_top < LCD_HEIGHT) && (y_top >= 0)){
						LCD_drawPixel(x_right,y_top,color);
					}

					if ((y_bot < LCD_HEIGHT) && (y_bot >= 0)){
						LCD_drawPixel(x_right,y_bot,color);
					}
				}
			}
		}
	}
}


/**************************************************************************//**
* @fn			void LCD_drawLine(short x0,short y0,short x1,short y1,uint16_t c)
* @brief		Draw a line from and to a point with a color
* @note
*****************************************************************************/
void LCD_drawLine(short x0,short y0,short x1,short y1,uint16_t c)
{
	// Fill this out
	int delta_x, delta_y, x, y;
	uint8_t x_sign, y_sign;
	int D;

	if ((x0 < LCD_WIDTH) && (x0 >= 0) && (x1 < LCD_WIDTH) && (x1 >= 0) && (y0 < LCD_HEIGHT) && (y0 >= 0) && (y1 < LCD_HEIGHT) && (y1 >= 0)){

		delta_x = x1 - x0;
		delta_y = y1 - y0;

		if (delta_x > -1){
			x_sign = 1;
		} else{
			x_sign = 0;
			delta_x = delta_x * -1;
		}

		if (delta_y > -1){
			y_sign = 1;
		} else {
			y_sign = 0;
			delta_y = delta_y * -1;
		}


		if (delta_y < delta_x){
			if (!x_sign){
				D = 2* delta_y - delta_x;
				y = y0;
				for (x = x0; x > (x1 - 1); x--){
					LCD_drawPixel(x,y,c);

					if (D > 0){
						if (!y_sign){
							y = y - 1;
						} else{
							y = y + 1;
						}

						D = D + (2 * (delta_y  - delta_x));
					} else{
						D  = D + 2*delta_y;
					}
				}
			} else {
				D = 2* delta_y - delta_x;
				y = y0;
				for (x = x0; x < (x1 + 1); x++){
					LCD_drawPixel(x,y,c);

					if (D > 0){
						if (!y_sign){
							y = y - 1;
						} else{
							y = y + 1;
						}

						D = D + (2 * (delta_y  - delta_x));
					} else{
						D  = D + 2*delta_y;
					}
				}
			}
		} else {
			if (!y_sign){
				D = 2* delta_x - delta_y;
				x = x0;
				for (y = y0; y > (y1 - 1); y--){
					LCD_drawPixel(x,y,c);

					if (D > 0){
						if (!x_sign){
							x = x - 1;
						}else {
							x = x + 1;
						}
						D = D + (2 * (delta_x  - delta_y));
					} else{
						D  = D + 2*delta_x;
					}
				}
			} else {
				D = 2* delta_x - delta_y;
				x = x0;
				for (y = y0; y < (y1 + 1); y++){
					LCD_drawPixel(x,y,c);
					if (D > 0){
						if (!x_sign){
                            x = x - 1;
                        }else {
                            x = x + 1;
                        }
                        D = D + (2 * (delta_x  - delta_y));
					} else{
						D  = D + 2*delta_x;
					}
				}
			}
		}
    }
}



/**************************************************************************//**
* @fn			void LCD_drawBlock(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1,uint16_t color)
* @brief		Draw a colored block at coordinates
* @note
*****************************************************************************/
void LCD_drawBlock(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1,uint16_t color)
{
	// Fill this out
	uint16_t i;
    uint16_t pxiel_count;
    
    uint16_t start_x, end_x;
    uint16_t start_y, end_y;


	if ((x0 < LCD_WIDTH) && (x0 >= 0) && (x1 < LCD_WIDTH) && (x1 >= 0) && (y0 < LCD_HEIGHT) && (y0 >= 0) && (y1 < LCD_HEIGHT) && (y1 >= 0)){
		if (x0 <= x1){
            start_x = x0;
            end_x = x1;
        }else{
            start_x = x1;
            end_x = x0;
        }

        if (y0 <= y1){
            start_y = y0;
            end_y = y1;
        }else{
            start_y = y1;
            end_y = y0;
        }

        pxiel_count = (uint16_t)(end_x - start_x + 1) * (uint16_t)(end_y - start_y + 1);

        LCD_setAddr(start_x, start_y, end_x, end_y);
        for (i = 0; i < pxiel_count; i++){
            SPI_ControllerTx_16bit(color);
        }

	}
}

/**************************************************************************//**
* @fn			void LCD_setScreen(uint16_t color)
* @brief		Draw the entire screen to a color
* @note
*****************************************************************************/
void LCD_setScreen(uint16_t color) 
{
	// Fill this out
	uint16_t i;
    uint16_t pxiel_count = (uint16_t)(LCD_WIDTH * LCD_HEIGHT);

    LCD_setAddr(0, 0, LCD_WIDTH - 1, LCD_HEIGHT - 1);
    
    for (i =0; i < pxiel_count; i++){
        SPI_ControllerTx_16bit(color);
    }
}

/**************************************************************************//**
* @fn			void LCD_drawString(uint8_t x, uint8_t y, char* str, uint16_t fg, uint16_t bg)
* @brief		Draw a string starting at the point with foreground and background colors
* @note
*****************************************************************************/
void LCD_drawString(uint8_t x, uint8_t y, char* str, uint16_t fg, uint16_t bg)
{
	int i;
	int x_pos;
	char letter;
	if ((x < LCD_WIDTH) && (x >= 0) && (y < LCD_HEIGHT) && (y >= 0)){
		x_pos = x;
		i = 0;

		while(str[i] != '\0'){
			letter = str[i];
			LCD_drawChar(x_pos, y, letter, fg, bg);

			x_pos = x_pos + 8;
			i++;
		}
	}
	
}