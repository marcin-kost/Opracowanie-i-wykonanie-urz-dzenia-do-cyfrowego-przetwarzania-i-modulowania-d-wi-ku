#ifndef TUNER_H
#define TUNER_H

#include <stdbool.h>

typedef struct {
    float frequency;
    float cents;
    char note[5];
    bool valid;
} TunerResult;

void Tuner_Init(void);
void Tuner_SetReference(int hz); // A4: 420-460 Hz, tylko petla glowna
int Tuner_GetReference(void);
void Tuner_SetEnabled(bool state);
bool Tuner_IsEnabled(void);
void Tuner_AddSample(float sample);
bool Tuner_Task(void); // true = nowy wynik
TunerResult Tuner_GetResult(void);

#endif
