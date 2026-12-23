/*
 * delay.h
 *
 *  Created on: Dec 1, 2026
 *      Author: Marcin
 */

#ifndef INC_DELAY_H_
#define INC_DELAY_H_

void Delay_Init(void);

void Delay_SetTime(float time_ms);
void Delay_SetFeedback(float value);
void Delay_SetMix(float value);

float Delay_Process(float x);

#endif /* INC_DELAY_H_ */
