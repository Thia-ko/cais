# Cais
Catálogo de ports para Nintendo Switch com Atmosphère. Baixa cada port do repositório oficial, confere a assinatura do arquivo e instala em `/switch`. Não distribui jogos, ROMs nem keys.

- Instalar pelo Sphaira: Menus > GitHub > Add > GitHub Repository, com o endereço deste repositório, e baixe `Cais.zip`.
- Instalar à mão: extraia `Cais.zip` na raiz do cartão SD e abra pelo Homebrew Menu.
- Adicionar um port: edite `tools/catalog.mjs`, rode `node tools/catalog.mjs`, `./run.sh art` e `./run.sh nro`.
- Testes: `tools/core-test.sh` e `tools/ui-test.sh`, dentro do contêiner de `docker/Dockerfile`.

## Menu
Os jogos ficam separados pelo console em que saíram: esquerda e direita trocam de console, cima e baixo trocam de jogo. Os sons são sintetizados pelo próprio app; aperte **−** para ligar ou desligar. **X** abre as opções, com o desempenho e o preparo do jogo escolhido.

## Ver no computador
`docker build -t cais-win -f docker/windows.Dockerfile docker` e depois `./run.sh win` geram `build/Cais-Windows/Cais.exe`. Teclas: setas, Enter, Esc, O (opções), F (buscar), F5 (capas), M (som) e F11 (tela cheia). Os downloads vão para a pasta `cartao-sd`, ao lado do programa.

## Ports já instalados
O Cais procura em `/switch` (até duas pastas abaixo) os ports instalados por outros apps, pelo nome do arquivo ou pelo nome gravado no .nro. Esses aparecem como instalados e abrem pelo Cais, mas ele não os atualiza nem apaga.

## Ajustes
Cada jogo tem **Ajustes**, com overclock (Leve, Forte ou o do guia) pelo sys-clk e, onde o formato foi conferido, presets gráficos. O overclock liga ao abrir o port pelo Cais e volta ao normal na próxima vez que o Cais abrir ou quando o console reiniciar. Os presets gráficos mudam só as chaves deles no arquivo do port e guardam uma cópia do original em `.cais-original`. Novos presets entram em `tools/catalog.mjs`.

## Capas
O Cais baixa as capas para `/config/cais/cache` na primeira abertura, a partir do [libretro-thumbnails](https://github.com/libretro-thumbnails), da Steam, da Wikipédia, dos projetos dos jogos e da Homebrew App Store. Este repositório guarda só os endereços; as imagens pertencem aos seus donos. Sem capa disponível, aparece um desenho original.

Para usar as suas, coloque imagens PNG ou JPG em `/config/cais/capas`, com o nome do port: `soh.png` troca a capa e `soh_fundo.png` troca a imagem do topo. O arquivo `LEIA-ME.txt` dessa pasta lista todos os nomes. No Cais, aperte **Y** para recarregar.

O registro do que foi instalado fica em `/config/cais`. Fonte: Figtree (SIL OFL). As capas são desenhos originais.

Versão inicial: testada no PC com um cartão SD simulado, ainda não em um console real.

Projeto de fãs, sem ligação com a Nintendo nem com os autores dos ports.
