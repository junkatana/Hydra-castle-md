// Hydra Castle Labyrinth - Mega Drive. Baseado no porte GPLv2 (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef SLIME_H
#define SLIME_H

typedef struct {
	int id;	
	fix x, y;
	int type; //0 = blue | 1 = red | 2 = yellow
	int offset;
	fix vsp, hsp, grav;
	fix imageIndex;
	int counter, timer, state;
	int hp;	
} Slime;

void createSlime(int x, int y, int type, int offset);

#endif
