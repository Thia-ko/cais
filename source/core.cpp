#include "core.hpp"
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <curl/curl.h>
#include <dirent.h>
#include <jansson.h>
#include <mbedtls/md.h>
#include <memory>
#include <minizip/unzip.h>
#include <set>
#include <sys/stat.h>
#include <unistd.h>
#include <strings.h>
#include <cctype>
#include <sstream>
#include <cstdlib>
#ifdef _WIN32
#include <windows.h>
#define mkdir(p, m) mkdir(p)
#else
#include <sys/statvfs.h>
#endif

std::string ROOT = "sdmc:";
std::atomic<bool> g_cancel{false};
std::atomic<int> g_progress{0};

static const char* BASE = "/config/cais";
static const char* HBAS = "https://switch.cdn.fortheusers.org";

static std::string str(json_t* o, const char* k) {
    const char* s = json_string_value(json_object_get(o, k));
    return s ? s : "";
}
bool wildcard(const char* p, const char* s) {
    if (!*p) return !*s;
    if (*p == '*') return wildcard(p + 1, s) || (*s && wildcard(p, s + 1));
    return *p == *s && wildcard(p + 1, s + 1);
}
static bool exists(const std::string& p) { struct stat st; return stat(p.c_str(), &st) == 0; }
static bool isDir(const std::string& p) { struct stat st; return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode); }
static bool lacksSpace(long long need) {
#ifdef _WIN32
    ULARGE_INTEGER n;
    return GetDiskFreeSpaceExA(ROOT.c_str(), &n, nullptr, nullptr) && (long long)n.QuadPart < need;
#else
    struct statvfs vs;
    return statvfs((ROOT + "/").c_str(), &vs) == 0 && (long long)vs.f_bavail * (long long)vs.f_frsize < need;
#endif
}
static bool mkdirs(const std::string& full) {  // cria todas as pastas até a última "/"
    for (size_t i = ROOT.size() + 1; (i = full.find('/', i)) != std::string::npos; i++) {
        std::string d = full.substr(0, i);
        if (!isDir(d) && mkdir(d.c_str(), 0777) != 0 && errno != EEXIST) return false;
    }
    return true;
}

std::vector<Port> loadCatalog(const std::string& path, std::vector<std::string>& rails) {
    std::vector<Port> out;
    json_error_t e;
    json_t* j = json_load_file(path.c_str(), 0, &e);
    if (!j) return out;
    size_t i; json_t* v;
    json_array_foreach(json_object_get(j, "rails"), i, v) if (json_is_string(v)) rails.push_back(json_string_value(v));
    json_array_foreach(json_object_get(j, "ports"), i, v) {
        Port p;
        p.id = str(v, "id"); p.title = str(v, "title"); p.rail = str(v, "rail"); p.kind = str(v, "kind");
        p.by = str(v, "by"); p.desc = str(v, "desc"); p.need = str(v, "need"); p.repo = str(v, "repo");
        p.tag = str(v, "tag"); p.asset = str(v, "asset"); p.name = str(v, "name"); p.dest = str(v, "dest");
        p.rename = str(v, "rename"); p.nro = str(v, "nro"); p.color = str(v, "color"); p.accent = str(v, "accent"); p.cover = str(v, "cover"); p.series = str(v, "series"); p.perf = str(v, "perf"); p.clocks = str(v, "clocks"); p.tagPrefix = str(v, "tag_prefix");
        { size_t i; json_t* c; json_array_foreach(json_object_get(v, "check"), i, c) if (json_is_string(c)) p.check.push_back(json_string_value(c)); }
        if (json_t* x = json_object_get(v, "extra")) { char* d = json_dumps(x, JSON_COMPACT); if (d) { p.extra = d; free(d); } } p.downloads = (long long)json_integer_value(json_object_get(v, "downloads"));
        if (json_t* g = json_object_get(v, "gfx")) { char* d = json_dumps(g, JSON_COMPACT); if (d) { p.gfx = d; free(d); } }
        p.strip = (int)json_integer_value(json_object_get(v, "strip"));
        p.full = json_is_true(json_object_get(v, "full"));
        p.ready = json_is_true(json_object_get(v, "ready"));
        p.oc = json_is_true(json_object_get(v, "oc"));
        if (!p.id.empty()) out.push_back(p);
    }
    json_decref(j);
    return out;
}

