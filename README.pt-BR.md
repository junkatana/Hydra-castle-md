# Hydra Castle Labyrinth — Mega Drive

[English](README.md)

Porte do metroidvania de E. Hashimoto (Buster, 2011), a partir do port em C/SDL do ptitSeb (fontes de referência e dados em `original/`).
ROM: `hydra-castle.bin` (2944 KB, com SRAM). Jogar: `./play.sh` com BlastEm instalado.

## Apoie

O jogo é gratuito. Se você gosta do meu trabalho, pode [me apoiar no Patreon](https://www.patreon.com/cw/JunkatanaGames).

## Controles
| Botão | Ação |
|---|---|
| B | espada (segurar carrega o golpe, com o item certo) |
| C | pulo |
| A | arma secundária |
| X, Y, Z ou ↓ + A | troca a arma secundária |
| ↑ | abre baú, entra na porta, salva na pedra azul, sobe escada |
| Start | itens (dentro dele, A abre o menu) |
| Mode | menu (continuar, reiniciar, opções) |

Opções: idioma (EN/JP) e salvamento automático. O jogo se salva sozinho a cada sala (opção RESUME no título);
morrer ou salvar na pedra apaga esse salvamento automático, como no original.

## Montar
`python3 build.py` (SGDK 2.11, marsdev GCC 13, Furnace, fluidsynth). `--art` e `--sound` refazem os dados.
`python3 build.py TEST_ROM` cria a ROM de testes; **rode `build.py` sem nada depois**, para voltar à ROM de jogo.

- `src/game/` lógica do jogo (C original convertido para C++ com ponto fixo em `src/fix.h`; já editada à mão)
- `src/video.c` e `src/sound.c`: vídeo e som do Mega Drive
- `art/music/*.dmf`: músicas, editáveis no DefleMask ou no Furnace. O jogo sempre usa estes arquivos; depois de
  editar, rode `build.py --sound`. Para refazer uma a partir do MIDI, apague o `.dmf`.
- `tools/test_*.py`: testes (precisam da ROM com TEST_ROM): `test_game.py` (salvar, portas, baús, chefes, morte, final),
  `test_rooms.py`, `test_enemies.py`, `test_sound.py`, `test_monkey.py`. `MDCORE=blastem` usa o núcleo do BlastEm.

## Diferenças do original
- Tela de 320x224 em vez de 320x240: a câmera sobe e desce 16 linhas com o herói.
- Cores reduzidas para as 4 paletas do console, sem pontilhado.
- Luta com a Hydra: a lógica roda a 60 passos por segundo, mas a imagem só se renova cerca de 30 vezes. As cabeças piscam de leve, porque passam do
  limite de sprites por linha do console.
- Músicas: os 16 canais dos MIDIs foram reduzidos a 5 FM + 3 PSG + ruído + bateria gravada.

## Licença e créditos
Jogo e port SDL: GPLv2 (o port 3DS é de autor anônimo; o SDL é do ptitSeb). Música: Matajuurou.
Os timbres FM vêm do banco XG de Wohlstand (`tools/data/xg.wopn`), sob MIT.
A licença do editor OPN2BankEditor é diferente da licença do banco. A bateria FluidR3 GM também é MIT.
Veja `CREDITS.md` e `licenses/` para os créditos e avisos de licença.

## Robô que zera o jogo e vídeos

- `tools/robot/`: `python3 model/build_model.py` compila a cópia da lógica para o PC; `python3 beat_game.py rom SEED [LOG FRAME]` joga na ROM;
  `python3 record.py LOG.json OUTPUT.mp4 4200` refaz a partida desde ligar o console e filma (logs em `work/robot`).
- O robô treina: quando morre, volta a um ponto anterior. O registro final só tem a partida que deu certo.

### Bug conhecido (veio do original)

- `src/game/enemies/seal.cpp`: a foca lê `s->x`/`s->y` depois de `enemyDestroy`; o item cai 12 px ao lado e 6 acima. Não corrigido.

### Músicas corrigidas (13/12/2026)

- `tools/mid2dmf.py` tinha quatro erros: um terço das notas do PSG ia para o canal da bateria; o PSG tocava duas oitavas acima; deslizes de mais
  de um semitom ficavam presos; e a grade de tempo entortava o ritmo. Todas as músicas foram refeitas, **menos `main01` (Mapa Principal)**, mantida
  como estava. A versão principal aprovada foi mantida.
- Vídeos, MP3/OGG, gravações, logs e backups não fazem parte desta publicação. Os módulos usados pelo jogo estão em `art/music/`.
