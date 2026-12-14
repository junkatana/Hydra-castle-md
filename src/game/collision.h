#ifndef COLLISION_H
#define COLLISION_H
#include "PHL.h"

typedef struct {
	char circle;	//1 if circle, 0 is rectangle
	char unused;
	short x, y;
	short w, h;		//width is the radius if it's a circle
} Mask;

int checkCollision(const Mask& m1, const Mask& m2);
int checkCollisionXY(const Mask& m, int x, int y);
int checkTileCollision(int type, const Mask& m);
PHL_Rect getTileCollision(int type, const Mask& m);
int checkTileCollisionXY(int type, int x, int y);
PHL_Rect getTileCollisionXY(int type, int x, int y);
PHL_Rect getTileCollisionWeapon(int type, const Mask& m);
#endif