// ---------------------------------------------------------------- rede
struct Hash {
    mbedtls_md_context_t c; bool ok = false;
    Hash(mbedtls_md_type_t t) { mbedtls_md_init(&c); ok = !mbedtls_md_setup(&c, mbedtls_md_info_from_type(t), 0) && !mbedtls_md_starts(&c); }
    ~Hash() { mbedtls_md_free(&c); }
    void add(const void* d, size_t n) { if (ok) mbedtls_md_update(&c, (const unsigned char*)d, n); }
    std::string hex() {
        unsigned char b[64]; char h[3]; std::string s;
        if (!ok || mbedtls_md_finish(&c, b)) return "";
        for (int i = 0; i < mbedtls_md_get_size(mbedtls_md_info_from_type(type)); i++) { snprintf(h, 3, "%02x", b[i]); s += h; }
        return s;
    }
    mbedtls_md_type_t type = MBEDTLS_MD_SHA256;
};
struct Sink { FILE* f = nullptr; std::string* s = nullptr; Hash* h = nullptr; long long got = 0, max = 0; bool progress = false; std::atomic<bool>* stop = &g_cancel; };
static size_t onData(char* d, size_t a, size_t b, void* u) {
    Sink* k = (Sink*)u; size_t n = a * b;
    k->got += n;
    if (k->max && k->got > k->max) return 0;
    if (k->h) k->h->add(d, n);
    if (k->s) { k->s->append(d, n); return n; }
    return fwrite(d, 1, n, k->f);
}
static int onProgress(void* u, curl_off_t total, curl_off_t now, curl_off_t, curl_off_t) {
    Sink* k = (Sink*)u;
    if (k->progress && total > 0) g_progress = (int)(now * 1000 / total);
    return *k->stop ? 1 : 0;
}
static std::string fetch(const std::string& url, Sink& k, bool progress) {
    CURL* c = curl_easy_init();
    if (!c) return "Não foi possível iniciar a rede.";
    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_USERAGENT, "Cais/0.3 (homebrew catalog)");
#ifdef _WIN32
    curl_easy_setopt(c, CURLOPT_SSL_OPTIONS, (long)CURLSSLOPT_NATIVE_CA);
#endif
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(c, CURLOPT_MAXREDIRS, 5L);
    curl_easy_setopt(c, CURLOPT_PROTOCOLS, (long)CURLPROTO_HTTPS);
    curl_easy_setopt(c, CURLOPT_REDIR_PROTOCOLS, (long)CURLPROTO_HTTPS);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 15L);
    curl_easy_setopt(c, CURLOPT_LOW_SPEED_LIMIT, 200L);
    curl_easy_setopt(c, CURLOPT_LOW_SPEED_TIME, 30L);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_BUFFERSIZE, 256L * 1024);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, onData);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &k);
    curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, onProgress);
    curl_easy_setopt(c, CURLOPT_XFERINFODATA, &k);
    k.progress = progress;
    CURLcode r = curl_easy_perform(c);
    long code = 0; char* type = nullptr;
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
    curl_easy_getinfo(c, CURLINFO_CONTENT_TYPE, &type);
    std::string err;
    if (*k.stop) err = "Cancelado.";
    else if (code == 403 || code == 429) err = "O GitHub limitou os acessos. Tente de novo em até uma hora.";
    else if (r != CURLE_OK) err = std::string("Falha na conexão: ") + curl_easy_strerror(r);
    else if (code != 200) err = "O servidor respondeu com erro " + std::to_string(code) + ".";
    else if (k.f && type && !strncmp(type, "text/html", 9)) err = "O arquivo não está mais disponível no servidor.";
    curl_easy_cleanup(c);
    return err;
}

static bool safeRel(const std::string& rel);
Release resolveRelease(const Port& p) {
    Release r; r.done = true;
    std::string body; Sink k; k.s = &body; k.max = 24 << 20;
    if (p.kind == "github") {
        // Com tag_prefix, a lista de lançamentos: o mais novo daquela série, mesmo sendo de teste
        std::string url = "https://api.github.com/repos/" + p.repo + "/releases" + (!p.tagPrefix.empty() ? "?per_page=30" : p.tag.empty() ? "/latest" : "/tags/" + p.tag);
        if (!(r.error = fetch(url, k, false)).empty()) return r;
        json_t* j = json_loads(body.c_str(), 0, nullptr);
        auto find = [](json_t* rel, const std::string& pat, std::string& file, std::string& link, std::string& sha, long long& size) {
            size_t i; json_t* a;
            json_array_foreach(json_object_get(rel, "assets"), i, a) {
                std::string n = str(a, "name");
                if (!wildcard(pat.c_str(), n.c_str())) continue;
                file = n; link = str(a, "browser_download_url"); size = json_integer_value(json_object_get(a, "size"));
                std::string d = str(a, "digest"); if (d.rfind("sha256:", 0) == 0) sha = d.substr(7);
                return true;
            }
            return false;
        };
        json_t* extra = json_loads(p.extra.c_str(), 0, nullptr);
        auto take = [&](json_t* rel) {
            Release t; t.done = true; t.version = str(rel, "tag_name");
            if (!find(rel, p.asset, t.file, t.url, t.sha256, t.size)) return false;
            size_t i; json_t* x;
            json_array_foreach(extra, i, x) {
                Part q; std::string as = str(x, "as");
                if (!find(rel, str(x, "asset"), q.file, q.url, q.sha256, q.size)) return false;
                q.dest = str(x, "dest") + "/" + (as.empty() ? q.file : as); q.keep = json_is_true(json_object_get(x, "keep"));
                if (!safeRel(q.dest.substr(1)) || q.dest.rfind("/switch/", 0) != 0) return false;
                t.parts.push_back(q);
            }
            r = t; return true;
        };
        if (p.tagPrefix.empty()) take(j);
        else { size_t i; json_t* rel; json_array_foreach(j, i, rel) if (str(rel, "tag_name").rfind(p.tagPrefix, 0) == 0 && take(rel)) break; }
        json_decref(extra); json_decref(j);
        if (r.url.empty()) r.error = "A versão mais nova não tem arquivo para Switch.";
        for (auto& q : r.parts) if (q.url.rfind("https://github.com/" + p.repo + "/", 0) != 0 || q.sha256.empty()) r.error = "Um dos arquivos do lançamento não é o esperado.";
        else if (r.url.rfind("https://github.com/" + p.repo + "/", 0) != 0) r.error = "O endereço do arquivo não é o esperado.";
    } else {
        static std::string cache;  // só a thread de trabalho usa
        if (cache.empty()) {
            if (!(r.error = fetch(std::string(HBAS) + "/repo.json", k, false)).empty()) return r;
            cache = body;
        }
        json_t* j = json_loads(cache.c_str(), 0, nullptr);
        if (!j) cache.clear();
        size_t i; json_t* a;
        json_array_foreach(json_object_get(j, "packages"), i, a) {
            if (str(a, "name") != p.name) continue;
            r.version = str(a, "version"); r.sha256 = str(a, "sha256"); r.md5 = str(a, "md5");
            r.size = json_integer_value(json_object_get(a, "filesize")) * 1024;
            r.file = p.name + ".zip"; r.url = std::string(HBAS) + "/zips/" + p.name + ".zip";
        }
        json_decref(j);
        if (r.url.empty()) r.error = "Este port não está mais na Homebrew App Store.";
    }
    return r;
}

