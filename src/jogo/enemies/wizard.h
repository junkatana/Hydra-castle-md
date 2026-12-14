// Hydra Castle Labyrinth - Mega Drive. Baseado no porte GPLv2 (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef WIZARD_H
#define WIZARD_H

#include "../collision.h"

typedef struct {
	int id;
	fix x, y;
	fix imageIndex;
	int state, timer, visible;
	
	Mask mask;
} Wizard;

void createWizard(int x, int y);

void wizardStep(Wizard* w);
void wizardDraw(Wizard* w);

#endif
