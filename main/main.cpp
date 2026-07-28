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

// ADSR envelope. Attack/decay/release are times in seconds; sustain is a level
// (0..1) held for as long as the button stays pressed. These defaults give a
// quick pluck-like onset, a short decay to a slightly softened sustain, and a
// gentle tail so releasing the button doesn't click.
const float ATTACK_S      = 0.010f; // 10 ms ramp 0 -> 1
const float DECAY_S       = 0.100f; // 100 ms ramp 1 -> sustain
const float SUSTAIN_LEVEL = 0.7f;   // held level while pressed
const float RELEASE_S     = 0.100f; // 200 ms ramp -> 0 after release

enum EnvStage { ENV_IDLE, ENV_ATTACK, ENV_DECAY, ENV_SUSTAIN, ENV_RELEASE };

static EnvStage envStage = ENV_IDLE;
static float    envLevel = 0.0f; // current envelope amplitude (0..1)

// Per-sample increments derived from the times above.
static const float attackInc  = 1.0f / (ATTACK_S  * SAMPLE_RATE);
static const float decayInc   = (1.0f - SUSTAIN_LEVEL) / (DECAY_S * SAMPLE_RATE);
static const float releaseInc = SUSTAIN_LEVEL / (RELEASE_S * SAMPLE_RATE);

// Advance the envelope one sample and return the current amplitude.
static float envNext(bool pressed) {
    if (pressed && envStage == ENV_IDLE) envStage = ENV_ATTACK;
    if (!pressed && envStage != ENV_IDLE && envStage != ENV_RELEASE)
        envStage = ENV_RELEASE;

    switch (envStage) {
        case ENV_ATTACK:
            envLevel += attackInc;
            if (envLevel >= 1.0f) { envLevel = 1.0f; envStage = ENV_DECAY; }
            break;
        case ENV_DECAY:
            envLevel -= decayInc;
            if (envLevel <= SUSTAIN_LEVEL) {
                envLevel = SUSTAIN_LEVEL;
                envStage = ENV_SUSTAIN;
            }
            break;
        case ENV_SUSTAIN:
            envLevel = SUSTAIN_LEVEL;
            break;
        case ENV_RELEASE:
            envLevel -= releaseInc;
            if (envLevel <= 0.0f) { envLevel = 0.0f; envStage = ENV_IDLE; }
            break;
        case ENV_IDLE:
        default:
            envLevel = 0.0f;
            break;
    }
    return envLevel;
}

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

    // Debug: print the button state to the Serial monitor
    static unsigned long lastButtonPrint = 0;
    if (millis() - lastButtonPrint >= 1000) {
        lastButtonPrint = millis();
        Serial.print("button raw=");
        Serial.print(digitalRead(buttonPin));
        Serial.print(" pressed=");
        Serial.println(pressed ? "yes" : "no");
    }

    // Map the potentiometer (0..POT_MAX) linearly across C4..C5.
    int   potValue = analogRead(potPin);
    float freq     = C4_HZ + (C5_HZ - C4_HZ) * (potValue / (float)POT_MAX);
    float phaseInc = 2.0f * PI * freq / SAMPLE_RATE;

    // Keep the I2S DMA fed every iteration: the pot-controlled sine while the
    // button is held, silence otherwise. ConsumeSample() returns false when the
    // DMA is full, so we feed a small batch and bail out to let the buffer drain.
    int16_t s[2];
    for (int i = 0; i < 64; ++i) {
        float env = envNext(pressed);
        if (envStage == ENV_IDLE) {
            // Fully released: reset phase so the next note starts clean.
            phase = 0.0f;
            s[0] = 0;
            s[1] = 0;
        } else {
            int16_t v = (int16_t)(sinf(phase) * 15000.0f * env);
            phase += phaseInc;
            if (phase >= 2.0f * PI) phase -= 2.0f * PI;
            s[0] = v;
            s[1] = v;
        }
        if (!out->ConsumeSample(s)) break; // DMA full — resume next loop()
    }
}
