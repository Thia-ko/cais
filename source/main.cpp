// Cais: catálogo de ports para Nintendo Switch.
#include "core.hpp"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <algorithm>
#include <cmath>
#include <curl/curl.h>
#include <deque>
#include <sstream>
#include <sys/stat.h>
#ifdef __SWITCH__
#include <switch.h>
#endif

enum { UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8, A = 16, B = 32, X = 64, Y = 128, L = 256, R = 512, PLUS = 1024 };
static const SDL_Color INK{250, 243, 236, 255}, DIM{190, 176, 168, 255}, BG{21, 16, 15, 255}, HOT{255, 90, 60, 255}, OKC{120, 214, 170, 255};

static SDL_Renderer* ren;
static std::string RES = "romfs:";
struct Tex { SDL_Texture* t = nullptr; int w = 0, h = 0; Uint32 used = 0; };
static std::map<std::string, Tex> texts, pics;
static std::map<int, TTF_Font*> fonts;

static TTF_Font* font(int size, bool bold) {
    TTF_Font*& f = fonts[size * 2 + bold];
    if (!f) f = TTF_OpenFont((RES + (bold ? "/fonts/Figtree-800.ttf" : "/fonts/Figtree-500.ttf")).c_str(), size);
    return f;
}
static Tex& text(const std::string& s, int size, bool bold, int wrap) {
    std::string k = std::to_string(size) + (bold ? "b" : "r") + std::to_string(wrap) + "|" + s;
    Tex& t = texts[k];
    t.used = SDL_GetTicks();
    if (!t.t && !s.empty()) {
        SDL_Surface* f = TTF_RenderUTF8_Blended_Wrapped(font(size, bold), s.c_str(), {255, 255, 255, 255}, wrap ? wrap : 4000);
        if (f) { t.t = SDL_CreateTextureFromSurface(ren, f); t.w = f->w; t.h = f->h; SDL_FreeSurface(f); }
    }
    return t;
}
static void trimTexts() {
    if (texts.size() < 260) return;
    Uint32 now = SDL_GetTicks();
    for (auto i = texts.begin(); i != texts.end();)
        if (now - i->second.used > 1500) { SDL_DestroyTexture(i->second.t); i = texts.erase(i); } else ++i;
}
static int put(const std::string& s, int x, int y, int size, SDL_Color c, bool bold = false, int wrap = 0, int align = 0, float alpha = 1) {
    Tex& t = text(s, size, bold, wrap);
    if (!t.t) return 0;
    SDL_SetTextureColorMod(t.t, c.r, c.g, c.b);
    SDL_SetTextureAlphaMod(t.t, (Uint8)(alpha * 255));
    SDL_Rect r{x - (align == 1 ? t.w / 2 : align == 2 ? t.w : 0), y, t.w, t.h};
    SDL_RenderCopy(ren, t.t, nullptr, &r);
    return t.h;
}
static int width(const std::string& s, int size, bool bold) { return text(s, size, bold, 0).w; }
static void box(float x, float y, float w, float h, SDL_Color c, int a = 255) {
    SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, a);
    SDL_FRect r{x, y, w, h};
    SDL_RenderFillRectF(ren, &r);
}
static void rbox(float x, float y, float w, float h, float r, SDL_Color c, int a = 255) {
    box(x, y + r, w, h - 2 * r, c, a);
    for (int i = 0; i < (int)r; i++) {
        float d = r - std::sqrt(r * r - (r - i - .5f) * (r - i - .5f));
        box(x + d, y + i, w - 2 * d, 1, c, a);
        box(x + d, y + h - 1 - i, w - 2 * d, 1, c, a);
    }
}
// ---------------------------------------------------------------- capas
static SDL_Surface* blank(int w, int h) { return SDL_CreateRGBSurfaceWithFormat(0, std::max(1, w), std::max(1, h), 32, SDL_PIXELFORMAT_ARGB8888); }
static SDL_Surface* openImage(const std::string& path) {
    struct stat st;
    if (stat(path.c_str(), &st) || st.st_size > (8 << 20)) return nullptr;
    SDL_Surface* raw = IMG_Load(path.c_str());
    if (!raw) return nullptr;
    SDL_Surface* s = SDL_ConvertSurfaceFormat(raw, SDL_PIXELFORMAT_ARGB8888, 0);
    SDL_FreeSurface(raw);
    return s;
}
static SDL_Surface* userImage(const std::string& name) {
    for (const char* ext : {".png", ".jpg", ".jpeg"}) if (SDL_Surface* s = openImage(coverDir() + "/" + name + ext)) return s;
    return nullptr;
}
static SDL_Surface* realCover(const std::string& id) {  // a do usuário vem antes da baixada
    SDL_Surface* s = userImage(id);
    return s ? s : openImage(coverCache(id));
}
// Recorte c de in, no tamanho w x h. Reduz pela metade até chegar perto, para não serrilhar.
static SDL_Surface* resized(SDL_Surface* in, SDL_Rect c, int w, int h) {
    SDL_Surface* own = nullptr;
    while (c.w > w * 2 && c.h > h * 2) {
        SDL_Surface* half = blank(c.w / 2, c.h / 2);
        if (!half) break;
        SDL_SoftStretchLinear(in, &c, half, nullptr);
        if (own) SDL_FreeSurface(own);
        own = in = half; c = {0, 0, in->w, in->h};
    }
    SDL_Surface* out = blank(w, h);
    if (out) SDL_SoftStretchLinear(in, &c, out, nullptr);
    if (own) SDL_FreeSurface(own);
    return out;
}
static SDL_Rect centerCrop(SDL_Surface* in, int w, int h) {
    SDL_Rect c{0, 0, in->w, in->h};
    if ((long long)in->w * h > (long long)in->h * w) { c.w = std::max(1, (int)((long long)in->h * w / h)); c.x = (in->w - c.w) / 2; }
    else { c.h = std::max(1, (int)((long long)in->w * h / w)); c.y = (in->h - c.h) / 2; }
    return c;
}
static void over(SDL_Surface* s, SDL_Surface* dst, int x, int y) {
    if (!s) return;
    SDL_Rect r{x, y, 0, 0};
    SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_BLEND); SDL_BlitSurface(s, nullptr, dst, &r); SDL_FreeSurface(s);
}
static SDL_Surface* blurred(SDL_Surface* in, int w, int h, int dark) {  // fundo desfocado com as cores da capa
    SDL_Surface* out = blank(w, h);
    if (!out) return nullptr;
    SDL_FillRect(out, nullptr, SDL_MapRGB(out->format, BG.r, BG.g, BG.b));
    SDL_Surface* tiny = resized(in, centerCrop(in, w, h), std::max(4, w / 90), std::max(4, h / 90));
    if (tiny) { over(resized(tiny, {0, 0, tiny->w, tiny->h}, w, h), out, 0, 0); SDL_FreeSurface(tiny); }
    if (SDL_Surface* veil = blank(w, h)) { SDL_FillRect(veil, nullptr, SDL_MapRGBA(veil->format, BG.r, BG.g, BG.b, dark)); over(veil, out, 0, 0); }
    return out;
}
static SDL_Surface* coverTile(SDL_Surface* in) {
    const int w = 360, h = 480;
    SDL_Surface* out = blurred(in, w, h, 90);
    if (!out) return nullptr;
    if (in->w * 4 > in->h * 3 * 1.15f) {  // caixa deitada ou quadrada: aparece inteira
        int fh = std::max(1, (int)((long long)in->h * w / in->w));
        over(resized(in, {0, 0, in->w, in->h}, w, fh), out, 0, (h - fh) / 2);
    } else over(resized(in, centerCrop(in, w, h), w, h), out, 0, 0);
    return out;
}
static SDL_Surface* backdrop(const std::string& id) {
    SDL_Surface* out = nullptr;
    if (SDL_Surface* u = userImage(id + "_fundo")) {
        if ((out = blank(1280, 720))) { SDL_FillRect(out, nullptr, SDL_MapRGB(out->format, BG.r, BG.g, BG.b)); over(resized(u, centerCrop(u, 1280, 720), 1280, 720), out, 0, 0); }
        SDL_FreeSurface(u);
    } else if (SDL_Surface* c = realCover(id)) { out = blurred(c, 1280, 720, 40); SDL_FreeSurface(c); }
    if (out) over(IMG_Load((RES + "/art/_sombra.png").c_str()), out, 0, 0);
    return out;
}
static SDL_Surface* boxArt(const std::string& id) {  // capa inteira para o topo; sem ela, um ponto vazio
    SDL_Surface* c = realCover(id);
    if (!c) return blank(1, 1);
    float k = std::min(430.f / c->w, 300.f / c->h);
    SDL_Surface* out = resized(c, {0, 0, c->w, c->h}, std::max(2, (int)(c->w * k)), std::max(2, (int)(c->h * k)));
    SDL_FreeSurface(c);
    return out;
}
static Tex& pic(const std::string& file) {
    Tex& t = pics[file];
    t.used = SDL_GetTicks();
    if (!t.t) {
        size_t bg = file.find("_bg."), art = file.find("_art");
        SDL_Surface* s = nullptr;
        if (art != std::string::npos) s = boxArt(file.substr(0, art));
        else if (bg != std::string::npos) s = backdrop(file.substr(0, bg));
        else if (SDL_Surface* c = realCover(file.substr(0, file.rfind('.')))) { s = coverTile(c); SDL_FreeSurface(c); }
        if (s) { t.t = SDL_CreateTextureFromSurface(ren, s); SDL_FreeSurface(s); }
        if (!t.t) t.t = IMG_LoadTexture(ren, (RES + "/art/" + file).c_str());
        if (t.t) SDL_QueryTexture(t.t, nullptr, nullptr, &t.w, &t.h);
        else { t.t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STATIC, 1, 1); Uint32 p = 0x3a2c28ff; SDL_UpdateTexture(t.t, nullptr, &p, 4); }
    }
    return t;
}
static void trimPics() {  // fundos são grandes: guarda só os 6 mais recentes
    std::vector<std::pair<Uint32, std::string>> bg;
    for (auto& i : pics) if (i.first.find("_bg") != std::string::npos) bg.push_back({i.second.used, i.first});
    if (bg.size() <= 6) return;
    std::sort(bg.begin(), bg.end());
    for (size_t i = 0; i + 6 < bg.size(); i++) { SDL_DestroyTexture(pics[bg[i].second].t); pics.erase(bg[i].second); }
}
static void image(const std::string& f, float x, float y, float w, float h, float alpha = 1) {
    Tex& t = pic(f);
    SDL_SetTextureBlendMode(t.t, SDL_BLENDMODE_BLEND);
    SDL_SetTextureAlphaMod(t.t, (Uint8)(alpha * 255));
    SDL_FRect r{x, y, w, h};
    SDL_RenderCopyF(ren, t.t, nullptr, &r);
}

