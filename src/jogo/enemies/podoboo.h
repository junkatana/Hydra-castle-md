// Hydra Castle Labyrinth - Mega Drive. Baseado no porte GPLv2 (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef PODOBOO_H
#define PODOBOO_H

typedef struct {
	int id;
	fix x, y;
	int ystart;	
	int hp;
	int blink;	
	int rot;
	fix yoffset;	
	fix vsp, grav;
	fix jumpheight;
	fix imageIndex;
	int timer, state;
} Podoboo;

void createPodoboo(int x, int y, int offset, int height);

#endif
