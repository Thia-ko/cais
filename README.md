# Cais
Catálogo de ports para Nintendo Switch com Atmosphère. Baixa cada port do repositório oficial, confere a assinatura do arquivo e instala em `/switch`. Não distribui jogos, ROMs nem keys.

- Instalar pelo Sphaira: Menus > GitHub > Add > GitHub Repository, com o endereço deste repositório, e baixe `Cais.zip`.
- Instalar à mão: extraia `Cais.zip` na raiz do cartão SD e abra pelo Homebrew Menu.
- Adicionar um port: edite `tools/catalog.mjs`, rode `node tools/catalog.mjs`, `./run.sh art` e `./run.sh nro`.
- Testes: `tools/core-test.sh` e `tools/ui-test.sh`, dentro do contêiner de `docker/Dockerfile`.

O registro do que foi instalado fica em `/config/cais`. Fonte: Figtree (SIL OFL). As capas são desenhos originais.

Versão inicial: testada no PC com um cartão SD simulado, ainda não em um console real.

Projeto de fãs, sem ligação com a Nintendo nem com os autores dos ports.
