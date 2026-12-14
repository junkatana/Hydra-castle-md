// Hydra Castle Labyrinth - Mega Drive. Baseado no porte GPLv2 (https://github.com/ptitSeb/hydracastlelabyrinth).
#include "enemy.h"
#include "game.h"

void enemyDestroy(int id)
{
	if (enemies[id] != NULL) {
		if (enemies[id]->data.p != NULL) {
			free(enemies[id]->data);
		}
		enemies[id]->data = NULL;
	
		free(enemies[id]);
	}	
	enemies[id] = NULL;
}

