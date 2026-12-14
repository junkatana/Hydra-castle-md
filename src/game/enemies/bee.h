// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef BEE_H
#define BEE_H

typedef struct {
	int id;
	fix x, y;
	int xstart, ystart;
	fix hsp, vsp;
	fix imageIndex;
	int dir, state, timer;
	fix hoverdir;
} Bee;

void createBee(int x, int y, int dir);

#endif
