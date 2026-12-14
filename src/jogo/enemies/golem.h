// Hydra Castle Labyrinth - Mega Drive. Baseado no porte GPLv2 (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef GOLEM_H
#define GOLEM_H

typedef struct {
	int id;
	fix x, y;
	fix imageIndex;
	int hp;
	int dir;
	int state;
	int blink;
} Golem;

void createGolem(int x, int y, int dir);

#endif
