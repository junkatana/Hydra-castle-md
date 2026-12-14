// Hydra Castle Labyrinth - Mega Drive. Baseado no porte GPLv2 (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef BATBOSS_H
#define BATBOSS_H

typedef struct {
	int id;
	fix x, y;
	fix hsp, vsp, grav;
	fix imageIndex;
	fix ypos;
	fix rot;
	int hp;
	int state, timer, mode;
	int invincible;
} Batboss;

void createBatboss(int x, int y);

#endif
