#!/usr/bin/env bash
# Hydra Castle Labyrinth (Mega Drive). B espada; C pulo; A arma; X/Y/Z ou baixo+A troca a arma; Start itens; Mode menu.
D="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
B="$D/../Dragon Quest 3/work/blastem-src/blastem"
[ -x "$B" ] || B=blastem
exec "$B" "$D/hydra-castle.bin" "$@"
