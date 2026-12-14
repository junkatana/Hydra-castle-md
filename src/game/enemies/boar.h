// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef BOAR_H
#define BOAR_H

typedef struct {
	int id;
	int hp;
	fix x, y;
	fix hsp;
	fix imageIndex;
	int blink;
	int dir;
	int state;
	int timer;
} Boar;

void createBoar(int x, int y);

#endif
