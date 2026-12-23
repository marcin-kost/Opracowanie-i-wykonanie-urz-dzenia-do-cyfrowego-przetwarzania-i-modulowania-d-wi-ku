/*
 * biquad.h
 *
 *  Created on: Dec 1, 2026
 *      Author: Marcin
 */

#ifndef INC_BIQUAD_H_
#define INC_BIQUAD_H_

typedef struct
{
    float b0, b1, b2;
    float a1, a2;

    float x1, x2;
    float y1, y2;
} Biquad;

void Biquad_SetCoeffs(Biquad *f, float b0, float b1,
                     float b2, float a0, float a1, float a2);

float Biquad_Process(Biquad *f, float x);

void Biquad_Reset(Biquad *f);

#endif /* INC_BIQUAD_H_ */
