// Hydra Castle Labyrinth - Mega Drive. Baseado no porte GPLv2 (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef GYRA_H
#define GYRA_H

typedef struct {
	int id;
	int hp;
	fix x, y;
	fix xrecord[144];
	fix yrecord[144];
	int state, timer, counter;
	int targx, targy;
	int invincible;
	fix dir;
	fix imageIndex;
} Gyra;

void createGyra(int x, int y);

#endif
