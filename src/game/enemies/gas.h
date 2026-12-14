// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef GAS_H
#define GAS_H

//#include "../enemy.h"
//#include "../collision.h"

typedef struct {
	int id;
	int x, y;
	int state, timer;
	fix imageIndex;
	
	//Mask mask;
} Gas;

void createGas(int x, int y, int temp);

#endif
