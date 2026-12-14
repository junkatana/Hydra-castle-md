// Hydra Castle Labyrinth - Mega Drive. Baseado no porte GPLv2 (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef WATERJUMPER_H
#define WATERJUMPER_H

#include "../enemy.h"

typedef struct {
	int id, type;
	
	fix x, y;
	int hp;
	int blink;
	int ystart, rot;
	fix yoffset;
	fix hsp, vsp, grav;
	
	fix imageIndex;	
	int state, timer;
	int height;
} WaterJumper;

void createWaterJumper(int x, int y, int type, int offset, int height);

#endif
