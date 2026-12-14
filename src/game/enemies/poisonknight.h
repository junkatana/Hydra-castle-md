// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef POISONKNIGHT_H
#define POISONKNIGHT_H

typedef struct {
	int id;
	int hp;
	fix x, y;
	fix imageIndex;
	int dir;
	int blink;
	int timer;
	int state;
} Poisonknight;

void createPoisonknight(int x, int y);

typedef struct {
	int id;
	fix x, y;
	int dir;
	fix imageIndex;
} Goop;

void createGoop(int x, int y, int dir);

#endif
