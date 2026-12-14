// Hydra Castle Labyrinth - Mega Drive. Baseado no porte GPLv2 (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef PENDULUM_H
#define PENDULUM_H

#include "../collision.h"

typedef struct {
	int id;
	fix x, y;
	fix rotCounter, angle;
	
	Mask mask;
} Pendulum;

void createPendulum(int x, int y, int side);

void pendulumStep(Pendulum* p);
void pendulumDraw(Pendulum* p);

#endif
