// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      st2_sound.c
//      Purpose :   Its sound
//      Date :      31st December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The Studio II has a CA555, which Q turns on. Its frequency falls, from about 600Hz to 490, as Q also pulls up the voltage that it
//      compares with, through a capacitor. Another keeps it going for 20ms or so after Q is off. So this works out the voltages of the
//      four capacitors, for each sample. The values are the circuit's : documents/development/hardware.md.
//
//      The Studio III has a square wave of clock / (64 x (N + 1)) Hz, where N is what was last sent by OUT 4, while Q is set. Turning Q
//      off sets N to $35, which is 509Hz.
//
//      The machine puts each change in a queue with its time, and the sound's own task does it that much later. Times here are in the
//      CPU's clocks. (The queue is from mz-700's mz_sound.c.)
//

#include <stdlib.h>
#include "common_module.h"
#include "st2_module.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define DEFAULT_LATCH   (0x35)                                                      // While Q is off
#define EVENTS          (4096)                                                      // A power of 2
#define BEHIND_MS       (36)                                                        // More than a frame and a block
#define MOST_MS         (120)                                                       // Any more, and miss some out
#define LEVEL           (6000.0f)

typedef struct { uint32_t time;uint8_t what,data; } EVENT;

static EVENT *events;
static uint32_t in = 0,out = 0;
static uint32_t machineTime = 0;                                                    // How far the machine has got
static uint32_t playTime = 0;                                                       // How far the sound has
static float playPart = 0.0f;                                                       // and part of a clock
static int rate = 48000;
static volatile bool isOn = true;
static uint32_t half = 32,position = 0;                                             // Half a wave, and how far it is in one
static bool q = false,isHigh = false;
static bool hasLatch = false;                                                       // The Studio III's, not the 555

//
//      The 555's parts, as time constants in seconds, and volts.
//
#define SUPPLY          (5.0f)
#define CONTROL_REST    (3.333f)                                                    // The 555's own divider
#define CONTROL_HIGH    (3.776f)                                                    // and with Q pulling it up, through 4K7 and a diode
#define CONTROL_RISE    (0.0195f)                                                   // 10uF
#define CONTROL_FALL    (0.0333f)
#define RESET_TIME      (0.0103f)                                                   // 4K7 and 2.2uF
#define RESET_HIGH      (4.376f)
#define RESET_LEVEL     (0.7f)                                                      // It is held reset below this.
#define CHARGE          (0.001548f)                                                 // 390K, 470K and 1.8nF
#define DISCHARGE       (0.000846f)                                                 // 470K
#define SPEAKER_HIGH    (0.00070f)                                                  // 4.7uF, the speaker, 10 ohms and the 555's output
#define SPEAKER_LOW     (0.00009f)
#define STEPS           (4)
#define SPEAKER_LEVEL   (6000.0f)
static float control = CONTROL_REST,resetVolts = 0.0f,timing = 0.0f,coupling = 0.0f;

#define GET(v)          __atomic_load_n(&(v),__ATOMIC_ACQUIRE)
#define SET(v,n)        __atomic_store_n(&(v),n,__ATOMIC_RELEASE)

void AUDSetOn(int on) { isOn = on != 0; }
int AUDGetOn(void) { return isOn; }

bool AUDInitialise(int sampleRate) {
    #ifdef RUNTIME
    events = malloc(sizeof(EVENT) * EVENTS);
    #else
    events = heap_caps_malloc(sizeof(EVENT) * EVENTS,MALLOC_CAP_SPIRAM);
    #endif
    rate = sampleRate;
    return events != NULL;
}

void KEEPINRAM(AUDWrite)(int what,uint8_t data,int64_t now) {
    if (events == NULL || in - GET(out) >= EVENTS) return;                          // (Full : it is running flat out.)
    events[in % EVENTS] = (EVENT){ (uint32_t)(now * MCH_CLOCKS),what,data };
    SET(in,in + 1);
}

void KEEPINRAM(AUDAdvance)(int64_t now) { SET(machineTime,(uint32_t)(now * MCH_CLOCKS)); }

static void _Do(const EVENT *e) {
    switch (e->what) {
        case SOUND_LATCH: half = 32 * (e->data + 1);break;
        case SOUND_Q:
            q = e->data;
            if (!q) { half = 32 * (DEFAULT_LATCH + 1);position = 0; }
            break;
        case SOUND_RESET:
            hasLatch = e->data;q = isHigh = false;
            half = 32 * (DEFAULT_LATCH + 1);position = 0;
            break;
    }
}

