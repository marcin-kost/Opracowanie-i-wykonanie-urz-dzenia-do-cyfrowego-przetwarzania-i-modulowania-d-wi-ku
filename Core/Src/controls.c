#include "controls.h"
#include "main.h"

#define DEBOUNCE_MS 25
#define STEP_SIZE   4

typedef struct {
	GPIO_TypeDef *a_port;
	uint16_t a_pin;
	GPIO_TypeDef *b_port;
	uint16_t b_pin;
	int last_ab;
	int sum;
	int steps;
} Encoder;

typedef struct {
	GPIO_TypeDef *port;
	uint16_t pin;
	int raw;
	int stable;
	int pressed_event;
	uint32_t changed_at;
} Button;

static Encoder encoders[ENCODER_COUNT] = { { ENC1_A_GPIO_Port, ENC1_A_Pin,
ENC1_B_GPIO_Port, ENC1_B_Pin, 0, 0, 0 },

{ ENC2_A_GPIO_Port, ENC2_A_Pin,
ENC2_B_GPIO_Port, ENC2_B_Pin, 0, 0, 0 },

{ ENC3_A_GPIO_Port, ENC3_A_Pin,
ENC3_B_GPIO_Port, ENC3_B_Pin, 0, 0, 0 } };

static Button buttons[FOOTSWITCH_COUNT] = { { FTSW1_GPIO_Port, FTSW1_Pin, 0, 0,
		0, 0 }, { FTSW2_GPIO_Port, FTSW2_Pin, 0, 0, 0, 0 }, { FTSW3_GPIO_Port,
FTSW3_Pin, 0, 0, 0, 0 }, { FTSW4_GPIO_Port, FTSW4_Pin, 0, 0, 0, 0 } };

static const int transitions[16] = { 0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0,
		1, -1, 0 };

static int ReadAB(int index) {

	int a = HAL_GPIO_ReadPin(encoders[index].a_port, encoders[index].a_pin)
			== GPIO_PIN_SET;

	int b = HAL_GPIO_ReadPin(encoders[index].b_port, encoders[index].b_pin)
			== GPIO_PIN_SET;

	return (a << 1) | b;
}

static int ReadButton(int index) {

	return HAL_GPIO_ReadPin(buttons[index].port, buttons[index].pin)
			== GPIO_PIN_RESET;
}

void Controls_Init(void) {

	for (int i = 0; i < ENCODER_COUNT; i++) {
		encoders[i].last_ab = ReadAB(i);
	}

	for (int i = 0; i < FOOTSWITCH_COUNT; i++) {
		buttons[i].raw = ReadButton(i);
		buttons[i].stable = buttons[i].raw;
		buttons[i].changed_at = HAL_GetTick();
	}
}

void Controls_Task(void) {

	uint32_t now = HAL_GetTick();

	//obsluga enkoderow
	for (int i = 0; i < ENCODER_COUNT; i++) {

		int ab = ReadAB(i);

		encoders[i].sum += transitions[(encoders[i].last_ab << 2) | ab];

		encoders[i].last_ab = ab;

		if (encoders[i].sum >= STEP_SIZE) {
			encoders[i].steps++;
			encoders[i].sum = 0;

		} else if (encoders[i].sum <= -STEP_SIZE) {
			encoders[i].steps--;
			encoders[i].sum = 0;
		}
	}

	//bsluga przelacznikow noznych
	for (int i = 0; i < FOOTSWITCH_COUNT; i++) {

		int now_pressed = ReadButton(i);

		if (now_pressed != buttons[i].raw) {
			buttons[i].raw = now_pressed;
			buttons[i].changed_at = now;
		}

		if (buttons[i].raw != buttons[i].stable&&
		(now - buttons[i].changed_at) >= DEBOUNCE_MS) {

			buttons[i].stable = buttons[i].raw;
			buttons[i].pressed_event = 1;
		}
	}
}

int Controls_GetEncoderDelta(int index) {

	if (index < 0 || index >= ENCODER_COUNT)
		return 0;

	int result = encoders[index].steps;
	encoders[index].steps = 0;

	return result;
}

int Controls_WasFootswitchPressed(int index) {

	if (index < 0 || index >= FOOTSWITCH_COUNT)
		return 0;

	int result = buttons[index].pressed_event;
	buttons[index].pressed_event = 0;

	return result;
}
