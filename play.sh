#!/usr/bin/env bash
# Hydra Castle Labyrinth (Mega Drive). B sword; C jump; A weapon; X/Y/Z or down+A switch weapon; Start items; Mode menu.
D="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
B="$D/../Dragon Quest 3/work/blastem-src/blastem"
[ -x "$B" ] || B=blastem
exec "$B" "$D/hydra-castle.bin" "$@"
