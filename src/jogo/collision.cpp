// Hydra Castle Labyrinth - Mega Drive: colisoes (reescritas para o 68000, mesmo comportamento). GPLv2.
#include "collision.h"
#include "game.h"
#include "object.h"

static unsigned char div40[644];
void colisaoInit() { int q = 0, r = 0; for (int i = 0; i < 644; i++) { div40[i] = q; if (++r == 40) { r = 0; q++; } } }

static inline int longe(int dx, int dy, int r) { return mul_ii(dx, dx) + mul_ii(dy, dy) > mul_ii(r, r); }

static int checkMix(const Mask& r, const Mask& c)
{
	short dx = 0, dy = 0;
	if (c.x < r.x) dx = r.x - c.x; else if (c.x > r.x + r.w) dx = c.x - (r.x + r.w);
	if (dx > c.w) return 0;
	if (c.y < r.y) dy = r.y - c.y; else if (c.y > r.y + r.h) dy = c.y - (r.y + r.h);
	if (dy > c.w) return 0;
	return !dx || !dy || !longe(dx, dy, c.w);
}

int checkCollision(const Mask& a, const Mask& b)
{
	if (a.unused == 1 || b.unused == 1) return 0;
	if (a.circle) {
		if (!b.circle) return checkMix(b, a);
		short r = a.w + b.w + 1, dx = b.x - a.x, dy = b.y - a.y;
		if (dx >= r || dx <= -r || dy >= r || dy <= -r) return 0;
		return mul_ii(dx, dx) + mul_ii(dy, dy) < mul_ii(r, r);
	}
	if (b.circle) return checkMix(a, b);
	return !(a.x > (short)(b.x + b.w) || (short)(a.x + a.w) < b.x || a.y > (short)(b.y + b.h) || (short)(a.y + a.h) < b.y);
}

int checkCollisionXY(const Mask& m, int x, int y)
{
	if (m.unused == 1) return 0;
	if (m.circle) {
		short dx = x - m.x, dy = y - m.y;
		if (dx > m.w || dx < -m.w || dy > m.w || dy < -m.w) return 0;
		return !longe(dx, dy, m.w);
	}
	return x >= m.x && x <= m.x + m.w && y >= m.y && y <= m.y + m.h;
}

struct Cantos { unsigned char x0, x1, y0, y1; };
static inline void cantos(Cantos& c, const Mask& m)
{
	short x = m.x, y = m.y;
	if (x < 0) x = 0; else if (x + m.w > 640) x = 640 - m.w;
	if (y < 0) y = 0; else if (y + m.h > 480) y = 480 - m.h;
	c.x0 = div40[x]; c.y0 = div40[y];
	short a = x + m.w - 1, b = y + m.h - 1;
	c.x1 = a < 0 ? 0 : div40[a]; c.y1 = b < 0 ? 0 : div40[b];
}

int checkTileCollision(int type, const Mask& m)
{
	Cantos c; cantos(c, m);
	unsigned char t = type;
	const unsigned char *a = collisionTiles[c.x0], *b = collisionTiles[c.x1];
	return a[c.y0] == t || b[c.y0] == t || a[c.y1] == t || b[c.y1] == t;
}

static const short q40[17] = {0, 40, 80, 120, 160, 200, 240, 280, 320, 360, 400, 440, 480, 520, 560, 600, 640};

PHL_Rect getTileCollision(int type, const Mask& m)
{
	PHL_Rect r; r.x = r.y = -1; r.w = r.h = 40;
	Cantos c; cantos(c, m);
	unsigned char t = type, x, y;
	const unsigned char *a = collisionTiles[c.x0], *b = collisionTiles[c.x1];
	if (a[c.y0] == t) { x = c.x0; y = c.y0; }
	else if (b[c.y0] == t) { x = c.x1; y = c.y0; }
	else if (a[c.y1] == t) { x = c.x0; y = c.y1; }
	else if (b[c.y1] == t) { x = c.x1; y = c.y1; }
	else return r;
	r.x = q40[x]; r.y = q40[y];
	return r;
}

int checkTileCollisionXY(int type, int x, int y)
{
	if (x < 0) x = 0; else if (x > 640) x = 640;
	if (y < 0) y = 0; else if (y > 480) y = 480;
	return collisionTiles[div40[x]][div40[y]] == type;
}

PHL_Rect getTileCollisionXY(int type, int x, int y)
{
	PHL_Rect r; r.x = r.y = -1; r.w = r.h = 40;
	if (x < 0) x = 0; else if (x > 640) x = 640;
	if (y < 0) y = 0; else if (y > 480) y = 480;
	if (collisionTiles[div40[x]][div40[y]] == type) { r.x = q40[div40[x]]; r.y = q40[div40[y]]; }
	return r;
}

//Heavier tile collision that omits destroyable blocks
PHL_Rect getTileCollisionWeapon(int type, const Mask& m)
{
	PHL_Rect r; r.w = r.h = 40;
	Cantos c; cantos(c, m);
	for (int i = 0; i < 4; i++) {
		int x = i & 1 ? c.x1 : c.x0, y = i & 2 ? c.y1 : c.y0;
		if (collisionTiles[x][y] != type) continue;
		r.x = q40[x]; r.y = q40[y];
		int quebra = 0;
		for (int a = 0; a < MAX_OBJECTS; a++)
			if (objects[a] != NULL && objects[a]->type == 3) {
				Destroyable* d = objects[a]->data;
				if (r.x == d->x && r.y == d->y) { quebra = 1; break; }
			}
		if (!quebra) return r;
	}
	r.x = r.y = -1;
	return r;
}
