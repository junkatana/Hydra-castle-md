// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef DODO_H
#define DODO_H

#include "../collision.h"

typedef struct {
	int id;
	fix x, y;
	fix vsp, hsp, grav;
	int dir, onground;
	fix imageIndex;
	int state, timer, hp;
	int blink;
	int tojump, jumptoggle;
	int flag;
	
	//Mask mask;
} Dodo;

void createDodo(int x, int y, int flag);

#endif
