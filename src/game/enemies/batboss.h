// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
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
