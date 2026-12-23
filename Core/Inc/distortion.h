/*
 * distortion.h
 *
 *  Created on: Dec 1, 2026
 *      Author: Marcin
 */

#ifndef INC_DISTORTION_H_
#define INC_DISTORTION_H_

void Distortion_Init(void);
void Distortion_SetInputGain(float value);
void Distortion_SetGain(float value);
void Distortion_SetLevel(float value);
void Distortion_SetTone(float value);
float Distortion_Process(float x);


#endif /* INC_DISTORTION_H_ */
