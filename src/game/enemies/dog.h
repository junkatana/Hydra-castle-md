// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef DOG_H
#define DOG_H

typedef struct {
	int id;
	int hp;
	int blink;
	fix x, y;
	fix vsp, hsp;
	fix imageIndex;
	int dir;
	int state, timer, counter;
} Dog;

void createDog(int x, int y);

#endif