// ---------------------------------------------------------------- registro
static std::string recordPath(const Port& p) { return ROOT + BASE + "/installed/" + p.id + ".json"; }
Installed readInstalled(const Port& p) {
    Installed in;
    if (p.kind == "guide") return in;
    in.present = exists(ROOT + p.nro);
    json_t* j = json_load_file(recordPath(p).c_str(), 0, nullptr);
    if (!j) return in;
    in.tracked = true; in.version = str(j, "version"); in.partial = json_is_true(json_object_get(j, "partial"));
    size_t i; json_t* v;
    json_array_foreach(json_object_get(j, "files"), i, v) if (json_is_string(v)) in.files.push_back(json_string_value(v));
    json_decref(j);
    return in;
}
static bool writeRecord(const Port& p, const std::string& version, const std::set<std::string>& files, bool partial) {
    std::string path = recordPath(p);
    if (!mkdirs(path)) return false;
    json_t* j = json_object(); json_t* a = json_array();
    for (auto& f : files) json_array_append_new(a, json_string(f.c_str()));
    json_object_set_new(j, "version", json_string(version.c_str()));
    json_object_set_new(j, "partial", json_boolean(partial));
    json_object_set_new(j, "files", a);
    bool ok = json_dump_file(j, path.c_str(), JSON_INDENT(1)) == 0;
    json_decref(j);
    return ok;
}