// ---------------------------------------------------------------- trabalho em segundo plano
static SDL_mutex* mtx; static SDL_cond* cond;
static std::deque<std::function<void()>> jobs;
static bool quitting = false;
static std::map<std::string, Release> releases;
static std::string stageText, resultText; static bool resultOk = false;
static std::atomic<bool> busy{false}, changed{false};
static int worker(void*) {
    SDL_LockMutex(mtx);
    while (true) {
        while (jobs.empty() && !quitting) SDL_CondWait(cond, mtx);
        if (quitting) break;
        auto j = jobs.front(); jobs.pop_front();
        SDL_UnlockMutex(mtx); j(); SDL_LockMutex(mtx);
    }
    SDL_UnlockMutex(mtx);
    return 0;
}
static void push(std::function<void()> f) { SDL_LockMutex(mtx); jobs.push_back(f); SDL_CondSignal(cond); SDL_UnlockMutex(mtx); }
static void lookup(const Port& p) {
    if (p.kind == "guide") return;
    SDL_LockMutex(mtx);
    auto i = releases.find(p.id);
    bool need = i == releases.end() || (i->second.done && !i->second.error.empty());
    if (need) releases[p.id] = Release();
    SDL_UnlockMutex(mtx);
    if (need) push([p] { Release r = resolveRelease(p); SDL_LockMutex(mtx); releases[p.id] = r; SDL_UnlockMutex(mtx); });
}
static Release release(const std::string& id) { SDL_LockMutex(mtx); Release r = releases[id]; SDL_UnlockMutex(mtx); return r; }
static void finish(const std::string& err, const std::string& good) {
    SDL_LockMutex(mtx); resultOk = err.empty(); resultText = err.empty() ? good : err; stageText.clear();
    if (!quitting) g_cancel = false;  // senão as próximas consultas também sairiam canceladas
    SDL_UnlockMutex(mtx);
    changed = true; busy = false;
}
// As capas têm uma thread só delas, para não atrasar instalações.
static std::atomic<bool> coverStop{false}, coverBusy{false};
static std::vector<std::string> coverNew;  // protegido por mtx
static SDL_Thread* coverThread = nullptr;
static std::vector<Port> coverQueue;
static int coverWorker(void*) {
    for (auto& p : coverQueue) {
        if (coverStop) break;
        if (fetchCover(p, coverStop)) { SDL_LockMutex(mtx); coverNew.push_back(p.id); SDL_UnlockMutex(mtx); }
    }
    coverBusy = false;
    return 0;
}
static void startCovers(const std::vector<Port>& all) {
    if (coverBusy) return;
    if (coverThread) SDL_WaitThread(coverThread, nullptr);
    coverQueue = all; coverBusy = true;
    coverThread = SDL_CreateThreadWithStackSize(coverWorker, "capas", 512 * 1024, nullptr);
    if (!coverThread) coverBusy = false;
}
static void keepAwake(bool on) {
#ifdef __SWITCH__
    appletSetMediaPlaybackState(on);
#else
    (void)on;
#endif
}
static void startInstall(const Port& p, const Release& r) {
    busy = true; g_cancel = false; g_progress = 0; resultText.clear(); keepAwake(true);
    push([p, r] {
        std::string e = installPort(p, r, [](const std::string& s) { SDL_LockMutex(mtx); stageText = s; SDL_UnlockMutex(mtx); });
        finish(e, "Instalado. " + std::string(p.ready ? "É só abrir." : "Agora coloque os arquivos do seu jogo."));
    });
}
static void startRemove(const Port& p) {
    busy = true; g_cancel = false; g_progress = 0; resultText.clear(); stageText = "Removendo";
    push([p] { finish(removePort(p), "Port removido. Seus saves e arquivos do jogo ficaram no cartão."); });
}

