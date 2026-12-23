/*
 * reverb.h
 *
 *  Created on: Dec 8, 2026
 *      Author: Marcin
 */

#ifndef INC_REVERB_H_
#define INC_REVERB_H_

void Reverb_Init(void);
void Reverb_SetDecay(float decay_ms);
void Reverb_SetMix(float value);

float Reverb_Process(float x);

#endif /* INC_REVERB_H_ */
