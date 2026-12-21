#include "../source/core.hpp"
#include <cstdio>
#include <curl/curl.h>
#include <fstream>
#include <thread>
static int bad = 0;
static void ok(bool c, const std::string& n) { printf("%s %s\n", c ? "ok  " : "ERRO", n.c_str()); if (!c) bad++; }
int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    ROOT = "/tmp/sd2"; curl_global_init(CURL_GLOBAL_DEFAULT);
    std::vector<std::string> rails; auto ports = loadCatalog("romfs/catalog.json", rails);
    std::string only = argc > 1 ? argv[1] : "";
    if (only == "unit") {
        Port root; root.dest = "/"; Port d; d.dest = "/switch/x"; Port s = d; s.strip = 1; std::string o;
        ok(!mapEntry(root, "../a", o), "recusa ../"); ok(!mapEntry(d, "a/../../b", o), "recusa .. no meio");
        ok(!mapEntry(d, "/abs", o), "recusa caminho absoluto"); ok(!mapEntry(d, "a\\..\\b", o), "recusa barra invertida");
        ok(!mapEntry(d, "sdmc:/x", o), "recusa dois-pontos"); ok(!mapEntry(root, "atmosphere/contents/x/exefs.nsp", o), "recusa pasta atmosphere");
        ok(!mapEntry(s, "a/../b", o), "recusa .. com strip");
        ok(mapEntry(root, "switch/a/b.nro", o) && o == "/switch/a/b.nro", "aceita switch/"); ok(mapEntry(s, "top/a.nro", o) && o == "/switch/x/a.nro", "strip");
        ok(mapEntry(root, "manifest.install", o) && o.empty(), "ignora manifest");
        for (auto& p : ports) if (p.kind != "guide") ok(p.nro.rfind("/switch/", 0) == 0 && (p.dest == "/" || p.nro.rfind(p.dest + "/", 0) == 0), "caminho de " + p.id);
        Port f; f.id = "falso"; f.kind = "github"; f.dest = "/switch/falso"; f.nro = "/switch/falso/a.nro";
        for (auto& p : ports) if (p.id == "2048") { Release r = resolveRelease(p); r.sha256 = std::string(64, '0'); ok(installPort(p, r, [](const std::string&) {}).find("não confere") != std::string::npos, "recusa arquivo com hash errado"); ok(!readInstalled(p).present && !readInstalled(p).tracked, "nada ficou instalado"); }
    } else for (auto& p : ports) {
        if (p.kind == "guide" || (only != "resolve" && p.id != only)) continue;
        Release r = resolveRelease(p);
        ok(r.error.empty(), p.id + " " + r.version + " " + r.file + " " + std::to_string(r.size >> 20) + "MB " + (r.sha256.empty() ? r.md5.empty() ? "SEM HASH" : "md5" : "sha256") + " " + r.error);
        if (only == "resolve" || !r.error.empty()) continue;
        std::string e = installPort(p, r, [](const std::string&) {}); Installed in = readInstalled(p);
        ok(e.empty() && in.present && in.tracked && !in.partial, "instalou " + p.id + " (" + std::to_string(in.files.size()) + " arquivos) " + e);
        e = removePort(p); ok(e.empty() && !readInstalled(p).present, "removeu " + p.id + " " + e);
    }
    return bad;
}
