// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef SLUG_H
#define SLUG_H

typedef struct {
	int id;
	int dir;
	fix x, y, vsp;
	fix imageIndex;
} Slug;

void createSlug(int x, int y, int dir);

#endif