// ---------------------------------------------------------------- estado
struct Rail { std::string name; std::vector<int> items; int sel = 0; float scroll = 0; };
static std::vector<Port> ports; static std::vector<std::string> railNames;
static std::map<std::string, Installed> installed;
static std::vector<Rail> rails;
static int rail = 0, button = 0; static bool detail = false, confirm = false, running = true;
static float bgFade = 1; static std::string bgNow, bgOld, query, launch;
struct Hit { SDL_Rect r; std::function<void()> f; };
static std::vector<Hit> hits;

static std::string fold(const std::string& s) { std::string o; for (unsigned char c : s) o += (char)tolower(c); return o; }
static void rebuild() {
    std::string keep = rails.empty() ? "" : rails[rail].name;
    std::map<std::string, int> sel; for (auto& r : rails) sel[r.name] = r.sel;
    for (auto& p : ports) installed[p.id] = readInstalled(p);
    rails.clear();
    auto add = [&](const std::string& n, std::function<bool(const Port&)> f) {
        Rail r; r.name = n;
        for (size_t i = 0; i < ports.size(); i++) if (f(ports[i])) r.items.push_back((int)i);
        r.sel = std::min(sel[n], (int)r.items.size() - 1);
        if (!r.items.empty()) rails.push_back(r);
    };
    if (!query.empty()) add("Busca", [&](const Port& p) { return fold(p.title + " " + p.by + " " + p.rail + " " + p.desc).find(fold(query)) != std::string::npos; });
    add("Instalados", [&](const Port& p) { return installed[p.id].tracked || installed[p.id].present; });
    for (auto& n : railNames) add(n, [&](const Port& p) { return p.rail == n; });
    int found = -1, first = 0;
    for (size_t i = 0; i < rails.size(); i++) { if (rails[i].name == keep) found = (int)i; if (rails[i].name == railNames[0]) first = (int)i; }
    rail = found >= 0 ? found : first;
}
static const Port& cur() { return ports[rails[rail].items[rails[rail].sel]]; }
struct Btn { std::string label; int act; };  // 1 abrir 2 instalar 3 remover 4 tentar de novo
static std::vector<Btn> buttons(const Port& p, const Release& r) {
    std::vector<Btn> b;
    if (p.kind == "guide" || busy) return b;
    Installed& in = installed[p.id];
    if (in.present && !in.partial) b.push_back({"Abrir", 1});
    if (r.done && r.error.empty()) {
        if (!in.present || in.partial) b.push_back({in.partial ? "Instalar de novo" : "Instalar", 2});
        else if (!in.tracked || in.version != r.version) b.push_back({in.tracked ? "Atualizar" : "Reinstalar pelo Cais", 2});
    } else if (r.done) b.push_back({"Tentar de novo", 4});
    if (in.tracked) b.push_back({"Remover", 3});
    return b;
}
static void act(int a) {
    const Port p = cur();
    if (a == 1) { launch = ROOT + p.nro; running = false; }
    if (a == 2) startInstall(p, release(p.id));
    if (a == 3) confirm = true;
    if (a == 4) lookup(p);
}
static void openDetail() { detail = true; button = 0; SDL_LockMutex(mtx); resultText.clear(); SDL_UnlockMutex(mtx); lookup(cur()); }
static void search() {
#ifdef __SWITCH__
    SwkbdConfig k; char out[64] = "";
    if (R_SUCCEEDED(swkbdCreate(&k, 0))) {
        swkbdConfigMakePresetDefault(&k); swkbdConfigSetGuideText(&k, "Nome do port"); swkbdConfigSetInitialText(&k, query.c_str());
        swkbdConfigSetStringLenMax(&k, 40);
        if (R_SUCCEEDED(swkbdShow(&k, out, sizeof out))) query = out; else { swkbdClose(&k); return; }
        swkbdClose(&k);
    }
#else
    query = query.empty() ? (getenv("CAIS_QUERY") ? getenv("CAIS_QUERY") : "zelda") : "";
#endif
    rebuild();
    if (!query.empty()) { if (rails[0].name == "Busca") rail = 0; else { SDL_LockMutex(mtx); resultText = "Nada encontrado para “" + query + "”."; resultOk = false; SDL_UnlockMutex(mtx); query.clear(); } }
}
static void press(int k) {
    if (confirm) {
        if (k & A) { confirm = false; button = 0; startRemove(cur()); }
        if (k & B) confirm = false;
        return;
    }
    if (detail) {
        auto b = buttons(cur(), release(cur().id));
        if (k & LEFT) button = std::max(0, button - 1);
        if (k & RIGHT) button = std::min(std::max(0, (int)b.size() - 1), button + 1);
        if ((k & A) && button < (int)b.size()) act(b[button].act);
        if (k & B) { if (busy) g_cancel = true; else { detail = false; SDL_LockMutex(mtx); resultText.clear(); SDL_UnlockMutex(mtx); } }
        return;
    }
    Rail& r = rails[rail];
    if (k & (LEFT | RIGHT | UP | DOWN | L | R)) { SDL_LockMutex(mtx); resultText.clear(); SDL_UnlockMutex(mtx); }
    if ((k & LEFT) && r.sel > 0) r.sel--;
    if ((k & RIGHT) && r.sel + 1 < (int)r.items.size()) r.sel++;
    if ((k & (UP | L)) && rail > 0) rail--;
    else if ((k & (DOWN | R)) && rail + 1 < (int)rails.size()) rail++;
    if (k & X) search();
    if (k & Y) {
        for (auto& i : pics) SDL_DestroyTexture(i.second.t);
        pics.clear(); prepareCoverDir(ports); startCovers(ports);
        SDL_LockMutex(mtx); resultText = "Capas recarregadas"; resultOk = true; SDL_UnlockMutex(mtx);
    }
    if ((k & B) && !query.empty()) { query.clear(); rebuild(); }
    if (k & A) openDetail();
    if (k & PLUS) running = false;
}

