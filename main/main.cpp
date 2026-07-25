#define POT_MAX 4095 // Maximum value for a 12-bit ADC
#include "Arduino.h"
#include "AudioOutputI2SNoDAC.h"
#include <math.h>

const int potPin = 35;    // Potentiometer (ADC input, input-only pin)
const int buttonPin = 27; // Button connected to pin 27
const int audioPin = 25;  // NoDAC delta-sigma output -> RC low-pass -> HXJ8002 IN

const int   SAMPLE_RATE = 44100;
const float C4_HZ       = 261.63f; // pot = 0
const float C5_HZ       = 523.25f; // pot = POT_MAX (one octave up)

// AudioOutputI2SNoDAC's constructor arg is the I2S *data* GPIO; bclk/wclk are
// left unused, so the delta-sigma bitstream comes out audioPin only.
AudioOutputI2SNoDAC *out = nullptr;

static float phase = 0.0f; // kept continuous so pitch changes don't click

void setup() {
    Serial.begin(115200);
    pinMode(potPin, INPUT);
    pinMode(buttonPin, INPUT_PULLDOWN);

    out = new AudioOutputI2SNoDAC(audioPin);
    out->SetRate(SAMPLE_RATE);
    out->SetGain(0.5f);
    out->begin();
}

void loop() {
    bool pressed = digitalRead(buttonPin) == HIGH;

    // Map the potentiometer (0..POT_MAX) linearly across C4..C5.
    int   potValue = analogRead(potPin);
    float freq     = C4_HZ + (C5_HZ - C4_HZ) * (potValue / (float)POT_MAX);
    float phaseInc = 2.0f * PI * freq / SAMPLE_RATE;

    // Keep the I2S DMA fed every iteration: the pot-controlled sine while the
    // button is held, silence otherwise. ConsumeSample() returns false when the
    // DMA is full, so we feed a small batch and bail out to let the buffer drain.
    int16_t s[2];
    for (int i = 0; i < 64; ++i) {
        if (pressed) {
            int16_t v = (int16_t)(sinf(phase) * 15000.0f);
            phase += phaseInc;
            if (phase >= 2.0f * PI) phase -= 2.0f * PI;
            s[0] = v;
            s[1] = v;
        } else {
            phase = 0.0f;
            s[0] = 0;
            s[1] = 0;
        }
        if (!out->ConsumeSample(s)) break; // DMA full — resume next loop()
    }
}
