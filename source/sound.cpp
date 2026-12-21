#include "sound.hpp"
#include <SDL2/SDL.h>
#include <algorithm>
#include <cmath>

static const int RATE = 48000;
static const float TAU = 6.2831853f;

// Nota macia: senoide com um pouco da oitava, entrada gradual e queda longa.
static void note(std::vector<float>& b, float at, float hz, float decay, float vol, float attack = .012f) {
    size_t from = (size_t)(at * RATE);
    for (size_t i = from; i < b.size(); i++) {
        float t = (float)(i - from) / RATE, in = t < attack ? .5f - .5f * std::cos(TAU / 2 * t / attack) : 1;
        b[i] += vol * in * std::exp(-t / decay) * (std::sin(TAU * hz * t) + .12f * std::exp(-t / (decay * .4f)) * std::sin(TAU * hz * 2 * t));
    }
}
// Ambiência curta: ecos cada vez mais baixos e abafados.
static void room(std::vector<float>& b, float amount) {
    std::vector<float> dry = b; const float at[] = {.031f, .053f, .083f, .127f, .19f}; float low = 0;
    for (size_t i = 0; i < b.size(); i++) {
        float v = 0;
        for (int n = 0; n < 5; n++) { size_t d = (size_t)(at[n] * RATE); if (i >= d) v += dry[i - d] * (1 - n * .17f); }
        low += (v - low) * .12f; b[i] += low * amount;
    }
}
std::vector<float> synth(Sound s) {
    static const float len[] = {.3f, .4f, .8f, .7f, .7f, 1.6f, 5.2f};
    std::vector<float> b((size_t)(len[s] * RATE), 0.f);
    switch (s) {
    case SND_MOVE: note(b, 0, 587.3f, .035f, .1f, .007f); room(b, .22f); break;
    case SND_CONSOLE: note(b, 0, 440, .06f, .1f, .01f); note(b, .035f, 659.3f, .06f, .06f, .012f); room(b, .25f); break;
    case SND_OK: note(b, 0, 523.3f, .13f, .1f); note(b, .07f, 784, .18f, .09f, .02f); room(b, .3f); break;
    case SND_BACK: note(b, 0, 587.3f, .1f, .09f); note(b, .065f, 440, .15f, .09f, .02f); room(b, .3f); break;
    case SND_ERROR: note(b, 0, 293.7f, .12f, .13f, .02f); note(b, .15f, 246.9f, .17f, .13f, .02f); room(b, .25f); break;
    case SND_DONE: note(b, 0, 440, .3f, .08f, .02f); note(b, .13f, 554.4f, .3f, .08f, .02f); note(b, .26f, 659.3f, .5f, .09f, .03f); room(b, .35f); break;
    default: {  // abertura: acorde grave que entra e sai devagar
        const float chord[] = {110, 164.8f, 220, 277.2f, 329.6f, 493.9f};
        for (size_t i = 0; i < b.size(); i++) {
            float t = (float)i / RATE, v = 0;
            float e = t < 1.9f ? .5f - .5f * std::cos(TAU / 2 * t / 1.9f) : std::exp(-(t - 1.9f) * (t - 1.9f) / 2.4f);
            for (int n = 0; n < 6; n++) v += (std::sin(TAU * chord[n] * t) + .8f * std::sin(TAU * chord[n] * 1.003f * t + n)) / (1 + n * .5f);
            b[i] = .05f * e * v;
        }
        note(b, 1.5f, 659.3f, .8f, .03f, .15f); note(b, 1.9f, 880, .9f, .022f, .2f);
        room(b, .3f);
    } }
    float peak = 0;
    for (float v : b) peak = std::max(peak, std::fabs(v));
    if (peak > .6f) for (float& v : b) v *= .6f / peak;
    size_t tail = std::min(b.size(), (size_t)(RATE / 12));  // termina em zero, sem estalo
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