// ---------------------------------------------------------------- instalação
static bool safeRel(const std::string& n) {
    if (n.empty() || n[0] == '/' || n.find_first_of("\\:*?\"<>|") != std::string::npos) return false;
    for (unsigned char c : n) if (c < 32) return false;
    size_t s = 0;
    while (s <= n.size()) {
        size_t e = n.find('/', s); if (e == std::string::npos) e = n.size();
        std::string part = n.substr(s, e - s);
        if (part == ".." || part == "." || (part.empty() && e != n.size())) return false;
        s = e + 1;
    }
    return true;
}
bool mapEntry(const Port& p, std::string n, std::string& out) {
    out.clear();
    if (!safeRel(n)) return false;
    if (n.back() == '/') return true;
    for (int i = 0; i < p.strip; i++) {
        size_t s = n.find('/');
        if (s == std::string::npos) return true;
        n = n.substr(s + 1);
    }
    if (p.dest == "/") {  // pacote com a árvore do SD: só a pasta /switch é aceita
        if (n == "manifest.install" || n == "info.json" || n.find('/') == std::string::npos) return true;
        if (n.rfind("switch/", 0) != 0) return false;
        out = "/" + n;
    } else out = p.dest + "/" + n;
    return true;
}
static std::string replaceFile(const std::string& tmp, const std::string& dst) {
    remove(dst.c_str());
    return rename(tmp.c_str(), dst.c_str()) ? "Não foi possível gravar " + dst.substr(ROOT.size()) + "." : "";
}
static std::string unpack(const Port& p, const std::string& zip, std::set<std::string>& files) {
    std::unique_ptr<void, int (*)(void*)> z(unzOpen64(zip.c_str()), [](void* u) { return u ? unzClose(u) : 0; });
    if (!z) return "O arquivo baixado não é um zip válido.";
    // 1ª passada: valida tudo e soma o espaço, antes de tocar no cartão
    unsigned long long total = 0, done = 0; int count = 0;
    char name[1024]; std::string rel;
    for (int r = unzGoToFirstFile(z.get()); r != UNZ_END_OF_LIST_OF_FILE; r = unzGoToNextFile(z.get())) {
        unz_file_info64 fi;
        if (r != UNZ_OK || unzGetCurrentFileInfo64(z.get(), &fi, name, sizeof name, nullptr, 0, nullptr, 0) != UNZ_OK || fi.size_filename >= sizeof name)
            return "O arquivo zip está danificado.";
        if (!mapEntry(p, name, rel)) return "Pacote recusado: ele tenta gravar fora da pasta /switch.";
        if (!rel.empty()) { total += fi.uncompressed_size; count++; }
    }
    if (!count) return "O pacote está vazio.";
    if (lacksSpace((long long)total + (32ll << 20)))
        return "Falta espaço no cartão SD para extrair.";
    std::vector<char> buf(512 * 1024);
    for (int r = unzGoToFirstFile(z.get()); r == UNZ_OK; r = unzGoToNextFile(z.get())) {
        if (g_cancel) return "Cancelado.";
        unz_file_info64 fi;
        unzGetCurrentFileInfo64(z.get(), &fi, name, sizeof name, nullptr, 0, nullptr, 0);
        mapEntry(p, name, rel);
        if (rel.empty()) continue;
        std::string dst = ROOT + rel, tmp = dst + ".cais";
        if (!mkdirs(dst)) return "Não foi possível criar a pasta de " + rel + ".";
        if (unzOpenCurrentFile(z.get()) != UNZ_OK) return "O arquivo zip está danificado.";
        FILE* f = fopen(tmp.c_str(), "wb");
        int n = f ? 1 : -1; bool ok = f != nullptr;
        while (ok && !g_cancel && (n = unzReadCurrentFile(z.get(), buf.data(), buf.size())) > 0) {
            ok = fwrite(buf.data(), 1, n, f) == (size_t)n;
            done += n; g_progress = total ? (int)(done * 1000 / total) : 0;
        }
        if (f && fclose(f)) ok = false;
        bool crc = unzCloseCurrentFile(z.get()) == UNZ_OK;
        if (g_cancel || !ok || n < 0 || !crc) { remove(tmp.c_str()); return g_cancel ? "Cancelado." : "Falha ao gravar " + rel + "."; }
        files.insert(rel);
        std::string e = replaceFile(tmp, dst);
        if (!e.empty()) return e;
    }
    return "";
}
static std::string download(const std::string& url, const std::string& sha256, const std::string& md5, const std::string& tmp) {
    bool sha = !sha256.empty();
    Hash h(sha ? MBEDTLS_MD_SHA256 : MBEDTLS_MD_MD5); h.type = sha ? MBEDTLS_MD_SHA256 : MBEDTLS_MD_MD5;
    Sink k; k.h = &h; k.f = fopen(tmp.c_str(), "wb");
    if (!k.f) return "Não foi possível gravar no cartão SD.";
    std::string err = fetch(url, k, true);
    if (fclose(k.f) && err.empty()) err = "Falha ao gravar no cartão SD.";
    if (err.empty()) {
        std::string want = sha ? sha256 : md5, got = h.hex();
        std::transform(want.begin(), want.end(), want.begin(), ::tolower);
        if (got != want) err = "O arquivo baixado não confere com o original. Tente de novo.";
    }
    if (!err.empty()) remove(tmp.c_str());
    return err;
}
std::string installPort(const Port& p, const Release& r, const Stage& stage) {
    g_progress = 0;
    std::string tmp = ROOT + BASE + "/tmp/" + p.id + ".part";
    if (!mkdirs(tmp)) return "Não foi possível criar a pasta temporária no cartão.";
    long long total = r.size; for (auto& q : r.parts) total += q.size;
    if (lacksSpace(total + (32ll << 20)))
        return "Falta espaço no cartão SD para baixar.";
    if (r.sha256.empty() && r.md5.empty()) return "O servidor não informou a assinatura do arquivo, então não dá para conferir.";
    stage("Baixando");
    std::string err = download(r.url, r.sha256, r.md5, tmp);
    if (!err.empty()) return err;
    g_progress = 0;
    stage("Instalando");
    Installed old = readInstalled(p);
    std::set<std::string> files(old.files.begin(), old.files.end());
    bool zip = r.file.size() > 4 && r.file.compare(r.file.size() - 4, 4, ".zip") == 0;
    if (zip) err = unpack(p, tmp, files);
    else {
        std::string rel = p.dest + "/" + (p.rename.empty() ? r.file : p.rename);
        if (!safeRel(rel.substr(1)) || !mkdirs(ROOT + rel)) err = "Não foi possível criar a pasta do port.";
        else if ((err = replaceFile(tmp, ROOT + rel)).empty()) files.insert(rel);
    }
    remove(tmp.c_str());
    for (size_t i = 0; err.empty() && i < r.parts.size(); i++) {
        const Part& q = r.parts[i];
        if (q.keep && exists(ROOT + q.dest)) continue;  // ajustes que você já mudou ficam
        g_progress = 0; stage("Baixando " + q.file);
        if (!mkdirs(ROOT + q.dest)) { err = "Não foi possível criar a pasta de " + q.file + "."; break; }
        if ((err = download(q.url, q.sha256, "", tmp)).empty() && (err = replaceFile(tmp, ROOT + q.dest)).empty()) files.insert(q.dest);
        remove(tmp.c_str());
    }
    if (err.empty() && !exists(ROOT + p.nro)) err = "O pacote mudou de formato e o port não foi encontrado depois de instalar.";
    if (!files.empty() && !writeRecord(p, r.version, files, !err.empty()) && err.empty()) err = "O port foi instalado, mas o registro não pôde ser salvo.";
    return err;
}
std::string coverDir() { return ROOT + BASE + "/capas"; }
std::string coverCache(const std::string& id) { return ROOT + BASE + "/cache/" + id + ".img"; }
bool fetchCover(const Port& p, std::atomic<bool>& stop) {
    std::string dst = coverCache(p.id), body;
    if (p.cover.empty() || exists(dst) || !mkdirs(dst)) return false;
    Sink k; k.s = &body; k.max = 4 << 20; k.stop = &stop;
    if (!fetch(p.cover, k, false).empty()) return false;
    bool png = body.compare(0, 4, "\x89PNG") == 0, jpg = body.compare(0, 3, "\xff\xd8\xff") == 0;
    bool webp = body.compare(0, 4, "RIFF") == 0 && body.compare(8, 4, "WEBP") == 0;
    if (!png && !jpg && !webp) return false;
    FILE* f = fopen((dst + ".part").c_str(), "wb");
    if (!f) return false;
    bool ok = fwrite(body.data(), 1, body.size(), f) == body.size();
    if (fclose(f)) ok = false;
    if (!ok) { remove((dst + ".part").c_str()); return false; }
    return replaceFile(dst + ".part", dst).empty();
}
void prepareCoverDir(const std::vector<Port>& ports) {
    std::string path = coverDir() + "/LEIA-ME.txt";
    if (!mkdirs(path)) return;
    std::string t = "O Cais baixa as capas sozinho. Para trocar alguma, coloque aqui a sua imagem,\r\n"
                    "em PNG ou JPG, com o nome da lista abaixo. A sua sempre tem prioridade.\r\n"
                    "Exemplo: soh.png troca a capa de Ocarina of Time.\r\n"
                    "Para trocar também a imagem grande do topo, use o nome com _fundo: soh_fundo.png\r\n"
                    "Capa: em pé, 3:4, de 360x480 ou maior. Fundo: deitado, 1280x720 ou maior.\r\n"
                    "Cada imagem pode ter até 8 MB. No Cais, aperte Y para recarregar.\r\n\r\n";
    for (auto& p : ports) t += p.id + "  =  " + p.title + "\r\n";
    std::string old; char b[1024]; size_t n;
    if (FILE* f = fopen(path.c_str(), "rb")) { while ((n = fread(b, 1, sizeof b, f)) > 0) old.append(b, n); fclose(f); }
    if (old == t) return;
    if (FILE* f = fopen(path.c_str(), "wb")) { fwrite(t.data(), 1, t.size(), f); fclose(f); }
}
// ---------------------------------------------------------------- ports instalados por fora
static std::string nacpField(const std::string& path, bool version) {  // nome ou versão gravados dentro do .nro
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return "";
    unsigned char h[0x80], a[0x38]; std::string name; uint32_t size = 0; uint64_t off = 0, len = 0;
    if (fread(h, 1, sizeof h, f) == sizeof h && !memcmp(h + 0x10, "NRO0", 4)) {
        memcpy(&size, h + 0x18, 4);
        if (!fseek(f, size, SEEK_SET) && fread(a, 1, sizeof a, f) == sizeof a && !memcmp(a, "ASET", 4)) {
            memcpy(&off, a + 0x18, 8); memcpy(&len, a + 0x20, 8);
            char n[0x201];
            if (version) {
                if (len >= 0x4000 && !fseek(f, (long)(size + off + 0x3060), SEEK_SET) && fread(n, 1, 0x10, f) == 0x10) { n[0x10] = 0; name = n; }
            } else for (int l = 0; len >= 0x4000 && l < 16 && name.empty(); l++) {
                if (fseek(f, (long)(size + off + l * 0x300), SEEK_SET) || fread(n, 1, 0x200, f) != 0x200) break;
                n[0x200] = 0; name = n;
            }
        }
    }
    fclose(f);
    return name;
}
static std::string nacpName(const std::string& path) { return nacpField(path, false); }
static std::string lower(std::string s) { for (auto& c : s) c = (char)tolower((unsigned char)c); return s; }
static bool hasMatch(const std::string& dir, const std::string& pat) {  // sem diferença de maiúsculas
    DIR* d = opendir((ROOT + dir).c_str()); if (!d) return false;
    bool ok = false; std::string lp = lower(pat);
    while (dirent* e = readdir(d)) if (e->d_name[0] != '.' && wildcard(lp.c_str(), lower(e->d_name).c_str())) { ok = true; break; }
    closedir(d); return ok;
}
int checkFiles(const Port& p, const std::string& at) {
    if (p.check.empty()) return -1;
    std::string dir = at.substr(0, at.rfind('/'));
    if (p.check.size() == 1 && p.check[0] == "*") {
        Installed in = readInstalled(p); std::set<std::string> mine(in.files.begin(), in.files.end());
        DIR* d = opendir((ROOT + dir).c_str()); if (!d) return 0;
        bool any = false;
        while (dirent* e = readdir(d)) {
            std::string n = e->d_name, r = dir + "/" + n, l = lower(n);
            if (n[0] == '.' || mine.count(r) || (l.size() > 4 && l.compare(l.size() - 4, 4, ".nro") == 0)) continue;
            if (l.size() > 5 && (l.compare(l.size() - 5, 5, ".json") == 0 || l.compare(l.size() - 4, 4, ".ini") == 0 || l.compare(l.size() - 4, 4, ".log") == 0)) continue;  // configurações que o port cria sozinho
            any = true; break;
        }
        closedir(d); return any ? 2 : 0;
    }
    for (auto& group : p.check) {
        bool ok = false; std::stringstream ss(group); std::string alt;
        while (!ok && std::getline(ss, alt, '|')) {
            size_t s = alt.rfind('/');
            ok = s == std::string::npos ? hasMatch(dir, alt) : hasMatch(dir + "/" + alt.substr(0, s), alt.substr(s + 1));
        }
        if (!ok) return 0;
    }
    return 1;
}
std::string nroVersion(const std::string& path) { return nacpField(path, true); }
std::string latestTag(const std::string& repo) {
    std::string body; Sink k; k.s = &body; k.max = 4 << 20;
    if (!fetch("https://api.github.com/repos/" + repo + "/releases/latest", k, false).empty()) return "";
    json_t* j = json_loads(body.c_str(), 0, nullptr); std::string t = str(j, "tag_name"); json_decref(j);
    return t;
}
static std::string squash(const std::string& s) { std::string o; for (unsigned char c : s) if (isalnum(c)) o += (char)tolower(c); return o; }
std::map<std::string, std::string> scanSwitch(const std::vector<Port>& ports) {
    std::vector<std::string> nros;
    std::function<void(const std::string&, int)> walk = [&](const std::string& rel, int depth) {
        DIR* d = opendir((ROOT + rel).c_str());
        if (!d) return;
        while (dirent* e = readdir(d)) {
            std::string n = e->d_name, r = rel + "/" + n;
            if (n.empty() || n[0] == '.') continue;
            if (n.size() > 4 && !strcasecmp(n.c_str() + n.size() - 4, ".nro")) nros.push_back(r);
            else if (depth < 2 && strcasecmp(n.c_str(), "Cais") && isDir(ROOT + r)) walk(r, depth + 1);
        }
        closedir(d);
    };
    walk("/switch", 0);
    std::map<std::string, std::string> names, found; std::set<std::string> taken;
    auto wanted = [&](const Port& p) { return p.kind != "guide" && !p.nro.empty() && !exists(ROOT + p.nro) && !found.count(p.id); };
    for (auto& p : ports) {  // primeiro pelo nome do arquivo, que é mais certeiro
        if (!wanted(p)) continue;
        std::string base = p.nro.substr(p.nro.rfind('/') + 1);
        for (auto& r : nros) if (!taken.count(r) && !strcasecmp(r.substr(r.rfind('/') + 1).c_str(), base.c_str())) { found[p.id] = r; taken.insert(r); break; }
    }
    for (auto& p : ports) {  // depois pelo nome gravado no .nro; cada arquivo vale para um jogo só
        if (!wanted(p)) continue;
        for (auto& r : nros) {
            if (taken.count(r)) continue;
            if (!names.count(r)) names[r] = squash(nacpName(ROOT + r));
            const std::string& n = names[r];
            if (!n.empty() && (n == squash(p.title) || n == squash(p.by))) { found[p.id] = r; taken.insert(r); break; }
        }
    }
    return found;
}

