// Hydra Castle Labyrinth - Mega Drive. Baseado no porte GPLv2 (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef GHOUL_H
#define GHOUL_H

#include "../collision.h"

typedef struct {
	int id;
	int hp;
	fix x, y;
	fix vsp, grav;
	int type;
	int onground;
	int dir;
	int state, timer, invincible;
	fix imageIndex;
	
	Mask mask;
} Ghoul;

void createGhoul(int x, int y, int type);

#endif
