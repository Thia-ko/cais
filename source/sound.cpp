#include "sound.hpp"
#include <SDL2/SDL.h>
#include <algorithm>
#include <cmath>

static const int RATE = 48000;
static const float TAU = 6.2831853f;

// Uma nota de sino suave: ataque curto, queda exponencial e dois harmônicos.
static void note(std::vector<float>& b, float at, float hz, float decay, float vol, float attack = .004f) {
    size_t from = (size_t)(at * RATE);
    for (size_t i = from; i < b.size(); i++) {
        float t = (float)(i - from) / RATE, e = std::exp(-t / decay) * std::min(1.f, t / attack);
        b[i] += vol * e * (std::sin(TAU * hz * t) + .28f * std::exp(-t / (decay * .5f)) * std::sin(TAU * hz * 2.001f * t) + .1f * std::exp(-t / (decay * .25f)) * std::sin(TAU * hz * 3.99f * t));
    }
}
static void echo(std::vector<float>& b, float delay, float amount) {
    size_t d = (size_t)(delay * RATE);
    for (size_t i = d; i < b.size(); i++) b[i] += b[i - d] * amount;
}
static void click(std::vector<float>& b, float vol) {  // toque seco no começo do som
    unsigned r = 1; float low = 0;
    for (size_t i = 0; i < b.size() && i < (size_t)RATE / 100; i++) {
        r = r * 1103515245u + 12345u;
        low += ((float)((r >> 16) & 0x7fff) / 16384 - 1 - low) * .35f;
        b[i] += vol * low * std::exp(-(float)i / (RATE * .0018f));
    }
}
std::vector<float> synth(Sound s) {
    static const float len[] = {.12f, .2f, .6f, .45f, .4f, 1.2f, 4.6f};
    std::vector<float> b((size_t)(len[s] * RATE), 0.f);
    switch (s) {
    case SND_MOVE: click(b, .3f); note(b, 0, 1318.5f, .018f, .2f, .001f); break;
    case SND_CONSOLE: click(b, .3f); note(b, 0, 987.8f, .03f, .2f, .001f); note(b, .022f, 1480, .03f, .1f, .001f); break;
    case SND_OK: note(b, 0, 880, .09f, .2f); note(b, .07f, 1318.5f, .14f, .2f); echo(b, .11f, .25f); break;
    case SND_BACK: note(b, 0, 1108.7f, .07f, .17f); note(b, .06f, 740, .11f, .19f); break;
    case SND_ERROR: note(b, 0, 220, .07f, .3f); note(b, .13f, 207.7f, .1f, .3f); break;
    case SND_DONE: note(b, 0, 659.3f, .2f, .16f); note(b, .11f, 880, .2f, .16f); note(b, .22f, 1318.5f, .35f, .18f); echo(b, .17f, .3f); break;
    default: {  // abertura: acorde que cresce devagar, com brilhos por cima
        const float chord[] = {110, 164.8f, 220, 277.2f, 415.3f, 493.9f};
        for (size_t i = 0; i < b.size(); i++) {
            float t = (float)i / RATE, v = 0;
            float e = t < 1.5f ? std::pow(std::sin(t / 1.5f * TAU / 4), 2.f) : std::exp(-(t - 1.5f) / 1.1f);
            for (int n = 0; n < 6; n++)
                v += (std::sin(TAU * chord[n] * t) + .8f * std::sin(TAU * chord[n] * 1.004f * t + n) + .22f * std::sin(TAU * chord[n] * 2 * t + n)) / (1 + n * .35f);
            b[i] = .06f * e * v;
        }
        note(b, 1.2f, 1108.7f, .5f, .05f, .02f); note(b, 1.45f, 1661.2f, .5f, .05f, .02f); note(b, 1.7f, 2217.5f, .7f, .045f, .02f);
        echo(b, .29f, .32f);
    } }
    float peak = 0;
    for (float v : b) peak = std::max(peak, std::fabs(v));
    if (peak > .6f) for (float& v : b) v *= .6f / peak;
    size_t tail = std::min(b.size(), (size_t)(RATE / 40));  // termina em zero, sem estalo
    for (size_t i = 0; i < tail; i++) b[b.size() - 1 - i] *= (float)i / tail;
    return b;
}

struct Voice { const std::vector<float>* b; size_t at; };
static std::vector<float> bank[SND_COUNT];
static Voice voices[8];
static SDL_AudioDeviceID dev = 0;
static bool muted = false;
static void mix(void*, Uint8* out, int bytes) {
    float* o = (float*)out; int n = bytes / (int)sizeof(float) / 2;
    for (int i = 0; i < n; i++) {
        float v = 0;
        for (auto& k : voices) if (k.b) { v += (*k.b)[k.at++]; if (k.at >= k.b->size()) k.b = nullptr; }
        o[i * 2] = o[i * 2 + 1] = std::max(-1.f, std::min(1.f, v));
    }
}
void soundInit() {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO)) return;  // sem áudio o app continua normal
    for (int i = 0; i < SND_COUNT; i++) bank[i] = synth((Sound)i);
    SDL_AudioSpec want{}; want.freq = RATE; want.format = AUDIO_F32SYS; want.channels = 2; want.samples = 1024; want.callback = mix;
    dev = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0);
    if (dev) SDL_PauseAudioDevice(dev, 0);
}
void soundPlay(Sound s) {
    if (!dev || muted) return;
    SDL_LockAudioDevice(dev);
    Voice* v = &voices[0];
    for (auto& k : voices) { if (!k.b) { v = &k; break; } if (k.at > v->at) v = &k; }
    *v = {&bank[s], 0};
    SDL_UnlockAudioDevice(dev);
}
void soundMute(bool m) {
    muted = m;
    if (dev && m) { SDL_LockAudioDevice(dev); for (auto& k : voices) k.b = nullptr; SDL_UnlockAudioDevice(dev); }
}
bool soundMuted() { return muted; }
void soundQuit() { if (dev) SDL_CloseAudioDevice(dev); dev = 0; }
