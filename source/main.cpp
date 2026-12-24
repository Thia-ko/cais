// Cais: catálogo de ports para Nintendo Switch.
#include "core.hpp"
#include "sound.hpp"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <algorithm>
#include <cmath>
#include <ctime>
#include <curl/curl.h>
#include <deque>
#include <sstream>
#include <sys/stat.h>
#ifdef __SWITCH__
#include <switch.h>
#endif
#ifdef _WIN32
#include <direct.h>
#endif

enum { UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8, A = 16, B = 32, X = 64, Y = 128, L = 256, R = 512, PLUS = 1024, MINUS = 2048 };
static const SDL_Color INK{255, 255, 255, 255}, DIM{206, 214, 224, 255}, BG{12, 14, 20, 255}, HOT{255, 138, 110, 255}, OKC{150, 236, 190, 255};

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
    float k = std::min({440.f / c->w, 330.f / c->h, 1.7f});
    SDL_Surface* out = resized(c, {0, 0, c->w, c->h}, std::max(2, (int)(c->w * k)), std::max(2, (int)(c->h * k)));
    SDL_FreeSurface(c);
    return out;
}
static SDL_Surface* miniature(const std::string& id) {  // para a lista, já no tamanho certo
    SDL_Surface* c = realCover(id); SDL_Surface* t = c ? coverTile(c) : openImage(RES + "/art/" + id + ".png");
    if (c) SDL_FreeSurface(c);
    if (!t) return nullptr;
    SDL_Surface* out = resized(t, {0, 0, t->w, t->h}, 120, 160);
    SDL_FreeSurface(t);
    return out;
}
static Tex& pic(const std::string& file) {
    Tex& t = pics[file];
    t.used = SDL_GetTicks();
    if (!t.t) {
        size_t bg = file.find("_bg."), art = file.find("_art"), mini = file.find("_min");
        SDL_Surface* s = nullptr;
        if (mini != std::string::npos) s = miniature(file.substr(0, mini));
        else if (file.rfind("c_", 0) == 0) s = nullptr;
        else if (art != std::string::npos) s = boxArt(file.substr(0, art));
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
static void startRemove(const Port& p, const std::string& at, bool keep) {
    busy = true; g_cancel = false; g_progress = 0; resultText.clear(); stageText = "Removendo";
    push([p, at, keep] { finish(removePort(p, at, keep), keep ? "Port removido. Seus saves e arquivos do jogo ficaram no cartão." : "Port e dados apagados."); });
}

// ---------------------------------------------------------------- estado
struct Rail { std::string name; std::vector<int> items; int sel = 0; float pos = 0; std::string icon, year; SDL_Color color{40, 60, 90, 255}; };
static std::vector<Port> ports; static std::vector<std::string> railNames;
static std::map<std::string, Installed> installed; static std::map<std::string, int> fileState; static std::map<std::string, size_t> saveCount;
static std::vector<Rail> rails;
static bool blocks = true;  // visual de blocos; o de ondas continua em Opções
static int rail = 0, button = 0; static bool detail = false, confirm = false, running = true;
static float railPos = -1, artFade = 0; static std::string artNow, query, launch;
static Uint32 artAt = 0, introAt = 0; static bool intro = false, typing = false, keyboard = false;
enum { NONE, OPTIONS, PERF, PREP, TUNE, SAVES, SHORTCUT };  // painel lateral
static int panel = NONE, panelFrom = NONE, panelSel = 0; static float panelIn = 0;
struct Hit { SDL_Rect r; std::function<void()> f; };
static std::vector<Hit> hits;

static std::string fold(const std::string& s) { std::string o; for (unsigned char c : s) o += (char)tolower(c); return o; }
static void rebuild() {
    std::string keep = rails.empty() ? "" : rails[rail].name;
    std::map<std::string, int> sel; for (auto& r : rails) sel[r.name] = r.sel;
    auto elsewhere = scanSwitch(ports);
    for (auto& p : ports) {
        Installed in = readInstalled(p); in.at = p.nro;
        auto f = elsewhere.find(p.id);
        if (!in.present && f != elsewhere.end()) { in.present = in.outside = true; in.at = f->second; }
        installed[p.id] = in;
        saveCount[p.id] = in.present ? findSaves(p, in.at).size() : 0;
        fileState[p.id] = in.present ? checkFiles(p, in.at) : -1;
    }
    rails.clear();
    auto add = [&](const std::string& spec, std::function<bool(const Port&)> f) {  // nome|ícone|ano|cor
        std::stringstream ss(spec); std::string n, hex; Rail r;
        std::getline(ss, n, '|'); std::getline(ss, r.icon, '|'); std::getline(ss, r.year, '|'); std::getline(ss, hex, '|');
        unsigned v = 0; if (sscanf(hex.c_str(), "#%x", &v) == 1) r.color = {(Uint8)(v >> 16), (Uint8)(v >> 8), (Uint8)v, 255};
        r.name = n;
        for (size_t i = 0; i < ports.size(); i++) if (f(ports[i])) r.items.push_back((int)i);
        r.sel = std::min(sel[n], (int)r.items.size() - 1); r.pos = (float)r.sel;
        if (!r.items.empty()) rails.push_back(r);
    };
    if (!query.empty()) add("Busca|busca||#3d4658", [&](const Port& p) { return fold(p.title + " " + p.by + " " + p.rail + " " + p.series + " " + p.desc).find(fold(query)) != std::string::npos; });
    // Favoritos: os mais baixados pela comunidade (contagem da versão de Switch), do mais baixado para o menos
    std::vector<int> top; for (size_t i = 0; i < ports.size(); i++) if (ports[i].downloads > 0) top.push_back((int)i);
    std::stable_sort(top.begin(), top.end(), [](int a, int b) { return ports[a].downloads > ports[b].downloads; });
    if (top.size() > 8) top.resize(8);
    add("Favoritos|fav||#8a6a1f", [&](const Port& p) { for (int i : top) if (ports[i].id == p.id) return true; return false; });
    if (!rails.empty() && rails.back().name == "Favoritos") { rails.back().items = top; rails.back().sel = std::min(rails.back().sel, (int)top.size() - 1); rails.back().pos = (float)rails.back().sel; }
    add("Instalados|inst||#2c6a5c", [&](const Port& p) { return installed[p.id].tracked || installed[p.id].present; });
    add("Saves|saves||#3a4f7a", [&](const Port& p) { return saveCount[p.id] > 0; });
    for (auto& n : railNames) { std::string name = n.substr(0, n.find('|')); add(n, [&](const Port& p) { return p.rail == name; }); }
    int found = -1, first = 0;
    for (size_t i = 0; i < rails.size(); i++) { if (rails[i].name == keep) found = (int)i; if (rails[i].name == "Favoritos") first = (int)i; }
    rail = found >= 0 ? found : first;
}
static const Port& cur() { return ports[rails[rail].items[rails[rail].sel]]; }
struct Btn { std::string label; int act; };  // 0 espera 1 abrir 2 instalar 3 remover 4 tentar de novo 5 desempenho 6 preparar 7 buscar 8 capas 9 som
static std::vector<Btn> infoButtons(const Port& p) {
    std::vector<Btn> b;
    if (!p.perf.empty()) b.push_back({"Desempenho", 5});
    if (!p.need.empty() && p.kind == "guide") b.push_back({"Como gerar o jogo", 6});  // nos outros, o que falta aparece na própria tela
    if (p.kind != "guide" || !p.clocks.empty()) b.push_back({"Ajustes", 10});
    if (p.kind != "guide" && installed[p.id].present) b.push_back({"Saves", 12});
    return b;
}
static std::vector<Btn> buttons(const Port& p, const Release& r) {
    std::vector<Btn> b;
    if (busy) return b;
    if (p.kind != "guide") {
        Installed& in = installed[p.id]; bool has = in.present && !in.partial;
        if (has) b.push_back({"Abrir", 1});
        if (!r.done) b.push_back({"Consultando a versão", 0});  // guarda o lugar, para a lista não pular
        else if (!r.error.empty()) b.push_back({"Tentar de novo", 4});
        else if (!has) b.push_back({in.partial ? "Instalar de novo" : "Instalar", 2});
        else if (in.outside) {}  // instalado por outro app: o Cais não mexe
        else if (!in.tracked || in.version != r.version) b.push_back({in.tracked ? "Atualizar" : "Reinstalar pelo Cais", 2});
        if (in.tracked || in.outside) b.push_back({"Remover", 3});
    }
    for (auto& i : infoButtons(p)) b.push_back(i);
    return b;
}
static bool clocksRaised();
static std::vector<Btn> options() {
    auto b = infoButtons(cur());
    if (cur().kind != "guide" && installed[cur().id].present) b.push_back({"Atalho na tela inicial", 13});
    b.push_back({query.empty() ? "Buscar jogo" : "Nova busca", 7}); b.push_back({"Recarregar capas", 8});
    b.push_back({soundMuted() ? "Som: desligado" : "Som: ligado", 9});
    b.push_back({blocks ? "Visual: blocos" : "Visual: ondas", 14});
    if (clocksRaised()) b.push_back({"Voltar clocks ao normal", 11});
    return b;
}
static void search(); static void toggleSound(); static void reloadCovers();
// ---------------------------------------------------------------- overclock pelo sys-clk
// O Cais só liga um ajuste temporário; ele some quando o Cais abre de novo ou o console reinicia.
#ifdef __SWITCH__
static Service sysclk;
static bool sysclkRunning() {  // pedir um serviço que não existe trava; o sys-clk faz este teste antes
    Handle h; SmServiceName n = smEncodeName("sys:clk");
    bool running = R_FAILED(smRegisterService(&h, n, false, 1));
    if (!running) { smUnregisterService(n); svcCloseHandle(h); }
    return running;
}
static bool clocksAvailable() { return serviceIsActive(&sysclk) || (sysclkRunning() && R_SUCCEEDED(smGetService(&sysclk, "sys:clk"))); }
static bool setClock(u32 module, u32 mhz) { struct { u32 module, hz; } a{module, mhz * 1000000}; return R_SUCCEEDED(serviceDispatchIn(&sysclk, 8, a)); }
#else
static bool clocksAvailable() { return getenv("CAIS_SYSCLK") != nullptr; }
static bool setClock(unsigned module, unsigned mhz) { printf("sys-clk %s=%u\n", module == 0 ? "cpu" : module == 1 ? "gpu" : "mem", mhz); return true; }
#endif
static std::string raisedFlag() { return ROOT + "/config/cais/overclock-ligado"; }
static bool clocksRaised() { if (FILE* f = fopen(raisedFlag().c_str(), "rb")) { fclose(f); return true; } return false; }
static bool setClocks(unsigned cpu, unsigned gpu, unsigned mem) {
    if (!clocksAvailable()) return false;
    bool ok = setClock(0, cpu) && setClock(1, gpu) && setClock(2, mem);
    if (cpu || gpu || mem) { if (FILE* f = fopen(raisedFlag().c_str(), "wb")) fclose(f); } else remove(raisedFlag().c_str());
    return ok;
}
struct Preset { std::string key, label; unsigned cpu, gpu, mem; };
static std::vector<Preset> ocPresets(const Port& p) {
    std::vector<Preset> v{{"", "Desligado", 0, 0, 0}, {"leve", "Leve", 1428, 460, 1600}, {"forte", "Forte", 1785, 614, 1600}};
    unsigned c = 0, g = 0, m = 0;
    if (sscanf(p.clocks.c_str(), "%u|%u|%u", &c, &g, &m) == 3) v.push_back({"guia", "Do guia", c, g, m});
    return v;
}
static int ocIndex(const Port& p) { auto v = ocPresets(p); std::string k = readSetting(p.id, "overclock"); for (size_t i = 0; i < v.size(); i++) if (v[i].key == k) return (int)i; return 0; }
static std::string tuneText;
static std::vector<Btn> tuneRows(const Port& p) {
    auto oc = ocPresets(p)[ocIndex(p)]; std::vector<Btn> b;
    b.push_back({"Overclock: " + oc.label, 20});
    auto g = gfxNames(p);
    if (!g.empty() && installed[p.id].present) { std::string n = readSetting(p.id, "graficos"); b.push_back({"Gráficos: " + (n.empty() ? std::string("sem mudança") : n), 21}); }
    if (p.kind == "guide" && oc.cpu) b.push_back({"Ligar o overclock agora", 22});
    return b;
}
static void tuneAct(const Port& p, int a) {
    if (a == 20) {
        auto v = ocPresets(p); int i = (ocIndex(p) + 1) % (int)v.size();
        writeSetting(p.id, "overclock", v[i].key);
        tuneText = !v[i].cpu ? "Sem overclock para este jogo." : !clocksAvailable() ? "O sys-clk não está rodando. Instale ou ative o sys-clk para usar o overclock." :
                   "CPU " + std::to_string(v[i].cpu) + ", GPU " + std::to_string(v[i].gpu) + ", RAM " + std::to_string(v[i].mem) + " MHz. " +
                   (p.kind == "guide" ? "Use “Ligar o overclock agora” antes de abrir o jogo." : "Liga quando você abrir o port pelo Cais.");
        soundPlay(SND_MOVE);
    }
    if (a == 21) {
        auto g = gfxNames(p); std::string n = readSetting(p.id, "graficos"); int i = 0;
        for (size_t k = 0; k < g.size(); k++) if (g[k] == n) i = ((int)k + 1) % (int)g.size();
        std::string e = applyGfx(p, installed[p.id].at, i);
        if (e.empty()) { writeSetting(p.id, "graficos", g[i]); tuneText = "Gravado na configuração do port. Vale na próxima vez que ele abrir."; soundPlay(SND_OK); }
        else { tuneText = e; soundPlay(SND_ERROR); }
    }
    if (a == 22) {
        auto oc = ocPresets(p)[ocIndex(p)];
        if (setClocks(oc.cpu, oc.gpu, oc.mem)) { tuneText = "Overclock ligado. Volta ao normal quando você abrir o Cais de novo ou reiniciar o console."; soundPlay(SND_DONE); }
        else { tuneText = "O sys-clk não está rodando. Instale ou ative o sys-clk para usar o overclock."; soundPlay(SND_ERROR); }
    }
}
static std::string savesText; static bool restoreArmed = false;
static std::string niceStamp(const std::string& s) {  // 2026-12-21_201530 -> 21/12/2026 20:15
    if (s.size() < 15) return s;
    return s.substr(8, 2) + "/" + s.substr(5, 2) + "/" + s.substr(0, 4) + " " + s.substr(11, 2) + ":" + s.substr(13, 2);
}
static std::vector<Btn> saveRows(const Port& p) {
    std::vector<Btn> b; auto k = saveBackups(p.id);
    if (saveCount[p.id]) b.push_back({"Fazer uma cópia agora", 30});
    if (!k.empty()) b.push_back({restoreArmed ? "A de novo para restaurar" : "Restaurar cópia de " + niceStamp(k[0]), 31});
    return b;
}
static void saveAct(const Port& p, int a) {
    const std::string at = installed[p.id].at;
    if (a == 30) { std::string n, e = backupSaves(p, at, &n); restoreArmed = false;
        savesText = e.empty() ? "Cópia feita em /config/cais/saves/" + p.id + "/" + n + "." : e; soundPlay(e.empty() ? SND_DONE : SND_ERROR); }
    if (a == 31) {
        if (!restoreArmed) { restoreArmed = true; savesText = "Os saves de agora serão trocados pelos da cópia. Antes disso o Cais guarda uma cópia dos atuais."; soundPlay(SND_MOVE); return; }
        restoreArmed = false; std::string e = restoreSaves(p, at, saveBackups(p.id)[0]);
        savesText = e.empty() ? "Saves restaurados." : e; soundPlay(e.empty() ? SND_DONE : SND_ERROR);
    }
}
static void openPanel(int which) { panelFrom = panel; panel = which; if (which == OPTIONS || which == TUNE) panelSel = 0; if (which == TUNE) tuneText.clear(); if (which == SAVES) { savesText.clear(); restoreArmed = false; panelSel = 0; } if (panelFrom == NONE) panelIn = 0; }
static void act(int a) {
    const Port p = cur();
#ifdef __SWITCH__
    if (a == 1) {
        auto oc = ocPresets(p)[ocIndex(p)];
        if (oc.cpu) setClocks(oc.cpu, oc.gpu, oc.mem);
        launch = ROOT + installed[p.id].at; running = false;
    }
#else
    if (a == 1) { SDL_LockMutex(mtx); resultText = "No computador dá para ver e baixar. Para jogar, abra no Switch."; resultOk = false; SDL_UnlockMutex(mtx); launch = ROOT + installed[p.id].at; auto oc = ocPresets(p)[ocIndex(p)]; if (oc.cpu) setClocks(oc.cpu, oc.gpu, oc.mem); }
#endif
    if (a == 2) startInstall(p, release(p.id));
    if (a == 3) confirm = true;
    if (a == 4) lookup(p);
    if (a == 5) openPanel(PERF);
    if (a == 6) openPanel(PREP);
    if (a == 7) { panel = NONE; search(); }
    if (a == 8) { panel = NONE; reloadCovers(); }
    if (a == 9) toggleSound();
    if (a == 10) openPanel(TUNE);
    if (a == 14) {
        blocks = !blocks; railPos = -1; soundPlay(SND_OK);
        std::string fl = ROOT + "/config/cais/visual-ondas";
        if (blocks) remove(fl.c_str()); else if (FILE* h = fopen(fl.c_str(), "wb")) fclose(h);
    }
    if (a == 12) openPanel(SAVES);
    if (a == 13) openPanel(SHORTCUT);
    if (a == 11) { setClocks(0, 0, 0); soundPlay(SND_OK); SDL_LockMutex(mtx); resultText = "Clocks de volta ao normal"; resultOk = true; SDL_UnlockMutex(mtx); }
}
static std::string o2nHave, o2nLatest; static bool o2nAsked = false;  // Ounce2NX: o do cartão e o mais novo (protegido por mtx)
static void openDetail() {
    { const Port& q = cur(); Installed& in = installed[q.id]; fileState[q.id] = in.present ? checkFiles(q, in.at) : -1; }
    if (cur().kind == "guide") {
        o2nHave = nroVersion(ROOT + "/switch/ounce2nx/Ounce2NX.nro");
        if (!o2nAsked) { o2nAsked = true; push([] { std::string t = latestTag("traumzip/Ounce2NX"); SDL_LockMutex(mtx); o2nLatest = t; SDL_UnlockMutex(mtx); }); }
    } detail = true; button = 0; SDL_LockMutex(mtx); resultText.clear(); SDL_UnlockMutex(mtx); lookup(cur()); if (rails[rail].name == "Saves") openPanel(SAVES); }
static void runSearch() {
    rebuild(); railPos = -1;
    if (query.empty()) return;
    if (rails[0].name == "Busca") { rail = 0; soundPlay(SND_OK); return; }
    SDL_LockMutex(mtx); resultText = "Nada encontrado para “" + query + "”."; resultOk = false; SDL_UnlockMutex(mtx);
    query.clear(); soundPlay(SND_ERROR);
}
static void search() {
#ifdef __SWITCH__
    SwkbdConfig k; char out[64] = "";
    if (R_FAILED(swkbdCreate(&k, 0))) return;
    swkbdConfigMakePresetDefault(&k); swkbdConfigSetGuideText(&k, "Nome do jogo"); swkbdConfigSetInitialText(&k, query.c_str());
    swkbdConfigSetStringLenMax(&k, 40);
    bool ok = R_SUCCEEDED(swkbdShow(&k, out, sizeof out)); swkbdClose(&k);
    if (!ok) return;
    query = out;
#else
    if (keyboard) { typing = true; query.clear(); SDL_StartTextInput(); return; }
    query = query.empty() ? (getenv("CAIS_QUERY") ? getenv("CAIS_QUERY") : "zelda") : "";
#endif
    runSearch();
}
static void toggleSound() {
    soundMute(!soundMuted());
    std::string f = ROOT + "/config/cais/mudo";
    if (soundMuted()) { if (FILE* h = fopen(f.c_str(), "wb")) fclose(h); } else { remove(f.c_str()); soundPlay(SND_OK); }
}
static void reloadCovers() {
    for (auto& i : pics) SDL_DestroyTexture(i.second.t);
    pics.clear(); prepareCoverDir(ports); startCovers(ports); soundPlay(SND_OK);
    SDL_LockMutex(mtx); resultText = "Capas recarregadas"; resultOk = true; SDL_UnlockMutex(mtx);
}
static void press(int k) {
    if (intro) { intro = false; return; }
    if (confirm) {
        if (k & (A | Y)) { confirm = false; button = 0; soundPlay(SND_OK); startRemove(cur(), installed[cur().id].at, !(k & Y)); }
        else if (k & B) { confirm = false; soundPlay(SND_BACK); }
        return;
    }
    if (panel == OPTIONS) {
        auto b = options(); int was = panelSel, n = (int)b.size();
        if (k & UP) panelSel = std::max(0, panelSel - 1);
        if (k & DOWN) panelSel = std::min(n - 1, panelSel + 1);
        if (panelSel != was) soundPlay(SND_MOVE);
        if (k & A) { if (b[panelSel].act != 9 && b[panelSel].act != 8) soundPlay(SND_OK); act(b[panelSel].act); }
        else if (k & (B | X)) { panel = NONE; soundPlay(SND_BACK); }
        return;
    }
    if (panel == SAVES) {
        auto b = saveRows(cur()); int was = panelSel;
        if (k & UP) panelSel = std::max(0, panelSel - 1);
        if (k & DOWN) panelSel = std::max(0, std::min((int)b.size() - 1, panelSel + 1));
        if (panelSel != was) { soundPlay(SND_MOVE); restoreArmed = false; }
        if ((k & A) && !b.empty()) { saveAct(cur(), b[panelSel].act); rebuild(); }
        else if (k & B) { panel = panelFrom; panelFrom = NONE; soundPlay(SND_BACK); }
        return;
    }
    if (panel == TUNE) {
        auto b = tuneRows(cur()); int was = panelSel;
        if (k & UP) panelSel = std::max(0, panelSel - 1);
        if (k & DOWN) panelSel = std::min((int)b.size() - 1, panelSel + 1);
        if (panelSel != was) soundPlay(SND_MOVE);
        if (k & A) tuneAct(cur(), b[panelSel].act);
        else if (k & B) { panel = panelFrom; panelFrom = NONE; soundPlay(SND_BACK); }
        return;
    }
    if (panel) { if (k & (A | B)) { panel = panelFrom; panelFrom = NONE; soundPlay(SND_BACK); } return; }
    if (detail) {
        auto b = buttons(cur(), release(cur().id)); int was = button;
        if (k & (LEFT | UP)) button = std::max(0, button - 1);
        if (k & (RIGHT | DOWN)) button = std::min(std::max(0, (int)b.size() - 1), button + 1);
        if (button != was) soundPlay(SND_MOVE);
        if ((k & A) && button < (int)b.size() && b[button].act) { soundPlay(SND_OK); act(b[button].act); }
        else if (k & B) { soundPlay(SND_BACK); if (busy) g_cancel = true; else { detail = false; SDL_LockMutex(mtx); resultText.clear(); SDL_UnlockMutex(mtx); } }
        return;
    }
    if (blocks) { int d = k & ~(UP | DOWN | LEFT | RIGHT); if (k & LEFT) d |= UP; if (k & RIGHT) d |= DOWN; if (k & UP) d |= LEFT; if (k & DOWN) d |= RIGHT; k = d; }
    Rail& r = rails[rail]; int wasRail = rail, wasSel = r.sel;
    if (k & (LEFT | RIGHT | UP | DOWN | L | R)) { SDL_LockMutex(mtx); resultText.clear(); SDL_UnlockMutex(mtx); }
    if ((k & UP) && r.sel > 0) r.sel--;
    else if ((k & DOWN) && r.sel + 1 < (int)r.items.size()) r.sel++;
    if ((k & (LEFT | L)) && rail > 0) rail--;
    else if ((k & (RIGHT | R)) && rail + 1 < (int)rails.size()) rail++;
    if (rail != wasRail) soundPlay(SND_CONSOLE); else if (r.sel != wasSel) soundPlay(SND_MOVE);
    if (k & X) { soundPlay(SND_OK); openPanel(OPTIONS); return; }
    if (k & MINUS) toggleSound();
    if (k & Y) reloadCovers();
    if ((k & B) && !query.empty()) { query.clear(); rebuild(); railPos = -1; soundPlay(SND_BACK); return; }
    if (k & A) { soundPlay(SND_OK); openDetail(); }
    if (k & PLUS) running = false;
}

// ---------------------------------------------------------------- telas
static int soft(const std::string& s, int x, int y, int size, SDL_Color c, bool bold = false, int wrap = 0, int align = 0, float alpha = 1) {
    put(s, x + 1, y + 2, size, {0, 0, 0, 255}, bold, wrap, align, alpha * .45f);  // sombra leve, para ler sobre as ondas
    return put(s, x, y, size, c, bold, wrap, align, alpha);
}
static SDL_Color shade(const float* c, float k) { return {(Uint8)std::min(255.f, c[0] * k), (Uint8)std::min(255.f, c[1] * k), (Uint8)std::min(255.f, c[2] * k), 255}; }
// Cor do console, capa desfocada por baixo e faixas de onda em movimento.
static void scene(const Port& p, const Rail& r) {
    static float tint[3] = {-1, -1, -1};
    const float to[3] = {(float)r.color.r, (float)r.color.g, (float)r.color.b};
    for (int i = 0; i < 3; i++) tint[i] = tint[i] < 0 ? to[i] : tint[i] + (to[i] - tint[i]) * .07f;
    if (blocks) {
        SDL_Vertex q[4] = {{{0, 0}, shade(tint, .16f), {0, 0}}, {{1280, 0}, shade(tint, .3f), {0, 0}}, {{0, 720}, shade(tint, .34f), {0, 0}}, {{1280, 720}, shade(tint, .62f), {0, 0}}};
        const int qi[6] = {0, 1, 2, 1, 3, 2};
        SDL_RenderGeometry(ren, nullptr, q, 4, qi, 6);
        if (p.id != artNow) { artNow = p.id; artAt = SDL_GetTicks(); artFade = 0; }
        if (SDL_GetTicks() - artAt > 160 || detail) artFade = std::min(1.f, artFade + .08f);
        if (artFade > 0) image(p.id + "_bg.jpg", 0, 0, 1280, 720, artFade * (detail ? .3f : .42f));
        float t = SDL_GetTicks() / 1000.f;
        auto glow = [&](float cx, float cy, float rx, float ry, SDL_Color c, int a) {  // mancha de luz macia
            const int N = 40; SDL_Vertex v[N + 2]; int ix[N * 3];
            v[0] = {{cx, cy}, {c.r, c.g, c.b, (Uint8)a}, {0, 0}};
            for (int i = 0; i <= N; i++) { float k = 6.2832f * i / N; v[i + 1] = {{cx + rx * std::cos(k), cy + ry * std::sin(k)}, {c.r, c.g, c.b, 0}, {0, 0}}; }
            for (int i = 0; i < N; i++) { ix[i * 3] = 0; ix[i * 3 + 1] = i + 1; ix[i * 3 + 2] = i + 2; }
            SDL_RenderGeometry(ren, nullptr, v, N + 2, ix, N * 3);
        };
        glow(900 + 220 * std::sin(t * .11f), 260 + 60 * std::sin(t * .17f), 760, 420, shade(tint, 1.6f), 70);
        glow(260 + 160 * std::sin(t * .09f + 2), 520, 620, 300, INK, 22);
        auto band = [&](float y0, float y1, int a0, int a1) {
            SDL_Vertex v[4] = {{{0, y0}, {0, 0, 0, (Uint8)a0}, {0, 0}}, {{1280, y0}, {0, 0, 0, (Uint8)a0}, {0, 0}}, {{0, y1}, {0, 0, 0, (Uint8)a1}, {0, 0}}, {{1280, y1}, {0, 0, 0, (Uint8)a1}, {0, 0}}};
            const int bi[6] = {0, 1, 2, 1, 3, 2}; SDL_RenderGeometry(ren, nullptr, v, 4, bi, 6);
        };
        band(0, 210, 150, 0); band(470, 720, 0, 190);
        for (int i = 0; i < 26; i++) {  // poeira de luz
            float sp = 5 + (i * 37 % 9), x = std::fmod(i * 191.7f + t * sp, 1300.f) - 10, y = 120 + std::fmod(i * 97.3f, 520.f) + 12 * std::sin(t * .6f + i);
            float d = 1.5f + i % 3; box(x, y, d, d, INK, 18 + (int)(40 * (.5f + .5f * std::sin(t * 1.3f + i * 1.7f))));
        }
        return;
    }
    SDL_Vertex q[4] = {{{0, 0}, shade(tint, .28f), {0, 0}}, {{1280, 0}, shade(tint, .5f), {0, 0}}, {{0, 720}, shade(tint, .62f), {0, 0}}, {{1280, 720}, shade(tint, 1.05f), {0, 0}}};
    const int qi[6] = {0, 1, 2, 1, 3, 2};
    SDL_RenderGeometry(ren, nullptr, q, 4, qi, 6);
    if (p.id != artNow) { artNow = p.id; artAt = SDL_GetTicks(); artFade = 0; }
    if (SDL_GetTicks() - artAt > 160 || detail) artFade = std::min(1.f, artFade + .08f);  // não carrega a capa grande enquanto passa rápido
    if (artFade > 0) image(p.id + "_bg.jpg", 0, 0, 1280, 720, artFade * .34f);
    const int N = 48; float t = SDL_GetTicks() / 1000.f;
    SDL_Vertex v[(N + 1) * 2]; int ix[N * 6];
    for (int w = 0; w < 4; w++) {
        for (int i = 0; i <= N; i++) {
            float x = 1280.f * i / N;
            float y = 455 + w * 16 + 58 * std::sin(x * .0032f + t * .22f + w * .8f) + 24 * std::sin(x * .0075f - t * .31f + w * 1.7f);
            float h = 70 + 46 * std::sin(x * .0045f + t * .27f + w * 2.1f);
            int a = 34 + (int)(20 * std::sin(x * .006f - t * .4f + w));
            v[i * 2] = {{x, y}, {255, 255, 255, (Uint8)a}, {0, 0}}; v[i * 2 + 1] = {{x, y + h}, {255, 255, 255, 0}, {0, 0}};
        }
        for (int i = 0; i < N; i++) { int b = i * 2, n = i * 6; ix[n] = b; ix[n + 1] = b + 1; ix[n + 2] = b + 2; ix[n + 3] = b + 1; ix[n + 4] = b + 3; ix[n + 5] = b + 2; }
        SDL_RenderGeometry(ren, nullptr, v, (N + 1) * 2, ix, N * 6);
    }
    for (int i = 0; i < 34; i++) {  // brilhos
        float s = 6 + (i * 37 % 11), x = std::fmod(i * 173.3f + t * s, 1300.f) - 10, y = 440 + 90 * std::sin(i * 2.4f + t * .12f) + 30 * std::sin(t * .5f + i);
        float d = 1.5f + i % 3; box(x, y, d, d, INK, 30 + (int)(60 * (.5f + .5f * std::sin(t * 1.4f + i * 1.9f))));
    }
}
static int badge(const std::string& s, int x, int y, SDL_Color bg, SDL_Color fg) {
    int w = width(s, 18, true) + 24;
    rbox(x, y, w, 30, 6, bg, bg.a);
    put(s, x + 12, y + 4, 18, fg, true);
    return w + 10;
}
static void badges(const Port& p, int x, int y) {
    Installed& in = installed[p.id];
    if (in.partial) x += badge("Instalação incompleta", x, y, HOT, BG);
    else if (in.present) x += badge("Instalado", x, y, OKC, BG);
}
static int hint(std::string k, const std::string& s, int right) {
    if (keyboard) { static const std::map<std::string, std::string> pc{{"A", "Enter"}, {"B", "Esc"}, {"X", "O"}}; auto i = pc.find(k); if (i != pc.end()) k = i->second; }
    int w = width(s, 20, false); right -= w; put(s, right, 677, 20, INK);
    int kw = std::max(28, width(k, 18, true) + 18); right -= kw + 8;
    rbox(right, 675, kw, 28, 13, INK); put(k, right + kw / 2, 678, 18, BG, true, 0, 1);
    return right - 26;
}
static SDL_Color hexColor(const std::string& h, SDL_Color d) { unsigned v; return sscanf(h.c_str(), "#%x", &v) == 1 ? SDL_Color{(Uint8)(v >> 16), (Uint8)(v >> 8), (Uint8)v, 255} : d; }
static const float* tint3() { static float t[3]; const SDL_Color& c = rails[rail].color; t[0] = c.r; t[1] = c.g; t[2] = c.b; return t; }
static int hintL(std::string k, const std::string& s, int x) {  // dica com o botão colorido, da esquerda para a direita
    static const std::map<std::string, SDL_Color> col{{"A", {92, 170, 60, 255}}, {"B", {200, 58, 58, 255}}, {"X", {48, 110, 200, 255}}, {"Y", {222, 170, 30, 255}}};
    SDL_Color c = col.count(k) ? col.at(k) : SDL_Color{90, 90, 90, 255};
    if (keyboard) { static const std::map<std::string, std::string> pc{{"A", "Enter"}, {"B", "Esc"}, {"X", "O"}, {"L", "Q"}, {"R", "E"}}; auto i = pc.find(k); if (i != pc.end()) k = i->second; }
    int kw = std::max(30, width(k, 18, true) + 16);
    rbox(x, 672, kw, 30, 15, c); put(k, x + kw / 2, 676, 18, INK, true, 0, 1);
    x += kw + 10; soft(s, x, 674, 22, INK); return x + width(s, 22, false) + 30;
}
static std::string tileLabel(const Port& q) {
    Installed& in = installed[q.id];
    if (in.partial) return "INCOMPLETO";
    if (in.present && fileState[q.id] == 0) return "FALTA O JOGO";
    if (in.present) return "INSTALADO";
    if (q.kind == "guide") return "GUIA";
    std::string s; for (unsigned char c : q.rail) s += (char)toupper(c);
    return s;
}
static void drawTiles() {
    const Port& p = cur(); Rail& r = rails[rail];
    scene(p, r);
    if (railPos < 0) railPos = (float)rail;
    railPos += (rail - railPos) * .2f; r.pos += (r.sel - r.pos) * .22f;
    if (std::fabs(rail - railPos) < .003f) railPos = (float)rail;
    if (std::fabs(r.sel - r.pos) < .003f) r.pos = (float)r.sel;
    rbox(64, 36, 30, 30, 8, shade(tint3(), 2.f)); put("C", 79, 37, 22, INK, true, 0, 1);
    soft("Cais", 104, 34, 26, INK, true);
    time_t now = time(nullptr); char clock[32] = "";
    if (tm* l = localtime(&now)) strftime(clock, sizeof clock, "%d/%m  %H:%M", l);
    soft(clock, 1216, 36, 22, INK, false, 0, 2);
    // abas: a escolhida sempre na mesma posição, as seguintes ao lado
    std::vector<float> at(rails.size()); float acc = 0;
    for (size_t i = 0; i < rails.size(); i++) { at[i] = acc; acc += width(fold(rails[i].name), 38, false) + 42; }
    int lo = (int)std::floor(railPos), hi = std::min(lo + 1, (int)rails.size() - 1); float fr = railPos - lo;
    float shift = at[std::max(0, lo)] * (1 - fr) + at[std::max(0, hi)] * fr;
    for (size_t i = 0; i < rails.size(); i++) {
        float x = 150 + at[i] - shift; std::string n = fold(rails[i].name);
        if (x > 1290) break;
        float a = (int)i == rail ? 1 : x < 150 ? std::max(0.f, .5f + (x - 150) / 260) : .5f;
        if (a <= .02f) continue;
        soft(n, (int)x, 108, 38, INK, (int)i == rail, 0, 0, a);
        if ((int)i == rail) rbox(x, 160, width(n, 38, true), 4, 2, shade(tint3(), 1.9f));
        hits.push_back({{(int)x, 108, width(n, 38, false), 52}, [i] { if (rail != (int)i) { rail = (int)i; soundPlay(SND_CONSOLE); } }});
    }
    // blocos dos jogos: o escolhido cresce e brilha, os outros recuam; todos refletem no chão
    const float TW = 200, BAR = 32, CH = 267, STEP = 222, Y0 = 180; const int n = (int)r.items.size();
    float view = n > 5 ? std::max(0.f, std::min(r.pos - 1.f, (float)n - 5)) : 0;
    float tk = SDL_GetTicks() / 1000.f;
    auto tile = [&](int i, bool front) {
        const Port& q = ports[r.items[i]]; float big = std::max(0.f, 1 - std::fabs(i - r.pos));
        bool on = i == r.sel; if (on != front) return;
        float sc = 1 + .1f * big, w = TW * sc, bar = BAR * sc, ch = CH * sc;
        float cx = 64 + TW / 2 + (i - view) * STEP, x = cx - w / 2, y = Y0 + (BAR + CH) * (1 - sc) / 2 - 8 * big;
        if (x < -w || x > 1290) return;
        SDL_Color c = hexColor(q.color, r.color);
        Tex& tx = pic(q.id + ".png");
        // reflexo: a capa de cabeça para baixo, sumindo
        float ry = Y0 + BAR + CH + 10, rh = 74 * sc;
        SDL_Vertex v[4] = {{{x, ry}, {255, 255, 255, (Uint8)(70 * (.5f + .5f * big))}, {0, 1}}, {{x + w, ry}, {255, 255, 255, (Uint8)(70 * (.5f + .5f * big))}, {1, 1}},
                           {{x, ry + rh}, {255, 255, 255, 0}, {0, 1 - rh / ch}}, {{x + w, ry + rh}, {255, 255, 255, 0}, {1, 1 - rh / ch}}};
        const int vi[6] = {0, 1, 2, 1, 3, 2}; SDL_SetTextureAlphaMod(tx.t, 255); SDL_RenderGeometry(ren, tx.t, v, 4, vi, 6);
        box(x + 8, y + 12, w, bar + ch, {0, 0, 0, 255}, on ? 110 : 60);  // sombra
        if (on) {
            int g = (int)(60 + 40 * std::sin(tk * 2.6f));
            for (int k = 1; k <= 6; k++) rbox(x - 2 - k * 2, y - 2 - k * 2, w + 4 + k * 4, bar + ch + 4 + k * 4, 6 + k * 2, shade(tint3(), 2.2f), g / k);
            rbox(x - 4, y - 4, w + 8, bar + ch + 8, 6, INK);
        }
        box(x, y, w, bar, c);
        box(x, y + bar - 3, w, 3, {0, 0, 0, 255}, 50);
        put(tileLabel(q), (int)(x + 10 * sc), (int)(y + 6 * sc), on ? 18 : 16, INK, true, (int)(w - 16));
        image(q.id + ".png", x, y + bar, w, ch);
        if (!on) box(x, y, w, bar + ch, {0, 0, 0, 255}, (int)(70 * (1 - big)));
        hits.push_back({{(int)x, (int)y, (int)w, (int)(bar + ch)}, [i, on] { if (on) { soundPlay(SND_OK); openDetail(); } else { rails[rail].sel = i; soundPlay(SND_MOVE); } }});
    };
    for (int i = 0; i < n; i++) tile(i, false);
    tile(r.sel, true);  // o escolhido por cima dos vizinhos
    // painel de vidro com o escolhido
    rbox(40, 570, 1200, 94, 16, {0, 0, 0, 255}, 120); box(56, 570, 1168, 1, INK, 40);
    int ty = 578;
    soft(p.title, 64, ty, 30, INK, true, 760);
    std::string sub = p.by;
    if (r.name == "Favoritos") { char t[32]; snprintf(t, sizeof t, p.downloads >= 1000 ? "%.1f mil downloads" : "%.0f downloads", p.downloads >= 1000 ? p.downloads / 1000.0 : (double)p.downloads); sub = t; std::replace(sub.begin(), sub.end(), '.', ','); }
    int bx = 64 + width(p.title, 30, true) + 18; Installed& pin = installed[p.id];
    if (pin.present && fileState[p.id] == 0) badge("Falta o jogo", bx, ty + 6, HOT, BG); else if (pin.present) badge("Instalado", bx, ty + 6, OKC, BG);
    put(sub, 1216, ty + 8, 20, DIM, false, 0, 2);
    put(p.desc, 64, ty + 44, 20, DIM, false, 1150);
    SDL_LockMutex(mtx); std::string msg = resultText; SDL_UnlockMutex(mtx);
    int x = hintL("A", "Selecionar", 64);
    if (!query.empty() && !typing) x = hintL("B", "Limpar busca", x);
    x = hintL("X", "Opções", x);
    x = hintL("L", "Abas", x);
    if (!keyboard) hintL("+", "Sair", x);
    if (!msg.empty() && !typing) soft(msg, 1216, 674, 20, resultOk ? OKC : HOT, false, 0, 2);
    if (typing) {
        box(0, 0, 1280, 720, BG, 170); rbox(340, 280, 600, 130, 14, INK);
        put("Buscar jogo", 372, 300, 22, BG, true); put(query + "|", 372, 344, 30, BG);
    }
}
static void drawHome() {
    if (blocks) { drawTiles(); return; }
    const Port& p = cur(); Rail& r = rails[rail];
    scene(p, r);
    if (railPos < 0) railPos = (float)rail;
    railPos += (rail - railPos) * .2f; r.pos += (r.sel - r.pos) * .22f;
    if (std::fabs(rail - railPos) < .003f) railPos = (float)rail;
    if (std::fabs(r.sel - r.pos) < .003f) r.pos = (float)r.sel;
    soft("Cais", 48, 30, 28, INK, true);
    time_t now = time(nullptr); char clock[32] = "";
    if (tm* l = localtime(&now)) strftime(clock, sizeof clock, "%d/%m  %H:%M", l);
    soft(clock, 1232, 32, 24, INK, false, 0, 2);
    // consoles
    const float CX = 300;
    for (size_t i = 0; i < rails.size(); i++) {
        float d = i - railPos, near_ = std::max(0.f, 1 - std::fabs(d)), x = CX + d * 140, s = 62 + 40 * near_;
        if (x < -80 || x > 1360) continue;
        image("c_" + rails[i].icon + ".png", x - s / 2, 214 - s / 2, s, s, .5f + .5f * near_);
        if (near_ > .5f) soft(rails[i].name, (int)x, 270, 20, INK, true, 0, 1, near_ * 2 - 1);
        hits.push_back({{(int)(x - 60), 156, 120, 116}, [i] { if (rail != (int)i) { rail = (int)i; soundPlay(SND_CONSOLE); } }});
    }
    // capa e descrição do jogo escolhido
    float room = 760;
    if (artFade > 0) {
        Tex& art = pic(p.id + "_art"); float ax = 1216 - art.w, ay = 296 + (330 - art.h) / 2.f, slide = (1 - artFade) * 24;
        if (art.w > 1) { box(ax + 8 + slide, ay + 10, art.w, art.h, {0, 0, 0, 255}, (int)(90 * artFade)); image(p.id + "_art", ax + slide, ay, art.w, art.h, artFade); room = ax - 396; }
    }
    // jogos: o escolhido fica logo abaixo do console; os anteriores passam para cima dele
    for (size_t i = 0; i < r.items.size(); i++) {
        float d = i - r.pos, y, a, big = std::max(0.f, 1 - std::fabs(d));
        if (d >= 1) { y = 478 + (d - 1) * 90; a = .82f; } else if (d >= 0) { y = 312 + d * 166; a = 1 - d * .18f; }
        else if (d >= -1) { y = 312 + d * 248; a = std::fabs(2 * -d - 1) * (1 + d * .3f); } else { y = 64 + (d + 1) * 90; a = std::max(0.f, .7f + (d + 1)); }
        if (y > 580) a *= std::max(0.f, 1 - (y - 580) / 80);
        if (a <= .02f || y > 660) continue;
        const Port& q = ports[r.items[i]]; bool on = (int)i == r.sel;
        float h = 80 + 56 * big, w = h * .75f, x = CX - w / 2;
        if (big > .5f) { int g = (int)(70 * (big * 2 - 1) * (.75f + .25f * std::sin(SDL_GetTicks() / 420.f))); for (int k = 1; k < 5; k++) box(x - k * 2, y - k * 2, w + k * 4, h + k * 4, INK, g / 4 + 4); }
        image(q.id + "_min", x, y, w, h, a);
        if (installed[q.id].present) { rbox(x + w - 20, y - 6, 26, 26, 13, OKC, (int)(255 * a)); for (int s = 0; s < 14; s++) box(x + w - 14 + s, y + 6 + (s < 5 ? s : 8 - s) , 2, 3.5f, BG, (int)(255 * a)); }
        if (on && big > .6f) {
            int size = width(q.title, 36, true) > room ? 27 : 36;
            soft(q.title, 376, (int)y + 8 + (36 - size) / 2, size, INK, true, 0, 0, a);
            std::string sub = q.by;
            if (r.name == "Favoritos") { char t[32]; snprintf(t, sizeof t, q.downloads >= 1000 ? "%.1f mil downloads" : "%.0f downloads", q.downloads >= 1000 ? q.downloads / 1000.0 : (double)q.downloads); sub = t; std::replace(sub.begin(), sub.end(), '.', ','); }
            soft(sub, 376, (int)y + 56, 20, DIM, false, 0, 0, a);
            badges(q, 376, (int)y + 92);
        } else soft(q.title, 376, (int)(y + h / 2 - 16), 24, INK, false, 0, 0, a);
        hits.push_back({{(int)x, (int)y, 440, (int)h}, [i, on] { if (on) { soundPlay(SND_OK); openDetail(); } else { rails[rail].sel = (int)i; soundPlay(SND_MOVE); } }});
    }
    SDL_LockMutex(mtx); std::string msg = resultText; SDL_UnlockMutex(mtx);
    if (!msg.empty() && !typing) soft(msg, 48, 677, 20, resultOk ? OKC : HOT);
    int e = hint("A", "Ver jogo", 1232); e = hint("X", "Opções", e);
    if (!query.empty() && !typing) e = hint("B", "Limpar busca", e);
    if (!keyboard) hint("+", "Sair", e);
    if (typing) {
        box(0, 0, 1280, 720, BG, 170); rbox(340, 280, 600, 130, 14, INK);
        put("Buscar jogo", 372, 300, 22, BG, true); put(query + "|", 372, 344, 30, BG);
    }
}
static void drawIntro() {
    float t = (SDL_GetTicks() - introAt) / 1000.f;
    if (t > 3.2f) { intro = false; return; }
    scene(cur(), rails[rail]);
    float dark = std::max(0.f, 1 - t / .9f), a = t < .7f ? 0 : t < 1.6f ? (t - .7f) / .9f : t > 2.6f ? std::max(0.f, 1 - (t - 2.6f) / .5f) : 1;
    if (a > 0) { soft("Cais", 640, 286, 92, INK, true, 0, 1, a); soft("ports para Nintendo Switch", 640, 400, 24, DIM, false, 0, 1, a); }
    if (dark > 0) box(0, 0, 1280, 720, {0, 0, 0, 255}, (int)(255 * dark));
}
static std::string mb(long long b) { char t[32]; snprintf(t, 32, b < 10000000 ? "%.1f MB" : "%.0f MB", b / 1048576.0); std::string s = t; std::replace(s.begin(), s.end(), '.', ','); return s; }
static void drawDetail() {
    const Port p = cur(); Release r = release(p.id); Installed& in = installed[p.id];
    scene(p, rails[rail]);
    box(0, 0, 1280, 720, BG, 110);
    box(74, 114, 330, 440, {0, 0, 0, 255}, 90); image(p.id + ".png", 64, 104, 330, 440);
    int x = 456, y = 98;
    y += soft(p.title, x, y, 44, INK, true, 760) + 2;
    std::string line = p.by;
    if (p.kind == "guide") line += "  ·  Guia";
    else if (r.done && r.error.empty()) {  // o download todo, não só o primeiro arquivo; o jogo em si vem da sua cópia
        long long total = r.size; for (auto& q : r.parts) total += q.size;
        line += "  ·  " + r.version + "  ·  " + mb(total) + (p.ready ? "" : " + seu jogo");
    }
    soft(line, x, y, 21, DIM, false, 760); y += 44;
    y += soft(p.desc, x, y, 24, INK, false, 700) + 8;
    if (p.kind != "guide" && !p.ready && !p.need.empty()) y += soft("Precisa de: " + p.need, x, y, 20, DIM, false, 760);
    y = std::max(y + 26, 312);
    SDL_LockMutex(mtx); std::string stage = stageText, msg = resultText; bool good = resultOk; SDL_UnlockMutex(mtx);
    int e = 1232;
    if (busy) {
        int v = g_progress;
        soft(g_cancel ? "Cancelando" : stage, x, y, 24, INK, true);
        soft(std::to_string(v / 10) + "%", 1216, y, 24, INK, true, 0, 2);
        rbox(x, y + 42, 760, 12, 6, INK, 50);
        if (v > 16) rbox(x, y + 42, 760.f * v / 1000, 12, 6, INK);
        hint("B", "Cancelar", e);
        return;
    }
    auto b = buttons(p, r); button = std::max(0, std::min(button, (int)b.size() - 1));
    for (size_t i = 0; i < b.size(); i++, y += 58) {
        bool on = (int)i == button; int a = b[i].act;
        rbox(x, y, 400, 50, 10, INK, on ? 255 : 26);
        put(b[i].label, x + 22, y + 10, 23, on ? BG : INK, on, 0, 0, a ? 1 : .6f);
        if (a == 5 || a == 6 || a == 10 || a == 12 || a == 13) put("›", x + 372, y + 6, 26, on ? BG : INK, false, 0, 1);
        hits.push_back({{x, y, 400, 50}, [i, a] { button = (int)i; if (a) { soundPlay(SND_OK); act(a); } }});
    }
    std::string m = msg.empty() && r.done ? r.error : msg; bool okm = !msg.empty() && good;
    if (m.empty() && p.kind == "guide") {
        SDL_LockMutex(mtx); std::string have = o2nHave, last = o2nLatest; SDL_UnlockMutex(mtx);
        auto bare = [](std::string v) { if (!v.empty() && (v[0] == 'v' || v[0] == 'V')) v.erase(0, 1); return v; };
        if (have.empty()) m = "O Ounce2NX não está em /switch/ounce2nx no cartão.";
        else if (last.empty()) { m = "Seu Ounce2NX: " + have + "."; okm = true; }
        else if (bare(have) == bare(last)) { m = "Seu Ounce2NX está na versão mais nova, " + bare(last) + "."; okm = true; }
        else m = "Seu Ounce2NX: " + bare(have) + ". Já saiu a " + bare(last) + ": atualize no PC e refaça o jogo.";
    }
    if (m.empty() && in.outside) { m = "Já está no cartão, em " + in.at + "."; okm = true; }
    if (m.empty() && in.tracked && r.done && !in.partial && in.version != r.version) { m = "Há uma versão nova."; okm = true; }
    if (m.empty() && in.present && !in.partial && p.kind != "guide") {
        int st = fileState[p.id];
        if (st == 0) m = "Falta o arquivo do jogo. Coloque o que está escrito acima e volte aqui.";
        else if (st == 2) { m = "Achei arquivos seus na pasta do port. Se ele não abrir, confira o que está escrito acima."; okm = true; }
        else { m = "Pronto para jogar."; okm = true; }
#ifdef __SWITCH__
        if (p.full && appletGetAppletType() != AppletType_Application && st != 0) { m = "Pronto, mas abra o Cais segurando R sobre um jogo: pelo Álbum falta memória para este port."; okm = false; }
#endif
    }
    if (m.empty() && in.tracked && r.done && !in.partial) { m = "Você tem a versão mais nova."; okm = true; }
    if (!m.empty()) soft(m, x, 616, 20, okm ? OKC : HOT, false, 776);
    if (!b.empty()) e = hint("A", "Escolher", e);
    hint("B", "Voltar", e);
    hits.push_back({{1080, 660, 200, 60}, [] { press(B); }});
    if (confirm) {
        hits.clear();
        box(0, 0, 1280, 720, BG, 190);
        rbox(250, 196, 780, 328, 14, INK);
        const SDL_Color txt{80, 62, 56, 255};
        put("Remover " + p.title + "?", 290, 226, 30, BG, true, 700);
        int ty = 278 + put("Manter dados: apaga o port e deixa saves, configurações e os arquivos do seu jogo no cartão.", 290, 278, 21, txt, false, 700) + 8;
        put("Apagar tudo: apaga a pasta " + installed[p.id].at.substr(0, installed[p.id].at.rfind('/')) + " inteira, com os saves. Para jogar de novo, você terá que preparar os arquivos do jogo outra vez.", 290, ty, 21, txt, false, 700);
        rbox(290, 446, 230, 52, 10, OKC); put(keyboard ? "Enter  Manter dados" : "A  Manter dados", 405, 458, 21, BG, true, 0, 1);
        rbox(530, 446, 230, 52, 10, HOT); put(keyboard ? "Y  Apagar tudo" : "Y  Apagar tudo", 645, 458, 21, BG, true, 0, 1);
        rbox(770, 446, 220, 52, 10, {92, 74, 67, 255}); put(keyboard ? "Esc  Cancelar" : "B  Cancelar", 880, 458, 21, INK, true, 0, 1);
        hits.push_back({{290, 446, 230, 52}, [] { press(A); }}); hits.push_back({{530, 446, 230, 52}, [] { press(Y); }}); hits.push_back({{770, 446, 220, 52}, [] { press(B); }});
    }
}
static void drawPanel() {
    panelIn += ((panel ? 1 : 0) - panelIn) * .24f;
    if (!panel) { if (panelIn < .02f) panelIn = 0; }
    if (panelIn <= 0) return;
    const Port& p = cur(); const SDL_Color& c = rails[rail].color;
    static int shown = OPTIONS; if (panel) shown = panel;
    const float W = 500, X = 1280 - W * panelIn;
    box(0, 0, 1280, 720, {0, 0, 0, 255}, (int)(120 * panelIn));
    box(X, 0, W, 720, {(Uint8)(c.r / 5), (Uint8)(c.g / 5), (Uint8)(c.b / 5), 255}); box(X, 0, 2, 720, INK, 60);
    if (panel) { hits.clear(); hits.push_back({{0, 0, 780, 720}, [] { press(B); }}); }
    int x = (int)X + 40, y = 44;
    put(shown == OPTIONS ? "Opções" : shown == PERF ? "Desempenho" : shown == TUNE ? "Ajustes" : shown == SAVES ? "Saves" : shown == SHORTCUT ? "Atalho" : "Como preparar", x, y, 32, INK, true); y += 44;
    put(p.title, x, y, 20, DIM, false, 420); y += 52;
    if (shown == OPTIONS) {
        auto b = options(); panelSel = std::max(0, std::min(panelSel, (int)b.size() - 1));
        for (size_t i = 0; i < b.size(); i++, y += 60) {
            bool on = (int)i == panelSel; int a = b[i].act;
            if (i && a == 7) { box(x, y + 4, 420, 1, INK, 50); y += 18; }  // separa o jogo do aplicativo
            if (on) rbox(x - 16, y, 452, 50, 10, INK);
            put(b[i].label, x, y + 10, 23, on ? BG : INK, on);
            if (a == 5 || a == 6 || a == 10 || a == 12 || a == 13) put("›", x + 414, y + 6, 26, on ? BG : INK, false, 0, 1);
            if (panel) hits.push_back({{x - 16, y, 452, 50}, [i] { panelSel = (int)i; press(A); }});
        }
    } else if (shown == TUNE) {
        auto b = tuneRows(p); panelSel = std::max(0, std::min(panelSel, (int)b.size() - 1));
        for (size_t i = 0; i < b.size(); i++, y += 60) {
            bool on = (int)i == panelSel;
            if (on) rbox(x - 16, y, 452, 50, 10, INK);
            put(b[i].label, x, y + 10, 23, on ? BG : INK, on);
            if (panel) hits.push_back({{x - 16, y, 452, 50}, [i] { panelSel = (int)i; press(A); }});
        }
        y += 16; box(x, y, 420, 1, INK, 36); y += 20;
        Installed& in = installed[p.id];
        std::string note = !tuneText.empty() ? tuneText : !clocksAvailable() ? "O sys-clk não está rodando, então o overclock fica guardado mas não liga." :
                           "A muda a opção. O overclock é temporário: volta ao normal quando você abrir o Cais de novo ou reiniciar o console.";
        y += put(note, x, y, 20, INK, false, 420) + 18;
        if (in.outside) put("Encontrado em " + in.at + ", instalado por outro app.", x, y, 18, DIM, false, 420);
    } else if (shown == SAVES) {
        auto saves = findSaves(p, installed[p.id].at);
        if (saves.empty()) { y += put("Nenhum save encontrado na pasta do port. Alguns ports guardam os saves em outro lugar ou só criam depois da primeira partida.", x, y, 21, INK, false, 420) + 20; }
        for (size_t i = 0; i < saves.size() && i < 5; i++) {
            time_t t = (time_t)saves[i].when; char d[24]; strftime(d, sizeof d, "%d/%m/%Y %H:%M", localtime(&t));
            put(saves[i].rel, x, y, 21, INK, true, 420); y += 28;
            put(std::string(d) + "  ·  " + (saves[i].size < 1024 ? std::to_string(saves[i].size) + " bytes" : std::to_string(saves[i].size / 1024) + " KB"), x, y, 18, DIM); y += 34;
        }
        if (saves.size() > 5) { put("e mais " + std::to_string(saves.size() - 5), x, y, 18, DIM); y += 30; }
        box(x, y, 420, 1, INK, 36); y += 16;
        auto b = saveRows(p); panelSel = std::max(0, std::min(panelSel, (int)b.size() - 1));
        for (size_t i = 0; i < b.size(); i++, y += 60) {
            bool on = (int)i == panelSel;
            if (on) rbox(x - 16, y, 452, 50, 10, INK);
            put(b[i].label, x, y + 10, 23, on ? BG : INK, on);
            if (panel) hits.push_back({{x - 16, y, 452, 50}, [i] { panelSel = (int)i; press(A); }});
        }
        if (!savesText.empty()) put(savesText, x, y + 6, 19, INK, false, 420);
    } else if (shown == SHORTCUT) {
        y += put("Abrindo pelo Cais, o port não ocupa espaço na tela inicial do Switch. Se mesmo assim quiser um ícone lá:", x, y, 21, INK, false, 420) + 18;
        put("No Sphaira", x, y, 18, DIM); y += 26;
        y += put("Na lista de homebrew, marque o port, abra as opções dele e escolha instalar forwarder.", x, y, 22, INK, true, 420) + 14;
        put("Arquivo do port", x, y, 18, DIM); y += 26;
        y += put(installed[p.id].at, x, y, 21, INK, false, 420) + 18;
        put("O Cais não cria o atalho sozinho: isso instala um título no sistema e precisa de sigpatches. Se o ícone aparecer com uma nuvem e não abrir, apague o atalho e crie de novo.", x, y, 18, DIM, false, 420);
    } else if (shown == PERF) {
        std::stringstream ss(p.perf); std::string l;
        while (std::getline(ss, l)) {
            size_t s = l.find('|'); if (s == std::string::npos) continue;
            put(l.substr(0, s), x, y, 18, DIM); y += 24;
            y += put(l.substr(s + 1), x, y, 22, INK, true, 420) + 10;
            box(x, y, 420, 1, INK, 36); y += 12;
        }
    } else {
        y += put(p.need, x, y, 23, INK, false, 420) + 26;
        if (p.full) {
            box(x, y, 420, 1, INK, 36); y += 20;
            put("Para abrir", x, y, 18, DIM); y += 26;
            put("Segure R ao iniciar um jogo e abra o Cais pelo Homebrew Menu. Pelo Álbum falta memória.", x, y, 23, INK, false, 420);
        }
    }
    int e = 1232; if (panelIn < .9f) return;
    if (shown == OPTIONS) e = hint("A", "Escolher", e);
    if (shown == TUNE) e = hint("A", "Mudar", e);
    hint("B", "Voltar", e);
}
static void frame() {
    if (changed.exchange(false)) { std::string id = cur().id; keepAwake(false); rebuild(); railPos = -1; soundPlay(resultOk ? SND_DONE : SND_ERROR);
        if (cur().id != id) for (size_t i = 0; i < rails.size(); i++) for (size_t j = 0; j < rails[i].items.size(); j++) if (ports[rails[i].items[j]].id == id) { rail = (int)i; rails[i].sel = (int)j; rails[i].pos = (float)j; } }
    SDL_LockMutex(mtx); std::vector<std::string> fresh; fresh.swap(coverNew); SDL_UnlockMutex(mtx);
    for (auto& id : fresh) for (const char* k : {".png", "_bg.jpg", "_art", "_min"}) { auto i = pics.find(id + k); if (i != pics.end()) { SDL_DestroyTexture(i->second.t); pics.erase(i); } }
    hits.clear();
    SDL_SetRenderDrawColor(ren, BG.r, BG.g, BG.b, 255); SDL_RenderClear(ren);
    if (ports.empty()) put("Não foi possível abrir o catálogo. Reinstale o Cais.", 64, 320, 28, INK, true);
    else if (intro) drawIntro(); else { if (detail) drawDetail(); else drawHome(); drawPanel(); }
    trimTexts(); trimPics();
}
static void tap(int x, int y) {
    if (intro) { intro = false; return; }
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
    keyboard = !getenv("CAIS_SCRIPT");
#ifdef _WIN32
    char* base = SDL_GetBasePath(); std::string home = base ? base : ""; SDL_free(base);
    std::replace(home.begin(), home.end(), '\\', '/');
    RES = home + "romfs"; ROOT = home + "cartao-sd";
    _mkdir(ROOT.c_str());
#else
    RES = "romfs"; ROOT = ".";
#endif
    if (getenv("CAIS_ROOT")) ROOT = getenv("CAIS_ROOT");
#endif
    curl_global_init(CURL_GLOBAL_DEFAULT);
    SDL_Init(SDL_INIT_VIDEO); TTF_Init(); IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    SDL_Window* win = SDL_CreateWindow("Cais", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 720, keyboard ? SDL_WINDOW_RESIZABLE : 0);
#ifdef __SWITCH__
    ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
#else
    ren = keyboard ? SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC) : nullptr;
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (keyboard) SDL_RenderSetLogicalSize(ren, 1280, 720);
#endif
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    mtx = SDL_CreateMutex(); cond = SDL_CreateCond();
    SDL_Thread* th = SDL_CreateThreadWithStackSize(worker, "worker", 512 * 1024, nullptr);
    ports = loadCatalog(RES + "/catalog.json", railNames);
    if (!ports.empty()) { rebuild(); prepareCoverDir(ports); startCovers(ports); }
    if (clocksRaised()) setClocks(0, 0, 0);  // o overclock que o Cais ligou dura só até a próxima abertura
    soundInit();
    if (FILE* q = fopen((ROOT + "/config/cais/mudo").c_str(), "rb")) { fclose(q); soundMute(true); }
    if (FILE* q = fopen((ROOT + "/config/cais/visual-ondas").c_str(), "rb")) { fclose(q); blocks = false; }
    if (!ports.empty() && !getenv("CAIS_SCRIPT")) { intro = true; introAt = SDL_GetTicks(); soundPlay(SND_BOOT); }
#ifdef __SWITCH__
    while (appletMainLoop() && running) {
        padUpdate(&pad);
        u64 d = padGetButtonsDown(&pad), h = padGetButtons(&pad); int k = 0;
        const struct { u64 b; int k; } map[] = {{HidNpadButton_AnyUp, UP}, {HidNpadButton_AnyDown, DOWN}, {HidNpadButton_AnyLeft, LEFT}, {HidNpadButton_AnyRight, RIGHT}, {HidNpadButton_A, A}, {HidNpadButton_B, B}, {HidNpadButton_X, X}, {HidNpadButton_Y, Y}, {HidNpadButton_L, L}, {HidNpadButton_R, R}, {HidNpadButton_Plus, PLUS}, {HidNpadButton_Minus, MINUS}};
        for (auto& m : map) if (d & m.b) k |= m.k;
        Uint32 now = SDL_GetTicks();
        if (k) repeatAt = now + 380;
        else if ((h & (HidNpadButton_AnyLeft | HidNpadButton_AnyRight | HidNpadButton_AnyUp | HidNpadButton_AnyDown)) && now > repeatAt) { k = h & HidNpadButton_AnyLeft ? LEFT : h & HidNpadButton_AnyRight ? RIGHT : h & HidNpadButton_AnyUp ? UP : DOWN; repeatAt = now + 120; }
        HidTouchScreenState ts{}; hidGetTouchScreenStates(&ts, 1);
        if (!ports.empty()) { if (k) press(k); if (ts.count && !touching) tap(ts.touches[0].x, ts.touches[0].y); }
        else if (k & (PLUS | B)) running = false;
        touching = ts.count > 0;
        SDL_Event ev; while (SDL_PollEvent(&ev)) {}
        frame(); SDL_RenderPresent(ren);
    }
#else
    // no computador: teclado, mouse ou controle
    SDL_GameController* padc = nullptr;
    if (keyboard) SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER);
    while (keyboard && running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            int k = 0;
            if (ev.type == SDL_QUIT) running = false;
            else if (ev.type == SDL_CONTROLLERDEVICEADDED && !padc) padc = SDL_GameControllerOpen(ev.cdevice.which);
            else if (ev.type == SDL_CONTROLLERBUTTONDOWN) {
                static const std::map<int, int> m{{SDL_CONTROLLER_BUTTON_DPAD_UP, UP}, {SDL_CONTROLLER_BUTTON_DPAD_DOWN, DOWN}, {SDL_CONTROLLER_BUTTON_DPAD_LEFT, LEFT}, {SDL_CONTROLLER_BUTTON_DPAD_RIGHT, RIGHT}, {SDL_CONTROLLER_BUTTON_A, A}, {SDL_CONTROLLER_BUTTON_B, B}, {SDL_CONTROLLER_BUTTON_X, X}, {SDL_CONTROLLER_BUTTON_Y, Y}, {SDL_CONTROLLER_BUTTON_LEFTSHOULDER, L}, {SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, R}};
                auto i = m.find(ev.cbutton.button); if (i != m.end()) k = i->second;
            } else if (ev.type == SDL_TEXTINPUT && typing) { if (query.size() < 40) query += ev.text.text; }
            else if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT && !typing && !ports.empty()) tap(ev.button.x, ev.button.y);
            else if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_RIGHT) k = B;
            else if (ev.type == SDL_MOUSEWHEEL && ev.wheel.y) k = ev.wheel.y > 0 ? UP : DOWN;
            else if (ev.type == SDL_KEYDOWN) {
                int c = ev.key.keysym.sym;
                if (typing) {
                    if (c == SDLK_BACKSPACE) while (!query.empty()) { unsigned char x = query.back(); query.pop_back(); if ((x & 0xC0) != 0x80) break; }
                    if (c == SDLK_ESCAPE) query.clear();
                    if (c == SDLK_ESCAPE || c == SDLK_RETURN || c == SDLK_KP_ENTER) { typing = false; SDL_StopTextInput(); runSearch(); }
                    continue;
                }
                static const std::map<int, int> m{{SDLK_UP, UP}, {SDLK_DOWN, DOWN}, {SDLK_LEFT, LEFT}, {SDLK_RIGHT, RIGHT}, {SDLK_RETURN, A}, {SDLK_KP_ENTER, A}, {SDLK_SPACE, A}, {SDLK_ESCAPE, B}, {SDLK_BACKSPACE, B}, {SDLK_F5, Y}, {SDLK_m, MINUS}, {SDLK_o, X}, {SDLK_y, Y}, {SDLK_DELETE, Y}, {SDLK_q, L}, {SDLK_e, R}};
                auto i = m.find(c); if (i != m.end() && (!ev.key.repeat || (i->second & (UP | DOWN | LEFT | RIGHT)))) k = i->second;
                if (c == SDLK_F11 && !ev.key.repeat) SDL_SetWindowFullscreen(win, SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN_DESKTOP ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
            } else if (ev.type == SDL_KEYUP && ev.key.keysym.sym == SDLK_f && !typing && !detail && !panel && !ports.empty()) search();  // ao soltar, para o F não entrar no texto
            if (k && !typing && !ports.empty()) press(k);
        }
        frame(); SDL_RenderPresent(ren); SDL_Delay(2);
    }
    if (padc) SDL_GameControllerClose(padc);
    // roteiro de teste: "right,a,wait:1500,idle,tap:300:500,shot:x.bmp"
    std::map<std::string, int> keys{{"up", UP}, {"down", DOWN}, {"left", LEFT}, {"right", RIGHT}, {"a", A}, {"b", B}, {"x", X}, {"y", Y}, {"l", L}, {"r", R}, {"plus", PLUS}, {"minus", MINUS}};
    std::stringstream ss(getenv("CAIS_SCRIPT") ? getenv("CAIS_SCRIPT") : ""); std::string c;
    auto spin = [&](int n) { for (int i = 0; i < n; i++) { frame(); SDL_RenderPresent(ren); } };
    spin(2);
    while (running && std::getline(ss, c, ',')) {
        if (keys.count(c)) press(keys[c]);
        else if (c.rfind("wait:", 0) == 0) SDL_Delay(atoi(c.c_str() + 5));
        else if (c == "idle") { Uint32 t = SDL_GetTicks(); while ((busy || !release(cur().id).done) && SDL_GetTicks() - t < 120000) SDL_Delay(50); }
        else if (c == "busca") search();
        else if (c == "intro") { intro = true; introAt = SDL_GetTicks() - 1700; }
        else if (c == "capas") { Uint32 t = SDL_GetTicks(); while (coverBusy && SDL_GetTicks() - t < 60000) SDL_Delay(50); }
        else if (c.rfind("tap:", 0) == 0) { int x, y; if (sscanf(c.c_str(), "tap:%d:%d", &x, &y) == 2) tap(x, y); }
        else if (c.rfind("shot:", 0) == 0) {
            if (!intro) { spin(8); SDL_Delay(170); spin(40); }
            SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, 1280, 720, 32, SDL_PIXELFORMAT_ARGB8888);
            frame(); SDL_RenderReadPixels(ren, nullptr, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch); SDL_SaveBMP(s, c.c_str() + 5); SDL_FreeSurface(s);
        }
        spin(1);
        if (!ports.empty()) { SDL_LockMutex(mtx); printf("%-14s %s | %s | %s\n", c.c_str(), cur().id.c_str(), panel == OPTIONS ? "opções" : panel == PERF ? "desempenho" : panel == PREP ? "preparar" : panel == TUNE ? "ajustes" : panel == SAVES ? "saves" : panel == SHORTCUT ? "atalho" : detail ? "detalhe" : rails[rail].name.c_str(), resultText.c_str()); SDL_UnlockMutex(mtx); }
    }
    if (!launch.empty()) printf("abrir %s\n", launch.c_str());
#endif
    SDL_LockMutex(mtx); quitting = true; g_cancel = true; SDL_CondSignal(cond); SDL_UnlockMutex(mtx);
    coverStop = true;
    SDL_WaitThread(th, nullptr);
    if (coverThread) SDL_WaitThread(coverThread, nullptr);
    keepAwake(false); soundQuit();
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
