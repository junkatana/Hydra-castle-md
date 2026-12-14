// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef SKULL_H
#define SKULL_H

typedef struct {
	int id, state, timer;
	fix x, y;
	fix yoffset;
	int rot;
	fix dir;
	fix imageIndex;
} Skull;

void createSkull(int x, int y);

#endif
