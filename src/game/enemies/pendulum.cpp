// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
#include "pendulum.h"
#include "../enemy.h"
#include "../game.h"
#include "../hero.h"

void createPendulum(int x, int y, int side)
{
	int i;
	for (i = 0; i < MAX_ENEMIES; i++) {
		if (enemies[i] == NULL) {
			Enemy* e = malloc(sizeof *e);
			Pendulum* p = malloc(sizeof *p);
			p->id = i;
			
			p->x = x;
			p->y = y;
			
			p->angle = 0;
			p->rotCounter = 180;
			if (side == 1) {
				p->rotCounter += 180;
			}
			
			p->mask.circle = 1;
			p->mask.unused = 0;
			p->mask.w = 24;
			p->mask.x = 0;
			p->mask.y = 0;
			
			e->data = p;
			e->enemyStep = (void (*)(void*))pendulumStep;
			e->enemyDraw = (void (*)(void*))pendulumDraw;
			e->type = 22;
			
			enemies[i] = e;
			i = MAX_ENEMIES;
		}
	}
}

void pendulumStep(Pendulum* p)
{
	p->rotCounter += 2;
	if (p->rotCounter >= 360) {
		p->rotCounter -= 360;
	}
	
	p->angle += (3.15 * cosd(p->rotCounter));
	
	//Update Mask	
	p->mask.x = p->x + (96 * cosd((p->angle + 90)));
	p->mask.y = p->y + (96 * sind((p->angle + 90)));
	
	//Hit Player
	if (checkCollision(p->mask, getHeroMask())) {
		heroHit(15, p->mask.x);
	}
}

void pendulumDraw(Pendulum* p)
{
	int drawX = p->x,
		drawY = p->y;
		
	static const short len[] = {0, 16, 32, 48, 66, 96};
	static const short cropX[] = {64, 64, 64, 64, 0, 576};
	static const short cropY[] = {128, 128, 128, 128, 128, 64};
	
	int i;
	fix c = cosd(p->angle + 90), s = sind(p->angle + 90);
	for (i = 0; i < 6; i++) {
		drawX = p->x + (len[i] * c);
		drawY = p->y + (len[i] * s);
		
		PHL_DrawSurfacePart(drawX- 32, drawY - 32, cropX[i], cropY[i], 64, 64, images[imgMisc32]);
	}
}
