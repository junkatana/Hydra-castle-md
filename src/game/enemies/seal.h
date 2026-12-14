// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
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
