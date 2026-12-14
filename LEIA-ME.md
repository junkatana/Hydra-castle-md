# Hydra Castle Labyrinth — Mega Drive

Porte do metroidvania de E. Hashimoto (Buster, 2011), a partir do port em C/SDL do ptitSeb (`original/`, intocado).
ROM: `hydra-castle.bin` (2944 KiB, com SRAM). Jogar: `./jogar.sh` (BlastEm instalado no PATH).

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
`python3 build.py` (SGDK 2.11, marsdev GCC 13, Furnace, fluidsynth). `--arte` e `--som` refazem os dados.
`python3 build.py TESTE` cria a ROM de testes; **rode `build.py` sem nada depois**, para voltar à ROM de jogo.

- `src/jogo/` lógica do jogo (C original convertido para C++ com ponto fixo em `src/fix.h`; já editada à mão)
- `src/video.c` e `src/som.c`: vídeo e som do Mega Drive
- `arte/musica/*.dmf`: músicas, editáveis no DefleMask ou no Furnace. O jogo sempre usa estes arquivos; depois de
  editar, rode `build.py --som`. Para refazer uma a partir do MIDI, apague o `.dmf`.
- `tools/teste_*.py`: testes (precisam da ROM com TESTE): `teste_jogo.py` (salvar, portas, baús, chefes, morte, final),
  `teste_salas.py`, `teste_inimigos.py`, `teste_som.py`, `teste_macaco.py`. `MDCORE=blastem` usa o núcleo do BlastEm.

## Diferenças do original
- Tela de 320x224 em vez de 320x240: a câmera sobe e desce 16 linhas com o herói.
- Cores reduzidas para as 4 paletas do console, sem pontilhado.
- Luta com a Hydra: a lógica roda a 60 passos por segundo, mas a imagem só se renova cerca de 30 vezes. As cabeças piscam de leve, porque passam do
  limite de sprites por linha do console.
- Músicas: os 16 canais dos MIDIs foram reduzidos a 5 FM + 3 PSG + ruído + bateria gravada.

## Licença e créditos
Jogo e port SDL: GPLv2 (o port 3DS é de autor anônimo; o SDL é do ptitSeb). Música: Matajuurou.
Os timbres FM vêm do banco XG de Vitaliy Novichkov (Wohlstand), publicado sob MIT. A licença do editor
OPN2BankEditor é diferente da licença do banco. A bateria vem do FluidR3 GM, também MIT.
As licenças, atribuições e a identificação exata do banco estão em `CREDITOS.md` e `licencas/`.

## Robô de teste

`tools/robo/` contém o código do robô que joga a ROM usando botões.
Os vídeos, gravações, logs de partidas e backups de desenvolvimento não fazem parte desta publicação.

### Bug conhecido (veio do original)

- `src/jogo/enemies/seal.cpp`: a foca lê `s->x`/`s->y` depois de `enemyDestroy`; o item cai 12 px ao lado e 6 acima. Não corrigido.

### Músicas corrigidas (13/12/2026)

- `tools/mid2dmf.py` tinha quatro erros: um terço das notas do PSG ia para o canal da bateria; o PSG tocava duas oitavas acima; deslizes de mais
  de um semitom ficavam presos; e a grade de tempo entortava o ritmo. Todas as músicas foram refeitas, **menos `main01` (Mapa Principal)**, que o
  Arthur aprovou como estava. A versão principal aprovada foi mantida nesta publicação.
- Backups e gravações de versões anteriores foram omitidos; os módulos editáveis usados pela ROM estão em `arte/musica/`.
