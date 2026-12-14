// Hydra Castle Labyrinth - Mega Drive. Baseado no porte GPLv2 (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef PUMPKIN_H
#define PUMPKIN_H

typedef struct {
	int id;
	int hp;
	int blink;
	fix x, y;
	int dir;
	fix imageIndex;
	int state, timer;
} Pumpkinenemy;

void createPumpkinenemy(int x, int y);

typedef struct {
	int id;
	int dir;
	fix x, y;
	fix vsp;
	fix imageIndex;
	int state, timer;
} Pumpkinhead;

void createPumpkinhead(int x, int y, int dir);

#endif
