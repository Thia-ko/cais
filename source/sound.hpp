#pragma once
#include <vector>
// Sons do menu, sintetizados na abertura. Nenhum arquivo de áudio acompanha o app.
enum Sound { SND_MOVE, SND_CONSOLE, SND_OK, SND_BACK, SND_ERROR, SND_DONE, SND_BOOT, SND_COUNT };
std::vector<float> synth(Sound s);  // mono, 48 kHz
void soundInit();
void soundPlay(Sound s);
void soundMute(bool m);
bool soundMuted();
void soundQuit();
