# Pestinha SDL2 — port em C do pet de tela

Port nativo em C99 + SDL2 do Pestinha, o pet de tela com rede neural: o personagem vive numa janela, com corpo físico, emoções, memória de episódios e comportamento decidido pela rede.

## O que faz

- Janela do pet renderizada com SDL2, com física de corpo (gravidade, quique, arrastar) e efeitos visuais.
- Cérebro em C (`neuro.c`): rede neural que recebe sensores e drives (homeostase) e produz emoção/comportamento.
- Condicionamento e memória de episódios: o pet reage a carinho, cutucada e eventos do teclado.
- Módulos separados por responsabilidade: corpo, mundo, sensores, eventos, comportamento, memória e interface.

## Stack

- C99, compilado com GCC e Makefile
- SDL2 para janela, renderização e eventos

## Como compilar e rodar

Pré-requisito: SDL2 instalado (com `sdl2-config` no PATH).

```bash
make
./certinho
```

Ou direto:

```bash
make run
```

## Estrutura

- `pestinha.c` — loop principal
- `neuro.c` / `behavior.c` / `conditioning.c` / `homeostasis.c` — cérebro e comportamento
- `body.c` / `world.c` / `sensors.c` / `events.c` — corpo, ambiente e entrada
- `gfx.c` / `render_sdl2.c` / `display.c` / `fx.c` / `ui.c` — desenho e efeitos
- `memory.c` — memória de episódios
