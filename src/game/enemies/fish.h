// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef FISH_H
#define FISH_H

#include "../enemy.h"
#include "../collision.h"

typedef struct {
	int id;
	
	fix x, y;
	int xstart;
	fix imageIndex;
	fix spd;	
	int dir, turning;
	
	Mask mask;
} Fish;

void createFish(int x, int y, int dir);

void fishStep(Fish* f);
void fishDraw(Fish* f);

#endif
