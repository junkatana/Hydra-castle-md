// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef CRAB_H
#define CRAB_H

#include "../collision.h"

typedef struct {
	int id;
	int hp, invincible;
	fix x, y;
	fix hsp, vsp;
	fix imageIndex;
	int state, timer, counter;
	
	Mask mask;
} Crab;

void createCrab(int x, int y);

typedef struct {
	int id;
	fix x, y;
	fix angle;
	fix imageIndex;
	
	Mask mask;
} Electricity;

void createElectricity(int x, int y, fix angle, int minid);

#endif
