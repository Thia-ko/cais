// Fonte do catálogo. Rode: node tools/catalog.mjs  (gera romfs/catalog.json e os SVGs das capas)
import fs from "node:fs";
const rom = "Use a sua própria cópia do jogo: o port não traz os arquivos dele.";
const g = (id, title, rail, repo, asset, o) => ({ id, title, rail, kind: "github", repo, asset, ...o });
const h = (id, title, rail, name, nro, o) => ({ id, title, rail, kind: "hbas", name, nro, dest: "/", ...o });
const s2 = (id, title, o) => ({ id, title, rail: "Switch 2", kind: "guide", by: "Ounce2NX", ...o });
export const ports = [
 g("soh","Ocarina of Time","Zelda","timschneeb/Shipwright-Switch","soh-nx.zip",{by:"Ship of Harkinian",dest:"/switch/soh",nro:"/switch/soh/soh.nro",full:true,desc:"O clássico do Nintendo 64 rodando nativo, com tela larga, mods e muitas melhorias opcionais.",need:"oot.o2r em /switch/soh, gerado no PC a partir da sua ROM.",c:["#1f6b4a","#d9a441"],art:"ocarina"}),
 g("2ship","Majora's Mask","Zelda","reflex909/2ship2harkinian-Switch","2ship-switch.zip",{by:"2 Ship 2 Harkinian",dest:"/",nro:"/switch/2ship-switch/2ship.nro",full:true,desc:"Três dias até a lua cair. Port nativo com giroscópio e vibração.",need:"mm.o2r em /switch/2ship-switch, gerado no PC com a versão 5.0.1.",c:["#4b2a63","#e2793f"],art:"moon"}),
 g("oot3d","Ocarina of Time 3D","Zelda","JohnUzoka/TriAevum-Switch","oot3dre-*-switch.zip",{by:"TriAevum",dest:"/",nro:"/switch/oot3dre/oot3d_native_game.nro",full:true,desc:"A versão do 3DS, com toque na tela e importação do cartucho na primeira abertura.",need:"Dump descriptografado do seu cartucho em /switch/oot3dre.",c:["#15616b","#f0c65a"],art:"sword"}),
 g("dusk","Twilight Princess","Zelda","souldbminerr/dusklight-nx","dusklight.nro",{by:"Dusklight NX",dest:"/switch/dusklight",nro:"/switch/dusklight/dusklight.nro",full:true,desc:"Hyrule ao anoitecer. O autor indica 30 fps constantes, em 720p no portátil.",need:"Sua ISO, com o nome game.iso, em /switch/dusklight.",c:["#59402f","#e8b04a"],art:"dusk"}),
 g("tmc","The Minish Cap","Zelda","HayatoG/tmc","TMC-Switch-USA-*.nro",{by:"HayatoG",dest:"/switch/tmc",rename:"tmc_switch.nro",nro:"/switch/tmc/tmc_switch.nro",full:true,desc:"A aventura em miniatura do Game Boy Advance, recompilada para rodar sem emulador.",need:"Sua ROM americana (.gba) em /switch/tmc. O nome não importa.",c:["#3f7d2c","#e6503c"],art:"leaf"}),
 g("mkdd","Mario Kart: Double Dash!!","Nintendo","digdat0/mkdd-nx","MKDD-NX.nro",{by:"digdat0",dest:"/switch/MKDD-NX",nro:"/switch/MKDD-NX/MKDD-NX.nro",full:true,desc:"Dois pilotos por kart, texturas HD, itens novos e suporte a mods.",need:"Seu disco americano (GM4E01) em /switch/MKDD-NX.",c:["#c43a2b","#ffd34e"],art:"wheel"}),
 g("acgc","Animal Crossing","Nintendo","digdat0/ACGC-Switch-Port","AnimalCrossing-gcNX.nro",{by:"digdat0",dest:"/switch/AnimalCrossing-gcNX",nro:"/switch/AnimalCrossing-gcNX/AnimalCrossing-gcNX.nro",full:true,desc:"A primeira vila, do GameCube, rodando nativa.",need:"Seu disco americano (GAFE01) em .iso, .gcm ou .ciso, na pasta do port.",c:["#3c8f6b","#f3d7a0"],art:"house"}),
 g("ghost","Super Mario 64","Nintendo","HarbourMasters/Ghostship","Mary-Celeste-Alfa-Switch.zip",{by:"Ghostship",tag:"2.0.0",dest:"/switch/ghostship",nro:"/switch/ghostship/Ghostship.nro",full:true,desc:"O castelo e seus quadros em tela larga. A 2.0.0 é a última versão do projeto com arquivo para Switch.",need:"Sua ROM americana ou japonesa em .z64.",c:["#2f62b5","#f2c230"],art:"star"}),
 g("dock","Banjo-Kazooie","Nintendo","PalindromicBreadLoaf/Docklight","Docklight-*.zip",{by:"Docklight",strip:1,dest:"/switch/Lighthouse",nro:"/switch/Lighthouse/Lighthouse.nro",full:true,desc:"O urso e o pássaro em um port nativo do projeto Lighthouse.",need:"bk.o2r em /switch/Lighthouse, gerado no PC.",c:["#2b7f94","#f28c38"],art:"mountain"}),
 g("pd","Perfect Dark","Nintendo","perfect-dark-pc-port/perfect_dark","pd-arm64-nswitch.zip",{by:"perfect_dark",tag:"ci-dev-build",strip:1,dest:"/switch",nro:"/switch/perfectdark/pd.arm64.nro",full:true,desc:"Espionagem do Nintendo 64 com mira moderna e alta resolução.",need:"pd.ntsc-final.z64 em /switch/perfectdark/data.",c:["#24262e","#e0463f"],art:"target"}),
 g("unleashed","Sonic Unleashed","Sonic","ChanseyIsTheBest/UnleashedRecomp-NX","UnleashedRecomp.nro",{by:"UnleashedRecomp NX",dest:"/switch/UnleashedRecomp",nro:"/switch/UnleashedRecomp/UnleashedRecomp.nro",full:true,desc:"A versão de Xbox 360 recompilada. É pesado: vale testar com overclock moderado.",need:"Os arquivos do seu jogo de Xbox 360 na pasta do port.",c:["#1c4fa0","#ff8b3d"],art:"planet"}),
 h("s3air","Sonic 3 A.I.R.","Sonic","Sonic3-AIR","/switch/sonic3air/Sonic3AIR.nro",{by:"Eukaryot",desc:"Sonic 3 & Knuckles refeito em tela larga, com trilha remasterizada e mods.",need:"Sua ROM de Sonic 3 & Knuckles na pasta do port.",c:["#1577b8","#f7d23e"],art:"rings"}),
 h("srb2","Sonic Robo Blast 2","Sonic","sonicroboblast2","/switch/srb2switch22/srb2switch22.nro",{by:"Craftyawesome",ready:true,desc:"Jogo de fãs completo em 3D, feito sobre o motor de Doom.",need:"Nada. É só instalar e jogar.",c:["#2356c7","#5fd0a5"],art:"hills"}),
 h("srb2k","SRB2Kart","Sonic","SRB2Kart","/switch/kartswitch/kartswitch.nro",{by:"Craftyawesome",ready:true,desc:"Corrida de kart com jogo online e muitas pistas. A abertura demora um pouco.",need:"Nada. É só instalar e jogar.",c:["#d1495b","#ffd166"],art:"flag"}),
 h("smw","Super Mario War","Livres","supermariowar-nx","/switch/smw/smw.nro",{by:"retronx-team",ready:true,desc:"Quem pisa mais vence. Ótimo para jogar com amigos no mesmo console.",need:"Nada. É só instalar e jogar.",c:["#e4572e","#76c7c0"],art:"blocks"}),
 h("nxe","Cave Story","Livres","nxengine","/switch/nxengine-evo/NXEngine-Evo-v2.6.5-Switch.nro",{by:"NXEngine-evo",ready:true,desc:"O clássico gratuito de 2004 em um motor aberto.",need:"Nada. É só instalar e jogar.",c:["#46305c","#69c3b4"],art:"cave"}),
 h("ottd","OpenTTD","Livres","OpenTTD","/switch/openttd/openttd.nro",{by:"rsn8887",ready:true,desc:"Construa uma empresa de transportes com trens, estradas e aviões.",need:"Nada para começar.",c:["#356a55","#f0b84b"],art:"train"}),
 h("2048","2048","Livres","2048","/switch/2048.nro",{by:"TooTallNate",ready:true,desc:"Junte os blocos até chegar a 2048. Pequeno e viciante.",need:"Nada. É só instalar e jogar.",c:["#d98236","#fbe3b5"],art:"tiles"}),
 g("hl2","Half-Life 2","PC","NaGaa95/hl2_nx","hl2_nx.nro",{by:"NaGaa95",dest:"/switch/hl2_nx",nro:"/switch/hl2_nx/hl2_nx.nro",full:true,desc:"City 17 no portátil. A instalação dos dados é manual e tem vários passos.",need:"Os dados do seu jogo e as bibliotecas do app Android. Veja o guia no GitHub do port.",c:["#5b4a35","#f08a24"],art:"tower"}),
 g("gtasa","GTA: San Andreas","PC","NaGaa95/gtasa_nx","gtasa_nx.nro",{by:"NaGaa95",dest:"/switch/gtasa",nro:"/switch/gtasa/gtasa_nx.nro",full:true,desc:"A versão de celular adaptada para o Switch.",need:"Os arquivos do seu jogo de Android em /switch/gtasa. Veja o guia no GitHub do port.",c:["#a8452c","#f6b95b"],art:"palms"}),
 h("fh2","Heroes of Might and Magic II","PC","fheroes2","/switch/fheroes2/fheroes2.nro",{by:"fheroes2",desc:"Estratégia por turnos com motor novo e suporte a toque.",need:"As pastas ANIM, DATA, MAPS e MUSIC do seu jogo em /switch/fheroes2.",c:["#6d2f2f","#e2b75a"],art:"castle"}),
 h("orct2","RollerCoaster Tycoon 2","PC","openrct2","/switch/openrct2/openrct2.nro",{by:"rsn8887",desc:"Monte o parque e as montanhas-russas com o motor aberto OpenRCT2.",need:"Os arquivos do RollerCoaster Tycoon 2 original.",c:["#2a7f62","#f25f5c"],art:"coaster"}),
 s2("bananza","Donkey Kong Bananza",{oc:true,desc:"Experimental no Switch 1 e exige overclock.",need:"sys-clk na bateria: CPU 1581, GPU 614, RAM 1600.\nRender 768x432, sombras Off, Level of detail Lower.\nSe cair muito: Level of detail Lowest e render 640x360.",c:["#8a4b1c","#ffd23f"],art:"bananas"}),
 g("ootr","Ocarina of Time (remake)","Zelda","arthur-moebios/Ounce2NX","Ounce2NX.nro",{tag_prefix:"zelda-",by:"Ounce2NX, fork de arthur-moebios",dest:"/switch/ounce2nx-zelda",rename:"Ounce2NX-Zelda.nro",nro:"/switch/ounce2nx-zelda/Ounce2NX-Zelda.nro",
   extra:[{asset:"game.ini",dest:"/switch/ounce2nx/games/oot-test"},{asset:"settings.ini",dest:"/switch/ounce2nx/games/oot-test",keep:true},{asset:"Zelda-Teste-*.nsp",dest:"/switch/ounce2nx/install",as:"Zelda-Ocarina-remake.nsp"}],
   desc:"O remake do Switch 2 rodando no Switch 1, em teste. Faltam efeitos e detalhes, e campo aberto ainda é lento.",
   need:"No PC: o seu dump do jogo (update 131072) e o pacote de shaders, feitos com o app do Ounce2NX deste fork.\nNo Switch: instale /switch/ounce2nx/install/Zelda-Ocarina-remake.nsp pelo Sphaira e abra o jogo pela tela inicial.",
   c:["#2d5a3c","#e9c46a"],art:"ocarina"}),
 s2("pokopia","Pokopia",{desc:"Roda a 30 fps, com quedas em áreas cheias. Não exige overclock.",need:"Render padrão de 960x540.\nGere o jogo a partir do seu dump, no app do Ounce2NX para PC.",c:["#4d8f7b","#f5a9b8"],art:"sprout"}),
 s2("mtf","Mario Tennis Fever",{desc:"Roda bem a 30 fps sem overclock.",need:"Render padrão de 960x540.\nGere o jogo a partir do seu dump, no app do Ounce2NX para PC.",c:["#c8402f","#d8e84a"],art:"ball"}),
 s2("ff","Fast Fusion",{desc:"Tem perfil pronto e não exige overclock. Ainda sem medições de fps.",need:"Render padrão de 960x540.\nGere o jogo a partir do seu dump, no app do Ounce2NX para PC.",c:["#1f3f77","#ff5d5d"],art:"ship"}),
 s2("mew","Mewgenics",{desc:"Perfil experimental, sem exigência de overclock. Ainda sem medições de fps.",need:"Render padrão de 1024x576.\nGere o jogo a partir do seu dump, no app do Ounce2NX para PC.",c:["#6b5a7a","#f1b9a5"],art:"cat"}),
 g("mk64","Mario Kart 64","Nintendo","HarbourMasters/SpaghettiKart","Spaghettify-*-Switch.zip",{"by":"SpaghettiKart","tag":"0.9.9.1","dest":"/switch","nro":"/switch/Spaghettify-Switch/Spaghettify.nro","full":true,"desc":"O kart do Nintendo 64 em tela larga, com mods e pistas extras.","need":"mk64.o2r gerado no PC a partir da sua ROM .z64, na pasta /switch/Spaghettify-Switch.","c":["#d4352b","#f2c14e"],"art":"wheel"}),
 g("ssb","Super Smash Bros.","Nintendo","delsonazevedo/BattleShip-Switch","BattleShip-Switch.zip",{"dest":"/","nro":"/switch/BattleShip/BattleShip.nro","full":true,"by":"BattleShip","desc":"A primeira luta da turma da Nintendo, rodando nativo.","need":"Os arquivos gerados a partir da sua ROM americana, em /switch/BattleShip.","c":["#c0392b","#f5d76e"],"art":"target"}),
 g("conker","Conker's Bad Fur Day","Nintendo","DomazinUS/CBFD-Switch","ConkerRecomp.nro",{"dest":"/switch/ConkerRecomp","nro":"/switch/ConkerRecomp/ConkerRecomp.nro","full":true,"by":"CBFD-NX","desc":"O esquilo boca suja a 60 fps, recompilado para o Switch.","need":"Sua ROM americana (Rev 0) como conker.z64 em /switch/ConkerRecomp.","c":["#8a5a2b","#e8b04a"],"art":"leaf"}),
 g("dk64","Donkey Kong 64","Nintendo","Trinalord777/DK64Recomp-NX","DK64Recomp-NX-*.zip",{"dest":"/","nro":"/switch/dk64recomp/dk64recomp.nro","full":true,"by":"DK64Recomp NX","desc":"A aventura da família Kong recompilada, com opções novas.","need":"Sua ROM americana .z64 em /switch/dk64recomp.","c":["#7a4a1c","#f2c230"],"art":"bananas"}),
 g("ww","The Wind Waker","Zelda","centollOS/SwitchWaker","SwitchWaker-*-switch.zip",{"dest":"/","nro":"/switch/switchwaker/switchwaker.nro","full":true,"by":"SwitchWaker","desc":"O Grande Mar em tela larga. A versão americana; a europeia está no repositório.","need":"Seu disco americano (GZLE01) em .iso na pasta /switch/switchwaker.","c":["#1e7fb8","#f4e3a1"],"art":"ship"}),
 g("strikers","Super Mario Strikers","Nintendo","new-coke/strikers","strikers-switch.zip",{"dest":"/","nro":"/switch/strikers/strikers.nro","full":true,"by":"new-coke","desc":"Futebol sem regras, com resolução maior e jogo online.","need":"Seu disco (.iso, .gcm, .ciso ou .gcz) em /switch/strikers.","c":["#2e8b3a","#f0f0f0"],"art":"ball"}),
 g("nsmbw","New Super Mario Bros. Wii","Nintendo","timschneeb/nsmbw-nx","NSMBW-switch.zip",{"dest":"/","nro":"/switch/nsmbw/launcher.nro","full":true,"by":"nsmbw-nx","desc":"Mario em 2D com até quatro jogadores. A primeira abertura leva de 5 a 10 minutos.","need":"Seu disco americano revisão 1 (SMNE01) em .iso, .wbfs, .rvz, .ciso ou .wia, em /switch/nsmbw.","c":["#d8322b","#4aa3df"],"art":"blocks"}),
 g("tk3","Tekken 3","Luta","markaurel13/tekken3-nx","tekken3_nx.nro",{"dest":"/switch/tekken3","nro":"/switch/tekken3/tekken3_nx.nro","full":true,"by":"tekken3-nx","desc":"O clássico de luta do PlayStation, com filtros e resolução maior.","need":"Seu disco americano (.cue e .bin, .iso ou .chd) em /switch/tekken3/disc.","c":["#3a3f8f","#e2b23c"],"art":"hand"}),
 g("gow","God of War Collection","Ação","gerisson1996/gow-collection-nx","gow-nx.zip",{"dest":"/switch/gow-nx","nro":"/switch/gow-nx/gow-nx.nro","full":true,"by":"gow-collection-nx","desc":"God of War I e II, a partir da coletânea do PS Vita.","need":"Sua cópia da coletânea do PS Vita (PCSA00126 e o work.bin), preparada no PC, em /switch/gow-nx.","c":["#8c1c13","#e0b04f"],"art":"sword"}),
 g("halo","Halo: Combat Evolved","Tiro","thelinkin3000/SlipstreamCE","halo-switch-release.zip",{"dest":"/switch/halo","nro":"/switch/halo/halo.nro","full":true,"by":"SlipstreamCE","desc":"Master Chief no portátil, com a campanha completa.","need":"Seu disco do Xbox (.iso ou .xiso) como halo.iso em /switch/halo.","c":["#3f6b3a","#b8c97a"],"art":"rings"}),
 g("nfsu2","Need for Speed: Underground 2","Corrida","antoxa2584x/nfsu2-sw","nfsu2x.zip",{"dest":"/switch/nfsu2x","nro":"/switch/nfsu2x/nfsu2x.nro","full":true,"by":"nfsu2-sw","desc":"Bayview à noite, carros tunados e corridas de rua.","need":"Seu disco do Xbox extraído (não a ISO) em /switch/nfsu2x/game.","c":["#2b3a8c","#5fd3f3"],"art":"wheel"}),
 g("nfsc","Need for Speed: Carbon","Corrida","antoxa2584x/nfsc-sw","nfscx.zip",{"dest":"/switch/nfscx","nro":"/switch/nfscx/nfscx.nro","full":true,"by":"nfsc-sw","desc":"Corridas nos cânions e disputa de território com a sua equipe.","need":"Seu disco do Xbox extraído (não a ISO) em /switch/nfscx/game.","c":["#1c1c1c","#e67e22"],"art":"mountain"}),
 g("nfsu1","Need for Speed: Underground","Corrida","antoxa2584x/nfsu1-sw","nfsu1x.zip",{"dest":"/switch/nfsu1x","nro":"/switch/nfsu1x/nfsu1x.nro","full":true,"by":"nfsu1-sw","desc":"O primeiro Underground, com drift, arrancadas e neon.","need":"Seu disco do Xbox extraído (não a ISO) em /switch/nfsu1x/game.","c":["#3b2a6b","#3ee07a"],"art":"wheel"}),
 g("b3","Burnout 3: Takedown","Corrida","antoxa2584x/burnout3-sw","b3x.zip",{"dest":"/switch/b3x","nro":"/switch/b3x/b3x.nro","full":true,"by":"burnout3-sw","desc":"Corrida de batidas: derrube os rivais e ganhe turbo.","need":"Seu disco do Xbox extraído (não a ISO) em /switch/b3x/game.","c":["#c0392b","#f39c12"],"art":"flag"}),
 g("black","Black","Tiro","gerisson1996/BLACK-NX-PORT","black.nro",{"dest":"/switch/black","nro":"/switch/black/black.nro","full":true,"by":"BLACK-NX","desc":"Tiroteio com destruição de cenário. Aceita a tradução em português.","need":"Seu disco (default.xbe e pastas, ou uma .iso) em /switch/black/game.","c":["#262626","#c9a227"],"art":"target"}),
 g("smonks","Mortal Kombat: Shaolin Monks","Luta","Thorhax/ShaolinMonks-NX","shaolinmonks.nro",{"dest":"/switch/shaolinmonks","nro":"/switch/shaolinmonks/shaolinmonks.nro","full":true,"by":"OpenShao","desc":"Liu Kang e Kung Lao em uma aventura de pancadaria.","need":"Seu disco do Xbox (.iso) em /switch/shaolinmonks, ou os arquivos extraídos em /switch/shaolinmonks/game.","c":["#7a1d12","#e5b24a"],"art":"hand"}),
 g("bo2","Call of Duty: Black Ops II (Zumbis)","Tiro","AlvaroEPena/bo2-360-nx","bo2-360-nx-switch-PGO-NRO.zip",{"dest":"/","nro":"/switch/bo2zm/bo2zm.nro","full":true,"by":"bo2-360-nx","desc":"O modo zumbi do Black Ops II.","need":"Os arquivos do seu disco, extraídos no PC com o extrator do projeto, na pasta /switch/bo2zm.","c":["#2c2c2c","#e0a43a"],"art":"target"}),
 g("mk9","Mortal Kombat Komplete Edition","Luta","Thorhax/mk9-nx","mk9.nro",{"dest":"/switch/mk9-nx","nro":"/switch/mk9-nx/mk9-nx.nro","full":true,"rename":"mk9-nx.nro","by":"mk9-nx","desc":"O Mortal Kombat de 2011, com todos os lutadores extras.","need":"No PC: o instalador do projeto gera a pasta a partir da sua .iso. Copie a pasta mk9-nx para /switch.","c":["#5c0f0f","#e6b422"],"art":"hand"}),
 g("skate3","Skate 3","Esporte","JohnUzoka/skate-3-rust-engine-nx","skate3rust.nro",{"dest":"/switch/skate3rust","nro":"/switch/skate3rust/skate3rust.nro","full":true,"by":"skate3-rust","desc":"Port Stable de Skate 3: manobras com o analógico em Port Carverton.","need":"Os arquivos do seu disco do Xbox 360, preparados no PC conforme o guia do projeto, em /switch/skate3rust.","c":["#1f6f8b","#f2f2f2"],"art":"hills"}),
 g("deadpool","Deadpool","Ação","BanhMi93P/deadpool-nx","deadpool-nx-*.zip",{"dest":"/","nro":"/switch/deadpool-nx/deadpool.nro","full":true,"by":"deadpool-nx","desc":"O mercenário tagarela, recompilado. Download grande (225 MB).","need":"Seus arquivos do Xbox 360 (default.xex e TransGame) em /switch/deadpool-nx/game.","c":["#9b111e","#1a1a1a"],"art":"sword"}),
 g("sdogs","Sleeping Dogs","Ação","BanhMi93P/sleeping-dogs-nx","sleeping-dogs-nx-*.zip",{"dest":"/","nro":"/switch/Sleeping_Dogs-nx/Sleeping_Dogs-nx.nro","full":true,"by":"sleeping-dogs-nx","desc":"Policial infiltrado nas tríades de Hong Kong.","need":"Seus arquivos do Xbox 360 em /switch/Sleeping_Dogs-nx/game e a Title Update 1 em /switch/Sleeping_Dogs-nx/update.","c":["#1d2b3a","#e04e39"],"art":"dusk"}),
 g("nfsmw","Need for Speed: Most Wanted","Corrida","StevensND/nfsmw-nx","nfsmw-nx.nro",{"dest":"/switch/nfsmw-nx","nro":"/switch/nfsmw-nx/nfsmw-nx.nro","full":true,"by":"nfsmw-nx","desc":"Fuja da polícia em Rockport. Uma versão serve para todas as edições.","need":"No PC: o instalador do projeto prepara a pasta a partir da sua .iso. Copie a pasta nfsmw-nx para /switch.","c":["#2a2a2a","#a6d63a"],"art":"wheel"}),
 g("asura","Asura's Wrath","Ação","BanhMi93P/asura-nx","asura-nx-*.zip",{"dest":"/","nro":"/switch/asura-nx/asurawrath_nx.nro","full":true,"by":"asura-nx","desc":"Fúria em forma de anime interativo. Download muito grande (375 MB).","need":"Seus arquivos do Xbox 360 (default.xex e BCGame) em /switch/asura-nx/game.","c":["#7a1a0e","#f0a030"],"art":"planet"}),
 g("usf4","Ultra Street Fighter IV","Luta","Thorhax/usf4-nx","usf4.nro",{"dest":"/switch/usf4-nx","nro":"/switch/usf4-nx/usf4.nro","full":true,"by":"usf4-nx","desc":"Street Fighter IV na versão mais completa.","need":"No PC: o instalador do projeto gera a pasta a partir da sua .iso. Copie a pasta usf4-nx para /switch.","c":["#16418c","#f2b134"],"art":"hand"}),
 g("mgr","Metal Gear Rising: Revengeance","Ação","tuancapoo/mgr-nx-deko","mgr.nro",{"dest":"/switch/mgr-nx-deko","nro":"/switch/mgr-nx-deko/mgr.nro","full":true,"by":"mgr-nx-deko","desc":"Raiden cortando tudo em alta velocidade.","need":"No PC: prepare os arquivos da sua cópia (EUA/Europa) com o guia do projeto e copie para /switch/mgr-nx-deko.","c":["#3a3a3a","#d83a3a"],"art":"sword"}),
 g("fnv","Fallout: New Vegas","RPG","CypherNoodle/FNV-NX","FNV-NX-*-installer-runtime.zip",{"dest":"/","nro":"/switch/fnv-nx/fnv.nro","full":true,"by":"FNV-NX","desc":"O deserto de Mojave inteiro no portátil.","need":"Seus arquivos do Xbox 360 com a Title Update 5 (default.xex, default.xexp e Data) em /switch/fnv-nx/game_root.","c":["#7a5a2a","#f2c46b"],"art":"tower"}),
 g("blops","Call of Duty: Black Ops","Tiro","HDErick/OpenBLOPS-NX","OpenBLOPS-NX.zip",{"dest":"/","nro":"/switch/OpenBLOPS-NX/OpenBLOPS-NX.nro","full":true,"by":"OpenBLOPS-NX","desc":"Campanha e zumbis do Black Ops, com versão multijogador à parte.","need":"Os arquivos da sua versão de PC em /switch/OpenBLOPS-NX.","c":["#2b2b2b","#c48a2c"],"art":"target"}),
 g("mcj","Minecraft: Java Edition","Livres","KoHaku743/horizon-nx","horizon-switch-*.zip",{"dest":"/","nro":"/switch/horizon/horizon.nro","full":true,"by":"horizon-nx","desc":"Uma versão do Minecraft Java para o Switch, feita do zero. Entra em servidores online.","need":"No PC: prepare os arquivos com o app horizon-nx-companion e a sua conta do Minecraft Java, e copie para /switch/horizon/resources.","c":["#5d9c3f","#8b5a2b"],"art":"blocks"}),
 g("fo2","Fallout 2","RPG","ryandeering/fallout2-ce-switch","fallout2-ce.nro",{"dest":"/switch","nro":"/switch/fallout2-ce.nro","full":true,"by":"Fallout 2 CE","desc":"O RPG pós-apocalíptico clássico, no motor Community Edition.","need":"Os arquivos do seu Fallout 2 de PC (master.dat, critter.dat, pasta data) em /switch/fallout2.","c":["#6b4f2a","#e0c27a"],"art":"tower"}),
 g("sh2","Silent Hill 2","Terror","cutarev/sh2-nx","sh2-nx.nro",{"dest":"/switch/sh2-nx","nro":"/switch/sh2-nx/sh2-nx.nro","full":true,"by":"sh2-nx","desc":"O terror psicológico em Silent Hill, a partir da versão de PC.","need":"Os arquivos da sua versão de PC de Silent Hill 2 em /switch/sh2-nx, como o guia do projeto mostra.","c":["#3b3b3b","#9a8f7a"],"art":"house"}),
];
// Console de lançamento de cada jogo, na ordem do menu: nome|ícone|ano|cor
const consoles=[
 ["Nintendo 64|n64|1996|#1f5f4a",["soh","2ship","ghost","dock","pd","mk64","ssb","conker","dk64"]],
 ["GameCube|gc|2001|#4a3a86",["dusk","ww","mkdd","acgc","strikers"]],
 ["Wii|wii|2006|#3d8fc4",["nsmbw"]],
 ["Game Boy Advance|gba|2001|#3a4fa0",["tmc"]],
 ["Nintendo 3DS|n3ds|2011|#8c2f3f",["oot3d"]],
 ["Switch 2|sw2|2025|#a8382c",["ootr","bananza","pokopia","mtf","ff","mew"]],
 ["Mega Drive|md|1988|#2a4a6e",["s3air"]],
 ["PlayStation|ps1|1994|#5b6170",["tk3"]],
 ["PlayStation 2|ps2|2000|#24408a",["gtasa","gow"]],
 ["Xbox|xbox|2001|#2f7a3a",["halo","nfsu2","nfsu1","nfsc","b3","black","smonks"]],
 ["Xbox 360|x360|2005|#4a7a2a",["unleashed","bo2","mk9","skate3","deadpool","sdogs","nfsmw","asura","usf4","mgr","fnv"]],
 ["PC|pc||#2f5a66",["blops","mcj","fo2","sh2","hl2","fh2","orct2","nxe","ottd","srb2","srb2k","smw","2048"]],
];
for(const p of ports){const c=consoles.filter(c=>c[1].includes(p.id));if(c.length!==1)throw Error("console de "+p.id);p.series=p.rail;p.rail=c[0][0].split("|")[0]}
const order=consoles.flatMap(c=>c[1]);
ports.sort((a,b)=>order.indexOf(a.id)-order.indexOf(b.id));
// Textos curtos: a tela do jogo diz o que ele é, e os números ficam na aba Desempenho (rótulo|valor)
const texts={
 ghost:"O castelo e seus quadros em tela larga.",dusk:"Link, Midna e o reino do crepúsculo.",
 unleashed:"Dia de velocidade, noite de lobisomem.",hl2:"Gordon Freeman chega a City 17.",gtasa:"CJ volta para Los Santos.",
 srb2k:"Corrida de kart com jogo online e muitas pistas.",
 bananza:"DK e Pauline quebram tudo rumo ao centro do planeta.",pokopia:"Construa uma vila junto com os Pokémon.",
 mtf:"Tênis do Mario com raquetes especiais.",ff:"Corrida futurista em altíssima velocidade.",mew:"Crie gatos estranhos e leve-os para a batalha.",
};
const s2perf=(fps,render,oc="Não precisa")=>["Quadros|"+fps,"Overclock|"+oc,"Render|"+render];
const perf={
 ootr:["Na bateria|24 a 28 fps na maior parte; 20 a 24 no Templo do Espírito","Campo aberto|Lento: Hyrule Field e Lago Hylia ficam bem abaixo de 20 fps","No carregador|Cerca de 30 fps na maioria dos lugares","Overclock|Usado nos testes: CPU 1785, GPU 614, RAM 1600","Cortes|Grama e plantas desligadas para ganhar velocidade","Estado|Teste de pesquisa de um autor só, sem versão final"],
 bananza:["Quadros|30 fps se aguentar; senão, trava em 20","Médias de fps|Ainda não há números confiáveis","Overclock|Necessário: CPU 1581, GPU 614, RAM 1600","Memória|Compressão de RAM ligada por padrão","Relatos|Melhor no portátil; há falhas visuais","Ajustes sugeridos|Render 768x432 e sombras Off","Level of detail|Lower; se cair, Lowest e 640x360"],
 pokopia:s2perf("30 fps, com quedas em áreas cheias","960x540"),mtf:s2perf("30 fps","960x540"),
 ff:s2perf("Ainda sem medições","960x540"),mew:s2perf("Ainda sem medições","1024x576"),
 dusk:["Quadros|30 fps constantes, segundo o autor","Resolução|720p no portátil"],
 unleashed:["Peso|Alto","Overclock|Moderado ajuda"],
};
const ounce="Gere o jogo a partir do seu dump, no app do Ounce2NX para PC. O Cais não baixa este jogo.\nSaiu versão nova do Ounce2NX? Atualize o app no PC, gere o jogo de novo e instale por cima. Se o jogo travar, esvazie o cache no Ounce2NX.nro (System, Check cache, Empty cache) e reinicie.";
// Presets gráficos: só onde o formato do arquivo foi conferido no código do port.
// "f:1.5" grava um número com casas decimais; null apaga a chave e volta ao padrão do port.
const SOH="CVars.gSettings.";
const gfx={
 soh:[{name:"Original (20 fps)",file:"shipofharkinian.json",set:{[SOH+"InterpolationFPS"]:null,[SOH+"InternalResolution"]:null}},
      {name:"Mais fluido (30 fps)",file:"shipofharkinian.json",set:{[SOH+"InterpolationFPS"]:30,[SOH+"InternalResolution"]:null}},
      {name:"Economia de bateria",file:"shipofharkinian.json",set:{[SOH+"InterpolationFPS"]:null,[SOH+"InternalResolution"]:"f:0.75"}}],
};
const check={soh:["oot.o2r|oot-mq.o2r"],"2ship":["mm.o2r"],ghost:["*.z64"],dock:["bk.o2r"],pd:["data/pd.ntsc-final.z64"],dusk:["game.iso"],
 mkdd:["*.iso|*.gcm|*.ciso|*.rvz"],acgc:["*.iso|*.gcm|*.ciso"],tmc:["*.gba"],s3air:["*.bin|*.md|*.gen"],fh2:["ANIM","DATA","MAPS","MUSIC"],
 oot3d:["*"],gtasa:["*"],unleashed:["*"],hl2:["*"],orct2:["*"],
 mk64:["mk64.o2r|*.z64"],ssb:["*"],conker:["conker.z64"],dk64:["*.z64"],ww:["*.iso|*.gcm|*.rvz|*.ciso"],strikers:["*.iso|*.gcm|*.ciso|*.gcz|files"],
 nsmbw:["*.iso|*.ciso|*.wbfs|*.wia|*.rvz|discs"],tk3:["disc"],gow:["*"],halo:["halo.iso|halo.xiso|maps"],
 nfsu2:["game/default.xbe"],nfsc:["game/default.xbe"],nfsu1:["game/default.xbe"],b3:["game/default.xbe"],black:["game|*.iso"],smonks:["*.iso|game"],
 bo2:["*"],mk9:["game_root"],skate3:["*"],deadpool:["game/default.xex|game_root/default.xex"],sdogs:["game/default.xex|game_root/default.xex"],
 nfsmw:["*"],asura:["game/default.xex|game_root/default.xex"],usf4:["*"],mgr:["*"],fnv:["game_root/default.xex"],
 blops:["*"],mcj:["resources"],fo2:["fallout2/master.dat"],sh2:["*"]};
