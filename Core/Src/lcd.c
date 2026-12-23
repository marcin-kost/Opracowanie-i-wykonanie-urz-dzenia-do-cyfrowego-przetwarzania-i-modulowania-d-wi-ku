#include "lcd.h"
#include "main.h"
#include "lvgl/lvgl.h"

extern SPI_HandleTypeDef hspi1;

#define LCD_WIDTH   480
#define LCD_HEIGHT  320
#define BUF_LINES   32

// Wyswietlacz i dotyk siedza na tym samym SPI, ale dotyk potrzebuje
// wolniejszego zegara. Ustawienie szybkie musi byc takie samo jak w CubeMX.
#define SPI_FAST  SPI_BAUDRATEPRESCALER_4
#define SPI_SLOW  SPI_BAUDRATEPRESCALER_64

// Komendy XPT2046
#define TOUCH_CMD_X  0xD0
#define TOUCH_CMD_Y  0x90

static uint8_t draw_buf[LCD_WIDTH * BUF_LINES * 2] __attribute__((aligned(32)));

// ostatnio odczytane wspolrzedne dotyku (w pikselach)
static int16_t touch_x = 0;
static int16_t touch_y = 0;

/* ---------------- wyswietlacz ---------------- */

static void LCD_Cmd(uint8_t cmd) {
	HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, GPIO_PIN_RESET);
	if (HAL_SPI_Transmit(&hspi1, &cmd, 1, 100) != HAL_OK)
		Error_Handler();
	HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_SET);
}

static void LCD_Data(uint8_t data) {
	HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, GPIO_PIN_SET);
	if (HAL_SPI_Transmit(&hspi1, &data, 1, 100) != HAL_OK)
		Error_Handler();
	HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_SET);
}

static void LCD_Init(void) {
	HAL_GPIO_WritePin(TOUCH_CS_GPIO_Port, TOUCH_CS_Pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_SET);

	// reset sprzetowy
	HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin, GPIO_PIN_RESET);
	HAL_Delay(50);
	HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin, GPIO_PIN_SET);
	HAL_Delay(150);

	LCD_Cmd(0x01);
	HAL_Delay(150);   // software reset
	LCD_Cmd(0x11);
	HAL_Delay(150);   // wyjscie ze sleepa

	LCD_Cmd(0xF0);
	LCD_Data(0xC3);   // odblokowanie rejestrow
	LCD_Cmd(0xF0);
	LCD_Data(0x96);

	LCD_Cmd(0x36);
	LCD_Data(0x28);   // orientacja pozioma
	LCD_Cmd(0x3A);
	LCD_Data(0x55);   // kolor RGB565

	LCD_Cmd(0xB4);
	LCD_Data(0x01);
	LCD_Cmd(0xB6);
	LCD_Data(0x80);
	LCD_Data(0x02);
	LCD_Data(0x3B);

	LCD_Cmd(0xE8);
	LCD_Data(0x40);
	LCD_Data(0x8A);
	LCD_Data(0x00);
	LCD_Data(0x00);
	LCD_Data(0x29);
	LCD_Data(0x19);
	LCD_Data(0xA5);
	LCD_Data(0x33);

	LCD_Cmd(0xC1);
	LCD_Data(0x06);
	LCD_Cmd(0xC2);
	LCD_Data(0xA7);
	LCD_Cmd(0xC5);
	LCD_Data(0x18);
	HAL_Delay(120);

	LCD_Cmd(0xE0);   // gamma +
	LCD_Data(0xF0);
	LCD_Data(0x09);
	LCD_Data(0x0B);
	LCD_Data(0x06);
	LCD_Data(0x04);
	LCD_Data(0x15);
	LCD_Data(0x2F);
	LCD_Data(0x54);
	LCD_Data(0x42);
	LCD_Data(0x3C);
	LCD_Data(0x17);
	LCD_Data(0x14);
	LCD_Data(0x18);
	LCD_Data(0x1B);

	LCD_Cmd(0xE1);   // gamma -
	LCD_Data(0xE0);
	LCD_Data(0x09);
	LCD_Data(0x0B);
	LCD_Data(0x06);
	LCD_Data(0x04);
	LCD_Data(0x03);
	LCD_Data(0x2B);
	LCD_Data(0x43);
	LCD_Data(0x42);
	LCD_Data(0x3B);
	LCD_Data(0x16);
	LCD_Data(0x14);
	LCD_Data(0x17);
	LCD_Data(0x1B);
	HAL_Delay(120);

	LCD_Cmd(0xF0);
	LCD_Data(0x3C);   // zablokowanie rejestrow
	LCD_Cmd(0xF0);
	LCD_Data(0x69);
	HAL_Delay(120);

	LCD_Cmd(0x29);                   // wlaczenie wyswietlacza
	HAL_Delay(50);
}

