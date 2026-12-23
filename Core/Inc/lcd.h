#ifndef LCD_H
#define LCD_H

// Wyswietlacz ST7796 (SPI1) + dotyk XPT2046 + LVGL w jednym pliku

void Lcd_Init(void);   // po MX_GPIO_Init() i MX_SPI1_Init()
void Lcd_Task(void);   // wolac w petli glownej

#endif
