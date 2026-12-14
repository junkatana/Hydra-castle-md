// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef SKELETON_H
#define SKELETON_H

#include "../collision.h"

typedef struct {
	int id;
	fix x, y;
	fix hsp;
	fix imageIndex;
	int dir;
	int hp;
	int state, timer, invincible;
	
	Mask mask;
} Skeleton;

void createSkeleton(int x, int y, int dir);

typedef struct {
	int id;
	fix x, y;
	fix hsp, vsp, grav;
	fix imageIndex;
	
	Mask mask;
} Bone;

void createBone(int x, int y, int dir);

#endif