// Ustawia prostokat, do ktorego beda wpisywane piksele
static void LCD_SetWindow(int x1, int y1, int x2, int y2) {
	LCD_Cmd(0x2A);
	LCD_Data(x1 >> 8);
	LCD_Data(x1 & 0xFF);
	LCD_Data(x2 >> 8);
	LCD_Data(x2 & 0xFF);

	LCD_Cmd(0x2B);
	LCD_Data(y1 >> 8);
	LCD_Data(y1 & 0xFF);
	LCD_Data(y2 >> 8);
	LCD_Data(y2 & 0xFF);

	LCD_Cmd(0x2C);   // od teraz dane to piksele
}

static uint16_t Touch_ReadADC(uint8_t cmd) {
	uint8_t tx[3] = { cmd, 0, 0 };
	uint8_t rx[3] = { 0, 0, 0 };

	if (HAL_SPI_TransmitReceive(&hspi1, tx, rx, 3, 100) != HAL_OK)
		return 0;

	return (rx[1] << 5) | (rx[2] >> 3);
}

// Zwraca 1 jesli ekran jest dotkniety (wtedy wpisuje touch_x i touch_y), inaczej 0
static int Touch_Read(void) {
	if (HAL_GPIO_ReadPin(TOUCH_IRQ_GPIO_Port, TOUCH_IRQ_Pin) != GPIO_PIN_RESET)
		return 0;

	// wolniejszy zegar SPI na czas odczytu dotyku
	MODIFY_REG(hspi1.Instance->CFG1, SPI_CFG1_MBR, SPI_SLOW);

	HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(TOUCH_CS_GPIO_Port, TOUCH_CS_Pin, GPIO_PIN_RESET);

	int raw_x = Touch_ReadADC(TOUCH_CMD_X);
	int raw_y = Touch_ReadADC(TOUCH_CMD_Y);

	HAL_GPIO_WritePin(TOUCH_CS_GPIO_Port, TOUCH_CS_Pin, GPIO_PIN_SET);

	// z powrotem szybki zegar dla wyswietlacza
	MODIFY_REG(hspi1.Instance->CFG1, SPI_CFG1_MBR, SPI_FAST);

	// osie sa zamienione i odwrocone
	int x = (3900 - raw_y) * (LCD_WIDTH - 1) / 3670;
	int y = (3900 - raw_x) * (LCD_HEIGHT - 1) / 3720;

	if (x < 0)
		x = 0;
	if (x > LCD_WIDTH - 1)
		x = LCD_WIDTH - 1;
	if (y < 0)
		y = 0;
	if (y > LCD_HEIGHT - 1)
		y = LCD_HEIGHT - 1;

	touch_x = x;
	touch_y = y;
	return 1;
}

// LVGL wola to, gdy ma gotowy kawalek obrazu
static void Flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
	int w = area->x2 - area->x1 + 1;
	int h = area->y2 - area->y1 + 1;

	LCD_SetWindow(area->x1, area->y1, area->x2, area->y2);

	HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_RESET);
	if (HAL_SPI_Transmit(&hspi1, px_map, w * h * 2, 1000) != HAL_OK)
		Error_Handler();
	HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_SET);

	lv_display_flush_ready(disp); // transmisja blokujaca, wiec juz po wszystkim
}

// LVGL wola to, zeby sprawdzic dotyk
static void TouchCallback(lv_indev_t *indev, lv_indev_data_t *data) {
	if (Touch_Read()) {
		data->state = LV_INDEV_STATE_PRESSED;
		data->point.x = touch_x;
		data->point.y = touch_y;
	} else {
		data->state = LV_INDEV_STATE_RELEASED;
	}
}

void Lcd_Init(void) {
	LCD_Init();

	lv_init();
	lv_tick_set_cb(HAL_GetTick);

	lv_display_t *disp = lv_display_create(LCD_WIDTH, LCD_HEIGHT);
	if (disp == NULL)
		Error_Handler();

	// ST7796 chce najpierw starszy bajt koloru
	lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565_SWAPPED);
	lv_display_set_buffers(disp, draw_buf, NULL, sizeof(draw_buf),
			LV_DISPLAY_RENDER_MODE_PARTIAL);
	lv_display_set_flush_cb(disp, Flush);

	lv_indev_t *touch = lv_indev_create();
	if (touch == NULL)
		Error_Handler();
	lv_indev_set_type(touch, LV_INDEV_TYPE_POINTER);
	lv_indev_set_read_cb(touch, TouchCallback);
	lv_indev_set_display(touch, disp);
}

void Lcd_Task(void) {
	lv_timer_handler();
}