// ---------------------------------------------------------------- telas
static int badge(const std::string& s, int x, int y, SDL_Color bg, SDL_Color fg) {
    int w = width(s, 18, true) + 24;
    rbox(x, y, w, 30, 6, bg);
    put(s, x + 12, y + 4, 18, fg, true);
    return w + 10;
}
static void badges(const Port& p, int x, int y) {
    Installed& in = installed[p.id];
    if (in.partial) x += badge("Instalação incompleta", x, y, HOT, BG);
    else if (in.present) x += badge("Instalado", x, y, OKC, BG);
    if (p.ready) x += badge("Pronto para jogar", x, y, INK, BG);
    else if (p.kind != "guide") x += badge("Precisa do seu jogo", x, y, {92, 74, 67, 255}, INK);
    if (p.kind == "guide") x += badge("Guia", x, y, INK, BG);
    if (p.oc) badge("Exige overclock", x, y, HOT, BG);
}
static int hint(const std::string& k, const std::string& s, int right) {
    int w = width(s, 20, false); right -= w; put(s, right, 677, 20, INK);
    int kw = std::max(28, width(k, 18, true) + 18); right -= kw + 8;
    rbox(right, 675, kw, 28, 13, INK); put(k, right + kw / 2, 678, 18, BG, true, 0, 1);
    return right - 26;
}
static void background(const Port& p) {
    std::string f = p.id + "_bg.jpg";
    if (f != bgNow) { bgOld = bgNow; bgNow = f; bgFade = bgOld.empty() ? 1 : 0; }
    if (bgFade < 1 && !bgOld.empty()) image(bgOld, 0, 0, 1280, 720);
    image(bgNow, 0, 0, 1280, 720, bgFade);
    bgFade = std::min(1.f, bgFade + .09f);
}
static void drawHome() {
    const Port& p = cur(); Rail& r = rails[rail];
    background(p);
    Tex& art = pic(p.id + "_art");
    if (art.w > 1) { float ax = 1216 - art.w, ay = 34 + (300 - art.h) / 2.f; box(ax + 8, ay + 10, art.w, art.h, {0, 0, 0, 255}, 90); image(p.id + "_art", ax, ay, art.w, art.h, bgFade); }
    put("Cais", 64, 26, 30, INK, true);
    int y = 92;
    y += put(p.title, 64, y, 54, INK, true, art.w > 1 ? 1100 - art.w : 760) + 2;
    put(p.by, 64, y, 22, DIM); y += 38;
    badges(p, 64, y); y += 42;
    if (y < 280) put(p.desc, 64, y, 22, INK, false, 640);
    int x = 64;
    for (size_t i = 0; i < rails.size(); i++) {
        bool on = (int)i == rail; int w = width(rails[i].name, 24, true);
        put(rails[i].name, x, 356, 24, on ? INK : DIM, true);
        if (on) rbox(x, 390, w, 5, 2, HOT);
        hits.push_back({{x - 10, 344, w + 20, 54}, [i] { rail = (int)i; }});
        x += w + 38;
    }
    float want = std::max(0.f, std::min(r.sel * 184.f - 400, r.items.size() * 184.f - 1152 - 16));
    if ((int)r.items.size() <= 6) want = 0;
    r.scroll += (want - r.scroll) * .22f;
    for (int pass = 0; pass < 2; pass++)
        for (size_t i = 0; i < r.items.size(); i++) {
            bool on = (int)i == r.sel; if (on != (pass == 1)) continue;
            float cx = 64 + i * 184 - r.scroll, cy = 422, w = 168, h = 224;
            if (cx > 1290 || cx + w < -10) continue;
            const Port& q = ports[r.items[i]];
            if (on) { cx -= 6; cy -= 8; w += 12; h += 16; box(cx - 4, cy - 4, w + 8, h + 8, INK); }
            image(q.id + ".png", cx, cy, w, h, on ? 1 : .8f);
            if (installed[q.id].present) { rbox(cx + w - 34, cy + 8, 26, 26, 13, OKC); put("✓", (int)(cx + w - 21), (int)cy + 9, 18, BG, true, 0, 1); }
            hits.push_back({{(int)cx, (int)cy, (int)w, (int)h}, [i, on] { if (on) openDetail(); else rails[rail].sel = (int)i; }});
        }
    SDL_LockMutex(mtx); std::string msg = resultText; SDL_UnlockMutex(mtx);
    if (!msg.empty()) put(msg, 64, 677, 20, resultOk ? OKC : HOT);
    int e = hint("A", "Abrir", 1216); e = hint("X", "Buscar", e); e = hint("Y", "Capas", e);
    if (!query.empty()) e = hint("B", "Limpar busca", e);
    e = hint("L R", "Seção", e); hint("+", "Sair", e);
}
static std::string mb(long long b) { char t[32]; snprintf(t, 32, b < 10000000 ? "%.1f MB" : "%.0f MB", b / 1048576.0); std::string s = t; std::replace(s.begin(), s.end(), '.', ','); return s; }
static void drawDetail() {
    const Port p = cur(); Release r = release(p.id); Installed& in = installed[p.id];
    background(p);
    box(0, 0, 1280, 720, BG, 150);
    image(p.id + ".png", 64, 96, 330, 440);
    int x = 438, y = 88;
    y += put(p.title, x, y, 44, INK, true, 778) + 4;
    std::string line = p.by;
    if (p.kind != "guide") line += !r.done ? "  ·  Consultando a versão" : r.error.empty() ? "  ·  " + r.version + "  ·  " + mb(r.size) : "";
    put(line, x, y, 22, DIM, false, 778); y += 38;
    badges(p, x, y); y += 46;
    y += put(p.desc, x, y, 23, INK, false, 760) + 20;
    put(p.kind == "guide" ? "Como configurar" : "Do que você precisa", x, y, 24, INK, true); y += 34;
    y += put(p.need, x, y, 21, INK, false, 760) + 10;
    if (p.full) y += put("Abra o Homebrew Menu segurando R ao iniciar um jogo. Pelo Álbum falta memória para este port.", x, y, 21, DIM, false, 760) + 10;
    if (p.kind == "guide") put("O Cais não baixa este jogo.", x, y, 21, DIM, false, 760);
    SDL_LockMutex(mtx); std::string stage = stageText, msg = resultText; bool good = resultOk; SDL_UnlockMutex(mtx);
    int e = 1216;
    if (busy) {
        int v = g_progress;
        put(g_cancel ? "Cancelando" : stage, x, 556, 24, INK, true);
        put(std::to_string(v / 10) + "%", 1216, 556, 24, INK, true, 0, 2);
        rbox(x, 594, 778, 16, 8, {92, 74, 67, 255});
        if (v > 20) rbox(x, 594, 778.f * v / 1000, 16, 8, HOT);
        hint("B", "Cancelar", e);
    } else {
        std::string m = msg.empty() && r.done ? r.error : msg;
        bool okm = !msg.empty() && good;
        if (m.empty() && in.tracked && r.done && !in.partial) { m = in.version == r.version ? "Você tem a versão mais nova." : "Instalado: " + in.version + ". Há uma versão nova."; okm = true; }
        if (!m.empty()) put(m, x, 548, 21, okm ? OKC : HOT, false, 778);
        auto b = buttons(p, r); button = std::max(0, std::min(button, (int)b.size() - 1));
        int bx = x;
        for (size_t i = 0; i < b.size(); i++) {
            bool on = (int)i == button; int w = width(b[i].label, 24, true) + 52;
            rbox(bx, 584, w, 56, 10, on ? HOT : SDL_Color{92, 74, 67, 255});
            put(b[i].label, bx + w / 2, 597, 24, on ? BG : INK, true, 0, 1);
            int a = b[i].act; hits.push_back({{bx, 584, w, 56}, [i, a] { button = (int)i; act(a); }});
            bx += w + 14;
        }
        if (!b.empty()) e = hint("A", "Escolher", e);
        hint("B", "Voltar", e);
        hits.push_back({{1080, 660, 200, 60}, [] { press(B); }});
    }
    if (confirm) {
        hits.clear();
        box(0, 0, 1280, 720, BG, 190);
        rbox(300, 236, 680, 248, 14, INK);
        put("Remover " + p.title + "?", 340, 268, 30, BG, true, 600);
        put("Só os arquivos que o Cais instalou serão apagados. Saves e arquivos do jogo ficam.", 340, 316, 22, {80, 62, 56, 255}, false, 600);
        rbox(340, 404, 210, 52, 10, HOT); put("A  Remover", 445, 416, 22, BG, true, 0, 1);
        rbox(566, 404, 210, 52, 10, {92, 74, 67, 255}); put("B  Cancelar", 671, 416, 22, INK, true, 0, 1);
        hits.push_back({{340, 404, 210, 52}, [] { press(A); }}); hits.push_back({{566, 404, 210, 52}, [] { press(B); }});
    }
}
static void frame() {
    if (changed.exchange(false)) { std::string id = cur().id; keepAwake(false); rebuild();
        if (cur().id != id) for (size_t i = 0; i < rails.size(); i++) for (size_t j = 0; j < rails[i].items.size(); j++) if (ports[rails[i].items[j]].id == id) { rail = (int)i; rails[i].sel = (int)j; } }
    SDL_LockMutex(mtx); std::vector<std::string> fresh; fresh.swap(coverNew); SDL_UnlockMutex(mtx);
    for (auto& id : fresh) for (const char* k : {".png", "_bg.jpg", "_art"}) { auto i = pics.find(id + k); if (i != pics.end()) { SDL_DestroyTexture(i->second.t); pics.erase(i); } }
    hits.clear();
    SDL_SetRenderDrawColor(ren, BG.r, BG.g, BG.b, 255); SDL_RenderClear(ren);
    if (ports.empty()) put("Não foi possível abrir o catálogo. Reinstale o Cais.", 64, 320, 28, INK, true);
    else if (detail) drawDetail(); else drawHome();
    trimTexts(); trimPics();
}
static void tap(int x, int y) {
    SDL_Point pt{x, y};
    for (size_t i = hits.size(); i-- > 0;) if (SDL_PointInRect(&pt, &hits[i].r)) { auto f = hits[i].f; f(); return; }
}

