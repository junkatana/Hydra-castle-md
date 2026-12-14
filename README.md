# Hydra Castle Labyrinth — Mega Drive

Port de **Hydra Castle Labyrinth** para Sega Mega Drive / Genesis, por **Junkatana**.
Jogo original de **E. Hashimoto (Buster, 2011)**, músicas de **Matajuurou**,
baseado na versão C/SDL de **ptitSeb** e no port para 3DS de autor anônimo.

## Download gratuito

- [Baixar a ROM completa (.bin)](https://junkatana.github.io/downloads/hydra-castle-md.bin)
- [Página do jogo, imagens e controles](https://junkatana.github.io/projeto.html?id=hydra-castle)

A ROM também está na raiz deste repositório: [`hydra-castle.bin`](hydra-castle.bin).
Não precisa aplicar patch nem fornecer outra ROM. Use um emulador de Mega Drive, como BlastEm ou
Genesis Plus GX, ou um cartucho flash compatível com SRAM. A verificação desta publicação foi feita em emulador;
o funcionamento em cada cartucho e console físico depende de teste no respectivo equipamento.

## O jogo

Explore o castelo e suas oito masmorras, encontre armas, equipamentos e chaves e enfrente os chefes até a Hydra.
Inclui salvamento em SRAM e a opção de salvamento automático a cada sala.
A tela foi adaptada para 320 × 224 e as músicas para FM/PSG do Mega Drive.

| Botão | Ação |
|---|---|
| B | Espada; segurar carrega o golpe com o equipamento necessário |
| C | Pular |
| A | Usar arma secundária |
| X, Y, Z ou ↓ + A | Trocar arma secundária |
| ↑ | Abrir baús e portas, salvar na pedra azul, subir escadas |
| Start | Inventário; A abre o menu dentro dele |
| Mode | Menu |

## Compilar

Requisitos: Python 3, dependências de `requirements.txt`, **SGDK 2.11**, GCC m68k-elf (testado com GCC 13),
Java, **Furnace** com exportação VGM e FluidR3 GM com FluidSynth para reconverter MIDIs.
As músicas editáveis `.dmf`, gráficos, mapas e efeitos necessários ao build estão incluídos.
Não há executáveis de emuladores, toolchains, vídeos ou gravações MP3 neste repositório.

```sh
python3 -m pip install -r requirements.txt
export SGDK=/opt/sgdk
export M68K_PREFIX=/caminho/para/bin/m68k-elf-
export FURNACE=/caminho/para/furnace
python3 build.py
```

O resultado é `hydra-castle.bin`. `python3 build.py --arte --som` reconverte os recursos.
Os `.dmf` existentes são preservados; a reconversão não refaz as composições a partir do MIDI.
Veja [LEIA-ME.md](LEIA-ME.md) para detalhes e limitações conhecidas.

### Testes opcionais

Os testes dependem de um núcleo libretro externo, não incluído. Para executar, por exemplo:

```sh
export MDCORE=/caminho/genesis_plus_gx_libretro.so
python3 build.py TESTE
python3 tools/teste_jogo.py save portas baus
python3 build.py
```

**Sempre rode `build.py` sem `TESTE` ao terminar**, para restaurar a ROM normal.
Os testes de comparação musical exigem gravações OGG de referência do upstream, omitidas desta publicação.
Não rode `tools/traduzir.py --forca`: esse comando sobrescreve ajustes manuais da lógica do port.

## Fontes e créditos

- `src/`: lógica adaptada, vídeo e áudio do Mega Drive.
- `arte/`: folhas de sprites e módulos de música usados pelo jogo.
- `tools/`: conversores, testes e ferramentas de desenvolvimento.
- `original/`: fontes e entradas do port SDL usados como referência, sem histórico Git nem builds para navegador.
- [CREDITOS.md](CREDITOS.md): atribuições e licenças dos componentes.
- [PUBLICACAO.md](PUBLICACAO.md): identificação e verificações da ROM publicada.

Código do jogo e port sob **GPLv2**, conforme o upstream; avisos específicos de componentes foram preservados.
Esta é uma adaptação não oficial, sem vínculo com a Sega.
