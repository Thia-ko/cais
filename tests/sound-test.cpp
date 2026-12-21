// Gera build/sons.wav com todos os sons em sequência e confere volume e estalos.
#include "../source/sound.hpp"
#include <cmath>
#include <cstdio>
int main() {
    const char* names[] = {"mover", "console", "abrir", "voltar", "erro", "pronto", "abertura"};
    std::vector<float> all; int bad = 0;
    for (int i = 0; i < SND_COUNT; i++) {
        auto b = synth((Sound)i); float peak = 0, jump = 0;
        for (size_t k = 1; k < b.size(); k++) jump = std::fmax(jump, std::fabs(b[k] - b[k - 1]));
        for (float v : b) { if (!std::isfinite(v)) bad++; peak = std::fmax(peak, std::fabs(v)); }
        bool ok = peak > .05f && peak <= .4f && jump < .025f && std::fabs(b.back()) < .001f && std::fabs(b.front()) < .15f;
        printf("%-9s %.2fs pico %.2f degrau %.4f %s\n", names[i], b.size() / 48000.f, peak, jump, ok ? "ok" : "FALHOU"); bad += !ok;
        for (int n = 0; n < (i < 2 ? 3 : 1); n++) { all.insert(all.end(), b.begin(), b.end()); all.insert(all.end(), 14400, 0.f); }
    }
    FILE* f = fopen("build/sons.wav", "wb"); if (!f) return 1;
    unsigned n = (unsigned)all.size() * 2, r = 48000, br = 96000, v; unsigned short s;
    fwrite("RIFF", 1, 4, f); v = n + 36; fwrite(&v, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); v = 16; fwrite(&v, 4, 1, f);
    s = 1; fwrite(&s, 2, 1, f); fwrite(&s, 2, 1, f); fwrite(&r, 4, 1, f); fwrite(&br, 4, 1, f); s = 2; fwrite(&s, 2, 1, f); s = 16; fwrite(&s, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&n, 4, 1, f);
    for (float x : all) { short q = (short)(x * 32000); fwrite(&q, 2, 1, f); }
    fclose(f);
    return bad ? 1 : 0;
}
