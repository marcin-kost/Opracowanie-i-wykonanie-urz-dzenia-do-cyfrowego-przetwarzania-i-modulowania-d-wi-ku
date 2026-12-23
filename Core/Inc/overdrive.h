/*
 * overdrive.h
 *
 *  Created on: Nov 13, 2026
 *      Author: Marcin
 */

#ifndef OVERDRIVE_H
#define OVERDRIVE_H

void Overdrive_Init(void);
void Overdrive_SetInputGain(float value);
void Overdrive_SetGain(float value);
void Overdrive_SetLevel(float value);

float Overdrive_Process(float x);

#endif/* INC_OVERDRIVE_H_ */
