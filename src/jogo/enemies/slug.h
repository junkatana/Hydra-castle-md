// Hydra Castle Labyrinth - Mega Drive. Baseado no porte GPLv2 (https://github.com/ptitSeb/hydracastlelabyrinth).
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