int main(int, char**) {
#ifdef __SWITCH__
    romfsInit(); socketInitializeDefault();
    PadState pad; padConfigureInput(1, HidNpadStyleSet_NpadStandard); padInitializeDefault(&pad); hidInitializeTouchScreen();
    bool touching = false; Uint32 repeatAt = 0;
#else
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (getenv("CAIS_ROOT")) ROOT = getenv("CAIS_ROOT");
    RES = getenv("CAIS_RES") ? getenv("CAIS_RES") : "romfs";
#endif
    curl_global_init(CURL_GLOBAL_DEFAULT);
    SDL_Init(SDL_INIT_VIDEO); TTF_Init(); IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    SDL_Window* win = SDL_CreateWindow("Cais", 0, 0, 1280, 720, 0);
#ifdef __SWITCH__
    ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
#else
    ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
#endif
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    mtx = SDL_CreateMutex(); cond = SDL_CreateCond();
    SDL_Thread* th = SDL_CreateThreadWithStackSize(worker, "worker", 512 * 1024, nullptr);
    ports = loadCatalog(RES + "/catalog.json", railNames);
    if (!ports.empty()) { rebuild(); prepareCoverDir(ports); startCovers(ports); }
#ifdef __SWITCH__
    while (appletMainLoop() && running) {
        padUpdate(&pad);
        u64 d = padGetButtonsDown(&pad), h = padGetButtons(&pad); int k = 0;
        const struct { u64 b; int k; } map[] = {{HidNpadButton_AnyUp, UP}, {HidNpadButton_AnyDown, DOWN}, {HidNpadButton_AnyLeft, LEFT}, {HidNpadButton_AnyRight, RIGHT}, {HidNpadButton_A, A}, {HidNpadButton_B, B}, {HidNpadButton_X, X}, {HidNpadButton_Y, Y}, {HidNpadButton_L, L}, {HidNpadButton_R, R}, {HidNpadButton_Plus, PLUS}};
        for (auto& m : map) if (d & m.b) k |= m.k;
        Uint32 now = SDL_GetTicks();
        if (k) repeatAt = now + 380;
        else if ((h & (HidNpadButton_AnyLeft | HidNpadButton_AnyRight)) && now > repeatAt) { k = h & HidNpadButton_AnyLeft ? LEFT : RIGHT; repeatAt = now + 110; }
        HidTouchScreenState ts{}; hidGetTouchScreenStates(&ts, 1);
        if (!ports.empty()) { if (k) press(k); if (ts.count && !touching) tap(ts.touches[0].x, ts.touches[0].y); }
        else if (k & (PLUS | B)) running = false;
        touching = ts.count > 0;
        SDL_Event ev; while (SDL_PollEvent(&ev)) {}
        frame(); SDL_RenderPresent(ren);
    }
#else
    // roteiro de teste: "right,a,wait:1500,idle,tap:300:500,shot:x.bmp"
    std::map<std::string, int> keys{{"up", UP}, {"down", DOWN}, {"left", LEFT}, {"right", RIGHT}, {"a", A}, {"b", B}, {"x", X}, {"y", Y}, {"l", L}, {"r", R}, {"plus", PLUS}};
    std::stringstream ss(getenv("CAIS_SCRIPT") ? getenv("CAIS_SCRIPT") : ""); std::string c;
    auto spin = [&](int n) { for (int i = 0; i < n; i++) { frame(); SDL_RenderPresent(ren); } };
    spin(2);
    while (running && std::getline(ss, c, ',')) {
        if (keys.count(c)) press(keys[c]);
        else if (c.rfind("wait:", 0) == 0) SDL_Delay(atoi(c.c_str() + 5));
        else if (c == "idle") { Uint32 t = SDL_GetTicks(); while ((busy || !release(cur().id).done) && SDL_GetTicks() - t < 120000) SDL_Delay(50); }
        else if (c == "capas") { Uint32 t = SDL_GetTicks(); while (coverBusy && SDL_GetTicks() - t < 60000) SDL_Delay(50); }
        else if (c.rfind("tap:", 0) == 0) { int x, y; if (sscanf(c.c_str(), "tap:%d:%d", &x, &y) == 2) tap(x, y); }
        else if (c.rfind("shot:", 0) == 0) {
            spin(40);
            SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, 1280, 720, 32, SDL_PIXELFORMAT_ARGB8888);
            frame(); SDL_RenderReadPixels(ren, nullptr, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch); SDL_SaveBMP(s, c.c_str() + 5); SDL_FreeSurface(s);
        }
        spin(1);
        if (!ports.empty()) { SDL_LockMutex(mtx); printf("%-14s %s | %s | %s\n", c.c_str(), cur().id.c_str(), detail ? "detalhe" : rails[rail].name.c_str(), resultText.c_str()); SDL_UnlockMutex(mtx); }
    }
    if (!launch.empty()) printf("abrir %s\n", launch.c_str());
#endif
    SDL_LockMutex(mtx); quitting = true; g_cancel = true; SDL_CondSignal(cond); SDL_UnlockMutex(mtx);
    coverStop = true;
    SDL_WaitThread(th, nullptr);
    if (coverThread) SDL_WaitThread(coverThread, nullptr);
    keepAwake(false);
    for (auto& i : texts) SDL_DestroyTexture(i.second.t);
    for (auto& i : pics) SDL_DestroyTexture(i.second.t);
    for (auto& f : fonts) if (f.second) TTF_CloseFont(f.second);
    SDL_DestroyRenderer(ren); SDL_DestroyWindow(win); IMG_Quit(); TTF_Quit(); SDL_Quit(); curl_global_cleanup();
#ifdef __SWITCH__
    if (!launch.empty()) envSetNextLoad(launch.c_str(), ("\"" + launch + "\"").c_str());
    socketExit(); romfsExit();
#endif
    return 0;
}
