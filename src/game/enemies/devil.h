// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef DEVIL_H
#define DEVIL_H

typedef struct {
	int id;
	fix x, y;
	fix ystart, newystart;
	fix hsp;
	int hp;
	int state, timer;
	int blink;
	int boblen, bobspd;
	fix tailangle, bobcounter, rotcounter, rotspd;
	fix imageIndex;
} Devil;

void createDevil(int x, int y);

typedef struct {
	int id;
	fix x, y;
	fix dir;
	fix imageIndex;
} Orb;

void createOrb(int x, int y, fix dir);

#endif
