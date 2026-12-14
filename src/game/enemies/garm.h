// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef GARM_H
#define GARM_H

typedef struct {
	int id;
	int hp;
	fix x, y;
	fix hsp, vsp;
	int dir;
	fix imageIndex;
	int state, timer, blink, counter;
	int wallcounter, substate;
	int targx;
} Garm;

void createGarm(int x, int y);

typedef struct {
	int id;
	int hp;
	fix x, y;
	fix vsp, hsp;
	fix imageIndex;
	int counter;
	int blink;
	int inwall;
} Garmrock;

void createGarmrock(int x, int y, fix hsp, fix vsp);

#endif
