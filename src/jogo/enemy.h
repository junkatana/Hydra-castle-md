// Hydra Castle Labyrinth - Mega Drive. Baseado no porte GPLv2 (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef ENEMY_H
#define ENEMY_H

typedef struct {	
	anyp data; //Specific enemy struct
	void (*enemyStep)(void*);
	void (*enemyDraw)(void*);
	int type;
} Enemy;

void enemyDestroy(int id);

#endif