// ---------------------------------------------------------------- ajustes de cada port
static std::string settingsPath() { return ROOT + BASE + "/ajustes.json"; }
std::string readSetting(const std::string& id, const std::string& key) {
    json_t* j = json_load_file(settingsPath().c_str(), 0, nullptr);
    std::string r = str(json_object_get(j, id.c_str()), key.c_str());
    json_decref(j);
    return r;
}
void writeSetting(const std::string& id, const std::string& key, const std::string& value) {
    std::string path = settingsPath();
    if (!mkdirs(path)) return;
    json_t* j = json_load_file(path.c_str(), 0, nullptr);
    if (!json_is_object(j)) { json_decref(j); j = json_object(); }
    json_t* o = json_object_get(j, id.c_str());
    if (!json_is_object(o)) { o = json_object(); json_object_set_new(j, id.c_str(), o); }
    json_object_set_new(o, key.c_str(), json_string(value.c_str()));
    if (!json_dump_file(j, (path + ".part").c_str(), JSON_INDENT(1))) replaceFile(path + ".part", path);
    json_decref(j);
}
std::vector<std::string> gfxNames(const Port& p) {
    std::vector<std::string> n;
    json_t* l = json_loads(p.gfx.c_str(), 0, nullptr);
    size_t i; json_t* v;
    json_array_foreach(l, i, v) n.push_back(str(v, "name"));
    json_decref(l);
    return n;
}
static bool copyFile(const std::string& from, const std::string& to) {
    FILE* a = fopen(from.c_str(), "rb"); if (!a) return false;
    FILE* b = fopen(to.c_str(), "wb"); if (!b) { fclose(a); return false; }
    char buf[8192]; size_t n; bool ok = true;
    while ((n = fread(buf, 1, sizeof buf, a)) > 0) if (fwrite(buf, 1, n, b) != n) { ok = false; break; }
    fclose(a); if (fclose(b)) ok = false;
    return ok;
}
// Muda só as chaves do preset no arquivo do port; o resto fica como está. Guarda uma cópia do original na primeira vez.
std::string applyGfx(const Port& p, const std::string& nroAt, int preset) {
    json_t* list = json_loads(p.gfx.c_str(), 0, nullptr);
    json_t* pre = json_array_get(list, preset);
    std::string err, file = ROOT + nroAt.substr(0, nroAt.rfind('/')) + "/" + str(pre, "file");
    json_t* cfg = nullptr;
    if (!json_is_object(pre) || str(pre, "file").empty() || !safeRel(str(pre, "file"))) err = "Preset inválido.";
    else if (exists(file) && !json_is_object(cfg = json_load_file(file.c_str(), 0, nullptr))) err = "O arquivo de configuração do port não pôde ser lido. Abra o port uma vez e tente de novo.";
    else {
        if (!cfg) cfg = json_object();
        if (exists(file) && !exists(file + ".cais-original")) copyFile(file, file + ".cais-original");
        const char* k; json_t* v;
        json_object_foreach(json_object_get(pre, "set"), k, v) {
            json_t* node = cfg; std::string key = k; size_t s;
            while ((s = key.find('.')) != std::string::npos) {
                std::string part = key.substr(0, s); key = key.substr(s + 1);
                json_t* next = json_object_get(node, part.c_str());
                if (!json_is_object(next)) { next = json_object(); json_object_set_new(node, part.c_str(), next); }
                node = next;
            }
            const char* t = json_string_value(v);
            if (json_is_null(v)) json_object_del(node, key.c_str());
            else if (t && !strncmp(t, "f:", 2)) json_object_set_new(node, key.c_str(), json_real(atof(t + 2)));
            else json_object_set(node, key.c_str(), v);
        }
        if (!mkdirs(file) || json_dump_file(cfg, (file + ".part").c_str(), JSON_INDENT(4))) err = "Não foi possível gravar a configuração do port.";
        else err = replaceFile(file + ".part", file);
    }
    json_decref(cfg); json_decref(list);
    return err;
}
// ---------------------------------------------------------------- remover e saves
static bool folderOk(const std::string& d) {  // só subpastas de /switch, nunca a própria nem a do Cais
    if (d.size() < 9 || d.rfind("/switch/", 0) != 0 || !safeRel(d.substr(1))) return false;
    std::string top = d.substr(8, d.find('/', 8) == std::string::npos ? std::string::npos : d.find('/', 8) - 8);
    return !top.empty() && strcasecmp(top.c_str(), "Cais");
}
static void listTree(const std::string& rel, int depth, std::vector<std::string>& files) {
    DIR* d = opendir((ROOT + rel).c_str());
    if (!d) return;
    while (dirent* e = readdir(d)) {
        std::string n = e->d_name;
        if (n == "." || n == "..") continue;
        std::string r = rel + "/" + n;
        if (isDir(ROOT + r)) { if (depth < 8) listTree(r, depth + 1, files); } else files.push_back(r);
    }
    closedir(d);
}
static bool rmTree(const std::string& rel) {
    std::vector<std::string> files; listTree(rel, 0, files);
    bool ok = true;
    for (auto& f : files) if (remove((ROOT + f).c_str())) ok = false;
    std::function<void(const std::string&)> dirs = [&](const std::string& r) {
        DIR* d = opendir((ROOT + r).c_str()); if (!d) return;
        std::vector<std::string> sub;
        while (dirent* e = readdir(d)) { std::string n = e->d_name; if (n != "." && n != ".." && isDir(ROOT + r + "/" + n)) sub.push_back(r + "/" + n); }
        closedir(d);
        for (auto& s : sub) dirs(s);
        rmdir((ROOT + r).c_str());
    };
    dirs(rel);
    return ok && !exists(ROOT + rel);
}
static std::string folderOf(const std::string& at) { return at.substr(0, at.rfind('/')); }
// A pasta só é apagada inteira se não tiver outro app dentro
static bool otherApps(const std::string& folder, const std::string& at) {
    std::vector<std::string> files; listTree(folder, 0, files);
    for (auto& f : files) if (f.size() > 4 && !strcasecmp(f.c_str() + f.size() - 4, ".nro") && strcasecmp(f.c_str(), at.c_str())) return true;
    return false;
}
std::string removePort(const Port& p, const std::string& at, bool keepData) {
    Installed in = readInstalled(p);
    std::string folder = folderOf(at);
    bool wipe = !keepData && folderOk(folder) && !otherApps(folder, at);
    if (!in.tracked) {  // instalado por outro app: o Cais não sabe quais arquivos são dele
        if (wipe) return rmTree(folder) ? "" : "Alguns arquivos não puderam ser apagados.";
        if (remove((ROOT + at).c_str())) return "Não foi possível apagar " + at + ".";
        return keepData ? "" : "Só o .nro foi apagado: a pasta tem outros apps ou não é uma pasta do port.";
    }
    if (wipe && !rmTree(folder)) return "Alguns arquivos não puderam ser apagados.";
    std::set<std::string> dirs; std::set<std::string> left;
    for (auto& f : in.files) {
        if (f.rfind("/switch/", 0) != 0 || !safeRel(f.substr(1))) continue;
        if (remove((ROOT + f).c_str()) && exists(ROOT + f)) left.insert(f);
        for (size_t s = f.rfind('/'); s != std::string::npos && s > 7; s = f.rfind('/', s - 1)) dirs.insert(f.substr(0, s));
    }
    for (auto it = dirs.rbegin(); it != dirs.rend(); ++it) rmdir((ROOT + *it).c_str());  // só apaga pastas vazias
    if (!left.empty()) { writeRecord(p, in.version, left, true); return "Alguns arquivos não puderam ser apagados."; }
    remove(recordPath(p).c_str());
    return !keepData && !wipe ? "Os arquivos do port foram apagados, mas a pasta ficou: ela tem outros apps ou não é uma pasta do port." : "";
}
static bool looksLikeSave(const std::string& rel) {
    std::string l; for (unsigned char c : rel) l += (char)tolower(c);
    if (l.size() > 13 && l.compare(l.size() - 13, 13, ".cais-original") == 0) return false;
    if (l.find("sav") != std::string::npos) return true;
    for (const char* e : {".srm", ".ssg", ".sv", ".sram", ".eep", ".fla"}) { size_t n = strlen(e); if (l.size() > n && l.compare(l.size() - n, n, e) == 0) return true; }
    return false;
}
// Saves: dentro da pasta do port, o que tem "sav" no caminho ou extensão de save e não foi o Cais que instalou
std::vector<SaveFile> findSaves(const Port& p, const std::string& at) {
    std::vector<SaveFile> v;
    std::string folder = folderOf(at);
    if (!folderOk(folder)) return v;
    Installed in = readInstalled(p); std::set<std::string> mine(in.files.begin(), in.files.end());
    std::vector<std::string> files; listTree(folder, 0, files);
    for (auto& f : files) {
        std::string rel = f.substr(folder.size() + 1);
        if (mine.count(f) || !looksLikeSave(rel)) continue;
        struct stat st; if (stat((ROOT + f).c_str(), &st)) continue;
        v.push_back({rel, (long long)st.st_size, (long long)st.st_mtime});
    }
    std::sort(v.begin(), v.end(), [](const SaveFile& a, const SaveFile& b) { return a.when > b.when; });
    return v;
}
static std::string backupRoot(const std::string& id) { return ROOT + BASE + "/saves/" + id; }
std::vector<std::string> saveBackups(const std::string& id) {
    std::vector<std::string> v;
    if (DIR* d = opendir(backupRoot(id).c_str())) { while (dirent* e = readdir(d)) if (e->d_name[0] != '.') v.push_back(e->d_name); closedir(d); }
    std::sort(v.rbegin(), v.rend());
    return v;
}
std::string backupSaves(const Port& p, const std::string& at, std::string* name) {
    auto saves = findSaves(p, at);
    if (saves.empty()) return "Nenhum save encontrado.";
    time_t t = time(nullptr); char tm[32]; strftime(tm, sizeof tm, "%Y-%m-%d_%H%M", localtime(&t));
    std::string stamp = tm;  // duas cópias no mesmo minuto ganham -2, -3: uma nunca escreve por cima da outra
    for (int n = 2; exists(backupRoot(p.id) + "/" + stamp); n++) stamp = std::string(tm) + "-" + std::to_string(n);
    std::string dir = backupRoot(p.id) + "/" + stamp, folder = folderOf(at);
    for (auto& s : saves) {
        std::string to = dir + "/" + s.rel;
        if (!mkdirs(to) || !copyFile(ROOT + folder + "/" + s.rel, to)) return "Não foi possível copiar " + s.rel + ".";
    }
    if (name) *name = stamp;
    return "";
}
std::string restoreSaves(const Port& p, const std::string& at, const std::string& backup) {
    if (!safeRel(backup) || backup.find('/') != std::string::npos) return "Cópia inválida.";
    std::string from = backupRoot(p.id) + "/" + backup, folder = folderOf(at);
    if (!folderOk(folder)) return "Pasta do port inválida.";
    std::vector<std::string> files; std::string rootRel = from.substr(ROOT.size()); listTree(rootRel, 0, files);
    if (files.empty()) return "A cópia está vazia.";
    std::string before; backupSaves(p, at, &before);  // guarda o estado atual antes de sobrescrever
    for (auto& f : files) {
        std::string rel = f.substr(rootRel.size() + 1), to = ROOT + folder + "/" + rel;
        if (!safeRel(rel) || !mkdirs(to) || !copyFile(ROOT + f, to + ".part") || !replaceFile(to + ".part", to).empty()) return "Não foi possível restaurar " + rel + ".";
    }
    return "";
}
