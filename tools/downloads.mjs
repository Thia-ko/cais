// Conta quantas vezes cada port foi baixado: soma dos downloads dos lançamentos no GitHub
// (só os arquivos de Switch) e o contador da Homebrew App Store. Grava tools/downloads.json, que o catalog.mjs lê.
// Uso: node tools/downloads.mjs  (precisa do gh com login, para não esbarrar no limite da API)
import { execFileSync } from "node:child_process";
import fs from "node:fs";
const cat = JSON.parse(fs.readFileSync(new URL("../romfs/catalog.json", import.meta.url)));
const out = {};
const hbas = await (await fetch("https://switch.cdn.fortheusers.org/repo.json")).json();
for (const p of cat.ports) {
  if (p.kind === "github") {
    const pages = JSON.parse(execFileSync("gh", ["api", "--paginate", "--slurp", `repos/${p.repo}/releases?per_page=100`], { encoding: "utf8", maxBuffer: 64 << 20 }));
    // Só os arquivos de Switch: muitos desses projetos também lançam versões para PC no mesmo lugar
    const pat = new RegExp("^" + p.asset.split("*").map(t => t.replace(/[.+?^${}()|[\]\\]/g, "\\$&")).join(".*") + "$", "i");
    const sw = a => pat.test(a.name) || /switch|nswitch|[-_.]nx\b|\.nro$/i.test(a.name);
    out[p.id] = pages.flat().reduce((n, r) => n + r.assets.filter(sw).reduce((m, a) => m + a.download_count, 0), 0);
  } else if (p.kind === "hbas") {
    const a = hbas.packages.find(x => x.name === p.name);
    if (a) out[p.id] = a.app_dls ?? 0;
  }
}
out._date = new Date().toISOString().slice(0, 10);
fs.writeFileSync(new URL("downloads.json", import.meta.url), JSON.stringify(out, null, 1) + "\n");
console.log(out);
