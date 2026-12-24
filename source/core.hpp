#pragma once
#include <atomic>
#include <functional>
#include <map>
#include <string>
#include <vector>

struct Port {
    std::string id, title, rail, kind, by, desc, need, repo, tag, asset, name, dest, rename, nro, color, accent, cover, series, perf, gfx, clocks, extra, tagPrefix;
    std::vector<std::string> check;  // arquivos do jogo que precisam estar na pasta do port
    long long downloads = 0;
    int strip = 0;
    bool full = false, ready = false, oc = false;
};
// Arquivo a mais do mesmo lançamento, cada um com sua pasta (dest é o caminho completo no cartão)
struct Part { std::string url, file, sha256, dest; long long size = 0; bool keep = false; };
struct Release {
    bool done = false;
    std::vector<Part> parts;
    std::string error, version, url, file, sha256, md5;
    long long size = 0;
};
struct Installed {
    bool tracked = false;  // instalado por este app
    bool partial = false;  // a última instalação não terminou
    bool present = false;  // o .nro existe no cartão
    std::string version;
    std::vector<std::string> files;
    std::string at;        // onde o .nro está, a partir da raiz do cartão
    bool outside = false;  // achado em outra pasta, instalado por outro app
};

extern std::string ROOT;                // "sdmc:" no Switch
extern std::atomic<bool> g_cancel;
extern std::atomic<int> g_progress;     // 0..1000
using Stage = std::function<void(const std::string&)>;

std::vector<Port> loadCatalog(const std::string& path, std::vector<std::string>& rails);
Release resolveRelease(const Port& p);
std::string installPort(const Port& p, const Release& r, const Stage& stage);  // "" = sucesso
std::string removePort(const Port& p, const std::string& at, bool keepData);
struct SaveFile { std::string rel; long long size = 0; long long when = 0; };
std::vector<SaveFile> findSaves(const Port& p, const std::string& at);
std::vector<std::string> saveBackups(const std::string& id);  // mais nova primeiro
std::string backupSaves(const Port& p, const std::string& at, std::string* name = nullptr);
std::string restoreSaves(const Port& p, const std::string& at, const std::string& backup);
Installed readInstalled(const Port& p);
std::string coverDir();                    // pasta das capas do usuário
std::string coverCache(const std::string& id);  // capa baixada da internet
bool fetchCover(const Port& p, std::atomic<bool>& stop);  // true = chegou uma capa nova
void prepareCoverDir(const std::vector<Port>& ports);
// Ports que já estão no cartão em outra pasta: id -> caminho do .nro
std::map<std::string, std::string> scanSwitch(const std::vector<Port>& ports);
std::string readSetting(const std::string& id, const std::string& key);
void writeSetting(const std::string& id, const std::string& key, const std::string& value);
std::vector<std::string> gfxNames(const Port& p);
std::string applyGfx(const Port& p, const std::string& nroAt, int preset);  // "" = sucesso
// 1: tem tudo, 0: falta algo, 2: há arquivos seus mas não dá para saber se estão certos, -1: nada a conferir
int checkFiles(const Port& p, const std::string& at);
std::string nroVersion(const std::string& path);   // versão gravada no .nro
std::string latestTag(const std::string& repo);    // tag do lançamento mais novo no GitHub
bool wildcard(const char* pat, const char* s);
// Caminho relativo seguro para um item do zip; vazio = ignorar; false = pacote recusado.
bool mapEntry(const Port& p, std::string name, std::string& out);
