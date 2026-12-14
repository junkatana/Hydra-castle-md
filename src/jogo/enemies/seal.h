// Hydra Castle Labyrinth - Mega Drive. Baseado no porte GPLv2 (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef SEAL_H
#define SEAL_H

typedef struct {
	int id, hp;
	fix x, y;
	fix imageIndex;
	int dir, state, timer;
	int invincible;
} Seal;

void createSeal(int x, int y);

#endif
