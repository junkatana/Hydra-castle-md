// Hydra Castle Labyrinth - Mega Drive. Baseado no porte GPLv2 (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef FIREWHEEL_H
#define FIREWHEEL_H

typedef struct {
	int id;
	fix x, y;
	fix imageIndex;
	int hp;
	int blink;
	int dir;
	int hsp, vsp;
	int wallx, wally;
	int timer;
} Firewheel;

void createFirewheel(int x, int y, int dir);

#endif
