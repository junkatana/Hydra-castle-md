// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef THWOMP_H
#define THWOMP_H

//#include "../collision.h"

typedef struct {
	int id;
	fix x, y;
	fix vsp, grav;
	fix imageIndex;
	int type, state, timer, dir;
	int hp, blink;
	int delay;
} Thwomp;

void createThwomp(int x, int y, int type, int offset, int delay, int dir);

#endif