static inline float _Towards(float from,float to,float part) { return from + (to - from) * (part - part * part * 0.5f); }

/**
 * @brief      The 555, for some seconds : what the speaker has, times those. Its capacitor makes each change of the output a click. It is
 *             done in STEPS parts, for the frequency to be right.
 */
static float KEEPINRAM(_Circuit)(float seconds) {
    const float was = coupling;
    const float step = seconds / STEPS;
    for (int i = 0;i < STEPS;i++) {
        resetVolts = _Towards(resetVolts,q ? RESET_HIGH : 0.0f,step * (1.0f / RESET_TIME));
        control = _Towards(control,q ? CONTROL_HIGH : CONTROL_REST,step * (q ? 1.0f / CONTROL_RISE : 1.0f / CONTROL_FALL));
        const bool isRunning = resetVolts >= RESET_LEVEL;
        if (!isRunning) isHigh = false;
        timing = _Towards(timing,isHigh ? SUPPLY : 0.0f,step * (isHigh ? 1.0f / CHARGE : 1.0f / DISCHARGE));
        if (isHigh && timing >= control) isHigh = false;
        else if (isRunning && !isHigh && timing <= control / 2) isHigh = true;
        coupling = _Towards(coupling,isHigh ? SUPPLY : 0.0f,step * (isHigh ? 1.0f / SPEAKER_HIGH : 1.0f / SPEAKER_LOW));
    }
    return (coupling - was) * SPEAKER_LOW * SPEAKER_LEVEL;                          // (The current is the change of the charge.)
}

/**
 * @brief      Some clocks of it : its level, added up.
 */
static float KEEPINRAM(_Run)(uint32_t clocks) {
    int32_t sum = 0;
    if (!hasLatch) return _Circuit((float)clocks / MCHThis()->clock) * MCHThis()->clock;
    if (!q) return 0.0f;
    while (clocks > 0) {
        if (position >= half) { position = 0;isHigh = !isHigh; }
        const uint32_t n = (half - position < clocks) ? half - position : clocks;
        sum += isHigh ? (int32_t)n : -(int32_t)n;
        position += n;clocks -= n;
    }
    return sum * LEVEL;
}

static float KEEPINRAM(_Sample)(uint32_t until) {
    float sum = 0.0f;
    const uint32_t from = playTime;
    while (out != GET(in)) {
        const EVENT *e = &events[out % EVENTS];
        if ((int32_t)(e->time - until) > 0) break;
        if ((int32_t)(e->time - playTime) > 0) { sum += _Run(e->time - playTime);playTime = e->time; }
        _Do(e);
        SET(out,out + 1);
    }
    if (until != playTime) sum += _Run(until - playTime);
    playTime = until;
    return (until == from) ? 0.0f : sum / (until - from);
}

void AUDFill(int16_t *stereo,int frames) {
    static float average = 0.0f;
    const int clock = MCHThis()->clock;
    const uint32_t now = GET(machineTime);
    const float usual = (float)clock * BEHIND_MS / 1000;
    int32_t behind = (int32_t)(now - playTime);
    if (behind > clock / 1000 * MOST_MS || behind < 0 || average == 0.0f) {     // Faster than real, or restarted
        playTime = now - (uint32_t)usual;
        while (out != GET(in) && (int32_t)(events[out % EVENTS].time - playTime) <= 0) { _Do(&events[out % EVENTS]);SET(out,out + 1); }
        behind = usual;average = usual;
    }
    average += ((float)behind - average) * 0.02f;
    float change = (average - usual) * (0.015f / (usual / 2));
    change = (change > 0.015f) ? 0.015f : (change < -0.015f) ? -0.015f : change;
    const float step = (float)clock / rate * (1.0f + change);
    for (;frames > 0;frames--) {
        playPart += step;
        const uint32_t clocks = playPart;
        playPart -= clocks;
        const bool isRunning = (int32_t)(now - playTime) > (int32_t)clocks;         // (Stopped, or slower than real : the same goes on.)
        const float y = isRunning ? _Sample(playTime + clocks) : _Run(clocks) / clocks;
        const int16_t v = isOn ? y : 0;
        *stereo++ = v;*stereo++ = v;
    }
}
