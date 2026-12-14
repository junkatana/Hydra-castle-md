// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef BAT_H
#define BAT_H

typedef struct {
	int id;	
	fix x, y;
	int xstart, ystart;
	int type; //0 = gray | 1 = red
	int dir;
	fix imageIndex;
	int counter, timer, state;
} Bat;

void createBat(int x, int y, int type);

#endif