for(const p of ports)if(check[p.id])p.check=check[p.id];
// Clocks dos guias, no formato CPU|GPU|RAM em MHz
const clocks={bananza:"1581|614|1600",ootr:"1785|614|1600"};
for(const p of ports){if(gfx[p.id])p.gfx=gfx[p.id];if(clocks[p.id])p.clocks=clocks[p.id]}
for(const p of ports){if(texts[p.id])p.desc=texts[p.id];if(perf[p.id])p.perf=perf[p.id].join("\n");if(p.kind==="guide")p.need=ounce;if(p.ready)p.need=""}
for(const id of [...Object.keys(texts),...Object.keys(perf)])if(!ports.some(p=>p.id===id))throw Error("texto sem port: "+id);
// Ícones próprios, em uma cor só, caixa de 160x160
const ic=(b,h="")=>`<svg xmlns="http://www.w3.org/2000/svg" width="160" height="160"><mask id="m" maskUnits="userSpaceOnUse" x="0" y="0" width="160" height="160"><rect width="160" height="160" fill="#fff"/><g fill="#000">${h}</g></mask><g fill="#fff" mask="url(#m)">${b}</g></svg>`;
const ci=(x,y,r)=>`<circle cx="${x}" cy="${y}" r="${r}"/>`,re=(x,y,w,h,q=0)=>`<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${q}"/>`,pa=d=>`<path d="${d}"/>`;
const icons={
 n64:ic(pa("M14 62Q18 36 48 38Q80 28 112 38Q142 36 146 62L142 104Q138 122 126 120 116 118 114 100L108 84H96L92 126Q88 142 80 142 72 142 68 126L64 84H52L46 100Q44 118 34 120 22 122 18 104Z"),re(34,52,8,24,2)+re(26,60,24,8,2)+ci(80,72,10)+ci(110,70,6)+ci(122,58,6)+ci(126,74,5)),
 gc:ic(re(26,46,108,88,12)+pa("M50 46V30Q50 20 60 20H100Q110 20 110 30V46H98V32H62V46Z"),ci(80,80,26)+re(38,116,20,8,4)+re(70,116,20,8,4)+re(102,116,20,8,4)),
 gba:ic(pa("M22 46Q80 34 138 46 152 50 150 74L144 108Q140 122 124 122H36Q20 122 16 108L10 74Q8 50 22 46Z"),re(46,56,68,50,5)+re(26,68,6,20,1)+re(19,75,20,6,1)+ci(126,72,6)+ci(136,86,6)),
 n3ds:ic(re(26,18,108,58,9)+re(26,82,108,60,9),re(42,28,76,38,3)+re(54,92,52,38,3)+ci(40,102,7)+ci(120,102,4)+ci(120,118,4)),
 sw2:ic(re(10,44,28,74,13)+re(42,44,76,74,5)+re(122,44,28,74,13),re(49,52,62,58,3)+ci(24,64,7)+ci(136,94,7)+ci(24,92,3)+ci(136,66,3)),
 md:ic(pa("M14 62Q80 30 146 62V104Q146 120 130 120H30Q14 120 14 104Z"),ci(80,78,26)+re(28,102,26,7,3)+re(106,102,26,7,3)),
 ps2:ic(re(50,14,44,124,4)+re(98,28,16,110,3)+re(38,140,88,8,3),re(58,28,28,5,2)+re(58,42,28,5,2)+re(58,56,28,5,2)+ci(72,122,5)),
 x360:ic(pa("M46 14Q80 22 114 14 104 80 114 146 80 138 46 146 56 80 46 14Z"),re(76,26,8,62,4)+ci(80,116,13)),
 wii:ic(re(58,10,44,140,10),re(70,24,20,6,3)+ci(80,128,8)),
 ps1:ic(re(12,40,136,80,10),ci(46,80,22)+re(92,62,40,8,3)+re(92,78,40,8,3)+re(92,94,40,8,3)),
 xbox:ic(ci(80,80,66),pa("M46 44H62L80 68 98 44H114L90 80 114 116H98L80 92 62 116H46L70 80Z")),
 pc:ic(re(14,24,132,86,9)+re(68,110,24,20)+re(44,128,72,10,5),re(24,34,112,66,3)),
 fav:ic(pa("M80 12 99 56 146 60 110 91 121 138 80 113 39 138 50 91 14 60 61 56Z")),
 saves:ic(pa("M22 22H118L138 42V138H22Z"),re(46,22,62,40,4)+re(42,82,76,46,6)),
 inst:ic(pa("M36 14H98L126 42V134Q126 146 114 146H46Q34 146 34 134V16Z"),re(50,26,9,24,2)+re(66,26,9,24,2)+re(82,26,9,24,2)+pa("M72 68H88V96H104L80 122 56 96H72Z")),
 busca:ic(pa("M104 92 146 132 132 146 92 104Z")+ci(66,66,50),ci(66,66,34)),
};
// Capas originais: só os endereços. O app baixa para o cartão SD; nenhuma imagem fica no repositório.
const lr=(s,n)=>"https://raw.githubusercontent.com/libretro-thumbnails/"+s+"/HEAD/Named_Boxarts/"+encodeURIComponent(n)+".png";
const st=n=>"https://shared.fastly.steamstatic.com/store_item_assets/steam/apps/"+n+"/library_600x900.jpg";
const hb=n=>"https://switch.cdn.fortheusers.org/packages/"+n+"/icon.png";
const wk=n=>"https://upload.wikimedia.org/wikipedia/"+n;
const gh=n=>"https://raw.githubusercontent.com/"+n;
const N64="Nintendo_-_Nintendo_64",GC="Nintendo_-_GameCube",XB="Microsoft_-_Xbox";
const covers={
 soh:lr(N64,"Legend of Zelda, The - Ocarina of Time (USA)"),"2ship":lr(N64,"Legend of Zelda, The - Majora's Mask (USA)"),
 oot3d:lr("Nintendo_-_Nintendo_3DS","Legend of Zelda, The - Ocarina of Time 3D (USA) (En,Fr,Es)"),dusk:lr(GC,"Legend of Zelda, The - Twilight Princess (USA)"),
 tmc:lr("Nintendo_-_Game_Boy_Advance","Legend of Zelda, The - The Minish Cap (USA)"),mkdd:lr(GC,"Mario Kart - Double Dash!! (USA)"),acgc:lr(GC,"Animal Crossing (USA)"),
 ghost:lr(N64,"Super Mario 64 (USA)"),dock:lr(N64,"Banjo-Kazooie (USA)"),pd:lr(N64,"Perfect Dark (USA)"),unleashed:wk("en/a/a0/Sonic_unleashed_boxart.jpg"),
 s3air:lr("Sega_-_Mega_Drive_-_Genesis","Sonic The Hedgehog 3 (USA)"),fh2:lr("DOS","Heroes of Might and Magic II (Deluxe Edition)"),
 hl2:st(220),gtasa:st(12120),orct2:st(285330),ottd:st(1536610),mew:st(686060),srb2:hb("sonicroboblast2"),srb2k:hb("SRB2Kart"),
 ootr:wk("en/7/7a/OcarinaofTime2026.jpeg"),bananza:wk("en/0/01/Donkey_Kong_Bananza_updated_box_art.png"),pokopia:wk("en/6/6a/Pok%C3%A9mon_Pokopia_box_art.png"),mtf:wk("en/thumb/1/1a/MarioTennisFever.webp/330px-MarioTennisFever.webp.png"),ff:wk("en/0/03/FAST_Fusion.jpg"),
 nxe:wk("en/8/83/Cave_Story_title_screen.png"),smw:gh("mmatyas/supermariowar/HEAD/docs/gfx/docs/splash.png"),"2048":gh("gabrielecirulli/2048/HEAD/meta/apple-touch-startup-image-640x920.png"),
 mk64:lr(N64,"Mario Kart 64 (USA)"),ssb:lr(N64,"Super Smash Bros. (USA)"),conker:lr(N64,"Conker's Bad Fur Day (USA)"),dk64:lr(N64,"Donkey Kong 64 (USA)"),
 ww:lr(GC,"Legend of Zelda, The - The Wind Waker (USA)"),strikers:lr(GC,"Super Mario Strikers (USA)"),nsmbw:lr("Nintendo_-_Wii","New Super Mario Bros. Wii (USA)"),
 tk3:lr("Sony_-_PlayStation","Tekken 3 (USA)"),gow:wk("en/5/5d/God_of_War_Collection_Cover.jpg"),
 halo:lr(XB,"Halo - Combat Evolved (USA)"),nfsu2:lr(XB,"Need for Speed - Underground 2 (USA)"),nfsc:lr(XB,"Need for Speed - Carbon (USA)"),nfsu1:lr(XB,"Need for Speed - Underground (USA)"),
 b3:lr(XB,"Burnout 3 - Takedown (USA)"),black:lr(XB,"Black (USA)"),smonks:lr(XB,"Mortal Kombat - Shaolin Monks (USA, Europe) (En,Fr,De,Es,It)"),
 bo2:st(202970),mk9:wk("en/1/1f/Mortal_Kombat_box_art.png"),skate3:wk("en/8/84/Skate-3-Boxart.jpg"),deadpool:wk("en/4/41/Deadpool_video_game_cover.png"),sdogs:st(307690),
 nfsmw:wk("en/8/8e/Need_for_Speed_Most_Wanted_Box_Art.jpg"),asura:wk("en/d/d8/Asura%27s_Wrath_Cover_Art.png"),usf4:st(45760),mgr:st(235460),fnv:st(22380),
 blops:st(42700),mcj:gh("KoHaku743/horizon-nx/HEAD/docs/media/brand/icon-1024.png"),fo2:st(38410),sh2:wk("en/9/95/Silent_Hill_2.jpg"),
};
for(const p of ports)if(!covers[p.id])throw Error("port sem capa: "+p.id);
for(const id in covers)if(!ports.some(p=>p.id===id))throw Error("capa sem port: "+id);
// ---------- desenhos originais, em uma caixa de 400x400 ----------
const P=(d,f,x="")=>`<path d="${d}" fill="${f}" ${x}/>`, C=(x,y,r,f,e="")=>`<circle cx="${x}" cy="${y}" r="${r}" fill="${f}" ${e}/>`, R=(x,y,w,h,f,r=0,e="")=>`<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${r}" fill="${f}" ${e}/>`;
const D="#1a1210",W="#fff6e6",sh="rgba(0,0,0,.22)";
const star=(cx,cy,r,f)=>P(Array.from({length:10},(_,i)=>{const a=-Math.PI/2+i*Math.PI/5,q=i%2?r*.5:r;return(i?"L":"M")+(cx+q*Math.cos(a)).toFixed(1)+" "+(cy+q*Math.sin(a)).toFixed(1)}).join("")+"Z",f,`stroke="${f}" stroke-width="22" stroke-linejoin="round"`);
const art={
 ocarina:a=>`<g transform="rotate(-24 200 210)">${P("M60 215C60 140 150 118 235 128L262 78 312 96 300 142C352 160 366 232 330 270 280 322 60 312 60 215Z",a)}${P("M60 215C60 300 280 322 330 270 352 246 356 210 344 184 330 250 160 290 60 215Z",sh)}${[[150,190,15],[200,178,17],[250,184,15],[178,232,12],[230,232,13]].map(([x,y,r])=>C(x,y,r,D)).join("")}</g>`,
 moon:a=>C(200,195,150,a)+P("M200 45A150 150 0 0 1 200 345 185 185 0 0 0 200 45Z",sh)+C(145,150,34,D)+C(248,150,34,D)+C(150,146,12,"#ff5a3c")+C(243,146,12,"#ff5a3c")+P("M110 245Q200 215 288 245 270 312 200 312 128 312 110 245Z",D)+[130,160,190,220,250].map(x=>R(x,238,20,24,W,3)).join(""),
 sword:a=>`<g transform="rotate(38 200 200)">${P("M178 20 200-14 222 20V252H178Z",W)}${P("M200-14 222 20V252H200Z","#c9d3d6")}${R(118,248,164,30,a,12)}${R(184,274,32,82,"#5a3420",6)}${C(200,368,24,a)}</g>`,
 dusk:a=>C(200,185,125,a)+P("M-60 400V262L30 200 96 262 170 150 232 238 292 180 460 300V400Z",D)+P("M170 150 232 238 206 252 188 214 164 232 150 180Z","#46342a"),
 leaf:a=>P("M70 330C50 150 180 50 345 60 350 230 250 350 100 318Z","#8bcf56")+P("M70 330C180 250 270 170 345 60 350 230 250 350 100 318Z",sh)+P("M52 352 68 366C150 250 230 180 312 100 220 160 130 240 52 352Z",W)+C(250,262,52,a)+C(232,244,12,W)+C(272,276,14,W),
 wheel:a=>C(200,200,160,D)+C(200,200,104,a)+C(200,200,76,"#8c1d14")+[0,72,144,216,288].map(r=>`<g transform="rotate(${r} 200 200)">${R(184,102,32,92,W,10)}</g>`).join("")+C(200,200,34,W)+C(200,200,14,D),
 house:a=>C(330,90,44,a)+P("M50 210 200 80 350 210V230H50Z","#c9503c")+R(82,226,236,130,a)+R(82,226,236,20,sh)+R(172,268,58,88,"#6b3f26",28)+R(108,258,44,44,"#5fb4d6",6)+R(250,258,44,44,"#5fb4d6",6)+P("M-60 356H460V420H-60Z","#256248"),
 star:a=>star(200,205,135,a)+R(162,160,20,56,D,10)+R(218,160,20,56,D,10),
 mountain:a=>C(290,110,56,a)+P("M-20 370 160 80 250 226 300 160 430 370Z","#17566a")+P("M160 80 210 162 182 150 160 176 138 146 114 154Z",W)+P("M160 80 250 226 230 370H160Z",sh)+P("M-60 360Q120 300 460 372V420H-60Z","#4d9c56"),
 target:a=>[150,104,58].map((r,i)=>`<circle cx="200" cy="200" r="${r}" fill="none" stroke="${a}" stroke-width="${16-i*3}"/>`).join("")+[0,90,180,270].map(r=>`<g transform="rotate(${r} 200 200)">${R(193,14,14,84,W)}</g>`).join("")+C(200,200,14,W),
 planet:a=>C(200,200,130,"#4d9fe0")+P("M120 98Q190 120 176 170 130 210 74 178 84 126 120 98ZM226 210Q300 180 328 220 310 300 250 320 206 280 226 210Z","#7fce72")+P("M200 70A130 130 0 0 1 200 330 170 170 0 0 0 200 70Z",sh)+P("M20 280Q200 350 390 110 260 396 20 280Z",a),
 rings:a=>[[120,150,72],[262,196,92],[142,300,56]].map(([x,y,r])=>`<circle cx="${x}" cy="${y}" r="${r}" fill="none" stroke="${a}" stroke-width="${r*.36}"/><circle cx="${x-3}" cy="${y-3}" r="${r*1.08}" fill="none" stroke="#fff2a8" stroke-width="7"/>`).join(""),
 hills:a=>C(96,96,46,"#ffe07a")+P("M-60 270Q80 120 220 260T460 220V420H-60Z",a)+P("M-60 330Q120 230 300 330T460 320V420H-60Z","#2b8a6a")+P("M130 420V268H270V420H222V338Q200 306 178 338V420Z","#a35b34")+R(120,248,160,28,"#c97a48",6),
 flag:a=>R(70,40,18,340,W,8)+[...Array(20)].map((_,i)=>{const x=i%5,y=i>>2&&Math.floor(i/5);return R(88+x*50,56+y*50,50,50,(x+y)%2?D:W)}).join("")+P("M88 56H338V256H88Z","none",`stroke="${a}" stroke-width="10"`),
 blocks:a=>[[50,210],[150,210],[250,210],[150,110]].map(([x,y],i)=>R(x,y,94,94,i==3?a:"#b5502a",8)+R(x,y+74,94,20,sh,8)+[[12,12],[72,12],[12,72],[72,72]].map(([u,v])=>C(x+u+5,y+v+5,5,D)).join("")).join("")+P("M180 176V160Q180 134 200 134T220 160Q220 172 200 178V188",`none`,`stroke="${D}" stroke-width="13"`)+R(-60,320,520,90,"#7b3419"),
 hand:a=>C(280,110,66,a)+P("M130 400V250L98 176Q92 150 114 148 130 148 138 170L156 214 150 92Q152 70 170 70 188 72 189 92L196 200 212 82Q218 62 236 66 252 72 248 94L238 210 270 128Q282 112 296 120 310 130 302 150L268 262 262 400Z","#7f9a63")+P("M212 400 238 210 270 128Q282 112 296 120 310 130 302 150L268 262 262 400Z",sh)+P("M-60 350Q200 310 460 356V420H-60Z","#1c1310"),
 cave:a=>P("M-60-40H460V420H-60Z",D,"opacity='.35'")+P("M40 400Q20 80 200 60 380 80 360 400Z",a)+P("M80 400Q70 130 200 110 330 130 320 400Z","#d5f0e4")+P("M90 60 120 170 150 60ZM230 40 262 150 300 40Z","#2a1c38")+R(172,300,56,64,"#d6483b",10)+R(166,252,68,62,W,16)+C(186,284,7,D)+C(214,284,7,D),
 train:a=>R(70,150,210,130,"#b83a32",12)+R(224,90,100,190,"#8f2a26",10)+R(244,112,60,56,"#a9dcec",6)+R(96,88,44,66,D,6)+R(86,74,64,22,a,6)+C(120,300,44,D)+C(220,300,44,D)+C(300,312,30,D)+[[120,300,18],[220,300,18],[300,312,12]].map(([x,y,r])=>C(x,y,r,a)).join("")+P("M70 250 24 322H90Z",a)+R(-60,342,520,14,W)+C(96,40,24,W,"opacity='.8'")+C(50,14,34,W,"opacity='.6'"),
 tiles:a=>[["2","#f4d9a6"],["0","#f2b179"],["4","#f0803c"],["8","#c94f2a"]].map(([t,f],i)=>{const x=44+i%2*162,y=44+(i>>1)*162;return R(x,y,150,150,f,18)+R(x,y+126,150,24,sh,18)+`<text x="${x+75}" y="${y+108}" font-family="Figtree ExtraBold" font-weight="800" font-size="100" text-anchor="middle" fill="${i>1?W:D}">${t}</text>`}).join(""),
 tower:a=>C(200,250,150,a,"opacity='.9'")+P("M170 400 186-30H214L232 400Z",D)+P("M200-30H214L232 400H200Z","#3a2c20")+R(150,150,100,16,D)+R(140,240,120,18,D)+P("M-60 400V320H30V280H90V330H130V400ZM270 400V300H330V340H380V290H460V400Z","#33261b"),
 palms:a=>C(200,240,130,a)+[[110,60,1],[290,110,-1]].map(([x,y,s])=>P(`M${x-8} ${y+30}Q${x+s*20} 230 ${x-s*4} 400H${x+22-s*4}Q${x+s*36} 230 ${x+10} ${y+30}Z`,D)+[-150,-110,-70,-30,10,-190].map(r=>`<g transform="translate(${x} ${y+30}) rotate(${r})">${P("M0 0Q50-34 112 6 54-8 0 12Z",D)}</g>`).join("")).join("")+R(-60,372,520,40,D),
 castle:a=>C(320,80,40,a)+R(100,190,200,190,"#8c8379")+R(200,190,100,190,sh)+[70,266].map(x=>R(x,130,64,250,"#a59b8f")+R(x+32,130,32,250,sh)+P(`M${x-10} 132 ${x+32} 44 ${x+74} 132Z`,a)).join("")+[100,140,180,220].map(x=>R(x+16,172,24,22,"#8c8379")).join("")+P("M164 380V300Q200 250 236 300V380Z",D)+P("M-60 376H460V420H-60Z","#3d1b1b"),
 coaster:a=>[0,60,120,180,240,300,360].map(x=>R(x,[180,90,150,270,240,130,200][x/60],8,300,W,0,"opacity='.55'")).join("")+P("M-60 240Q60 20 160 200T280 200 460 250","none",`stroke="${a}" stroke-width="22"`)+P("M-60 240Q60 20 160 200T280 200 460 250","none",`stroke="${W}" stroke-width="6"`)+`<g transform="rotate(48 128 142)">${R(84,104,46,34,"#ffd23f",10)}${R(136,104,46,34,"#ffd23f",10)}</g>`+P("M-60 370H460V420H-60Z","#165843"),
 bananas:a=>[[0,1],[-24,.94],[-48,.86]].map(([r,s],i)=>`<g transform="rotate(${r} 250 70) translate(${200*(1-s)} 0) scale(${s})">${P("M238 60Q290 210 210 300 150 362 70 340 56 330 66 318 170 290 200 200 214 130 212 66Z",a)}${P("M238 60Q290 210 210 300 150 362 70 340 180 330 222 230 244 160 238 60Z","rgba(160,80,0,.3)")}${P("M60 338 78 316 84 340Z",D)}</g>`).join("")+R(214,28,44,54,"#5b3515",10),
 sprout:a=>P("M190 340Q188 230 200 150H216Q206 240 214 340Z","#2d6b3b")+P("M204 190Q80 190 70 70 200 70 208 180Z","#8fd36b")+P("M210 170Q220 70 336 60 340 176 212 186Z","#6dbb55")+P("M100 330H300L276 420H124Z",a)+R(88,310,224,36,W,12),
 ball:a=>C(210,190,130,a)+P("M118 98Q200 190 118 282M302 98Q220 190 302 282","none",`stroke="${W}" stroke-width="15"`)+P("M210 60A130 130 0 0 1 210 320 170 170 0 0 0 210 60Z",sh)+[60,110,160].map((y,i)=>R(-60+i*20,y+140,120,12,W,6,"opacity='.6'")).join(""),
 ship:a=>`<g transform="rotate(-22 200 200)">${P("M20 200 250 130 390 200 250 270Z",W)}${P("M20 200H390L250 270Z","#b9c6d8")}${P("M60 130 210 160 150 190ZM60 270 210 240 150 210Z",a)}${P("M230 176Q290 170 320 200H236Z","#2b7fd1")}${P("M20 186-90 200 20 214Z","#ffd166")}</g>`,
 cat:a=>P("M80 90 150 130H250L320 90 332 230Q320 340 200 340 80 340 68 230Z",a)+P("M250 130 320 90 332 230Q320 340 200 340 300 310 250 130Z",sh)+C(148,215,38,W)+C(252,215,46,W)+C(154,220,15,D)+C(246,214,12,D)+P("M186 262H214L200 280Z","#c2506a")+P("M160 300Q200 276 240 300","none",`stroke="${D}" stroke-width="9" stroke-linecap="round"`)+P("M50 240H112M50 268 110 262M350 240H296M350 268 294 262","none",`stroke="${D}" stroke-width="5"`),
};
const esc=s=>s.replace(/&/g,"&amp;");
const wrap=(t,n)=>t.split(" ").reduce((l,w)=>{const c=l[l.length-1];if(c&&(c+" "+w).length<=n)l[l.length-1]=c+" "+w;else l.push(w);return l},[]);
fs.mkdirSync("build/svg",{recursive:true});fs.mkdirSync("romfs/art",{recursive:true});
for(const p of ports){
  const [a,b]=p.c,m=art[p.art](b),ls=wrap(p.title,15),fs1=ls.length>3?40:46;
  fs.writeFileSync(`build/svg/${p.id}.svg`,`<svg xmlns="http://www.w3.org/2000/svg" width="360" height="480" viewBox="0 0 400 533"><defs><linearGradient id="v" x1="0" y1="0" x2="0" y2="1"><stop offset=".5" stop-color="${a}" stop-opacity="0"/><stop offset=".86" stop-color="${a}"/></linearGradient><linearGradient id="d" x1="0" y1="0" x2="0" y2="1"><stop offset=".45" stop-color="#000" stop-opacity="0"/><stop offset="1" stop-color="#000" stop-opacity=".5"/></linearGradient></defs>${R(0,0,400,533,a)}${C(200,190,215,b,"opacity='.16'")}<g transform="translate(20 6) scale(.9)">${m}</g>${R(0,0,400,533,"url(#v)")}${R(0,0,400,533,"url(#d)")}${ls.map((l,i)=>`<text x="26" y="${505-(ls.length-1-i)*(fs1+2)}" font-family="Figtree ExtraBold" font-weight="800" font-size="${fs1}" fill="#fff">${esc(l)}</text>`).join("")}</svg>`);
  fs.writeFileSync(`build/svg/${p.id}_bg.svg`,`<svg xmlns="http://www.w3.org/2000/svg" width="1280" height="720" viewBox="0 0 1280 720"><defs><linearGradient id="l"><stop offset="0" stop-color="#15100f" stop-opacity=".86"/><stop offset=".45" stop-color="#15100f" stop-opacity=".5"/><stop offset=".75" stop-color="#15100f" stop-opacity="0"/></linearGradient><linearGradient id="b" x1="0" y1="0" x2="0" y2="1"><stop offset=".3" stop-color="#15100f" stop-opacity="0"/><stop offset=".62" stop-color="#15100f"/></linearGradient></defs>${R(0,0,1280,720,a)}${C(1000,190,360,b,"opacity='.16'")}<g transform="translate(780 -20) scale(1.1)">${m}</g>${R(0,0,1280,720,"url(#l)")}${R(0,0,1280,720,"url(#b)")}</svg>`);
}
fs.writeFileSync("build/svg/_sombra.svg",`<svg xmlns="http://www.w3.org/2000/svg" width="1280" height="720"><defs><linearGradient id="l"><stop offset="0" stop-color="#15100f" stop-opacity=".9"/><stop offset=".5" stop-color="#15100f" stop-opacity=".6"/><stop offset=".85" stop-color="#15100f" stop-opacity="0"/></linearGradient><linearGradient id="b" x1="0" y1="0" x2="0" y2="1"><stop offset=".3" stop-color="#15100f" stop-opacity="0"/><stop offset=".62" stop-color="#15100f"/></linearGradient></defs>${R(0,0,1280,720,"url(#l)")}${R(0,0,1280,720,"url(#b)")}</svg>`);
for(const k in icons)fs.writeFileSync(`build/svg/c_${k}.svg`,icons[k]);
fs.writeFileSync("build/svg/icon.svg",`<svg xmlns="http://www.w3.org/2000/svg" width="256" height="256" viewBox="0 0 256 256">${R(0,0,256,256,"#ff5a3c")}${C(190,70,34,"#ffd98a")}${P("M0 176Q32 156 64 176T128 176 192 176 256 176V256H0Z","#1b4a52")}${P("M0 204Q32 186 64 204T128 204 192 204 256 204V256H0Z","#123338")}${R(26,140,160,24,"#5a2a1c",4)}${R(44,160,18,70,"#3c1a11")}${R(146,160,18,70,"#3c1a11")}${P("M78 140V92H66Q58 92 58 82T66 72H138Q146 72 146 82T138 92H126V140Z","#fff6e6")}${P("M102 72H138Q146 72 146 82T138 92H126V140H102Z","rgba(0,0,0,.14)")}</svg>`);
// Downloads da versão de Switch (tools/downloads.mjs); os guias ficam de fora, porque contariam o conversor e não o jogo
const dls=JSON.parse(fs.readFileSync("tools/downloads.json","utf8"));
for(const p of ports)if(p.kind!=="guide"&&dls[p.id])p.downloads=dls[p.id];
const out=ports.map(({c,art,...p})=>({...p,color:c[0],accent:c[1],...(covers[p.id]&&{cover:covers[p.id]})}));
fs.writeFileSync("romfs/catalog.json",JSON.stringify({version:1,downloads_date:dls._date,rails:consoles.map(c=>c[0]),ports:out},null,1));
console.log(out.length,"ports");
