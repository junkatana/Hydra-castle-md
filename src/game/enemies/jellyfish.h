// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef JELLYFISH_H
#define JELLYFISH_H

typedef struct {
	int id;
	fix x, y;
	int ystart;
	fix spd;
	fix angle;
	int state;
	fix imageIndex;
} Jellyfish;

void createJellyfish(int x, int y);

#endif
