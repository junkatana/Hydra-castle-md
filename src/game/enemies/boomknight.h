// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef BOOMKNIGHT_H
#define BOOMKNIGHT_H

typedef struct {
	int id;
	int hp;
	int blink;
	fix x, y;
	int dir;
	fix imageIndex;
	int state, timer;
} Boomknight;

void createBoomknight(int x, int y);

typedef struct {
	int id;
	int dir;
	fix x, y;
	fix hsp;
	fix imageIndex;
	int timer;
} Boom;

void createBoom(int x, int y, int dir);

#endif
