// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef HYDRA_H
#define HYDRA_H

typedef struct {
	int id;
	int hp, blink;
	fix x, y;
	fix hsp, vsp;
	fix imageIndex;
	int state, timer;
	int patternCounter;
	char onground;
	char noheads;
	int headid[4];
} Hydra;

void createHydra(int x);

typedef struct {
	int id;
	int hp, blink;
	int dir;
	int position; //0 = lower 1 = higher
	fix imageIndex;
	fix neckRot;
	int state, timer, counter;
	int bodyid;
	fix bodyposX[7];
	fix bodyposY[7];
} Hydrahead;

int createHydrahead(int dir, int position, int bodyid);

typedef struct {
	int id;
	fix x, y;
	fix hsp, vsp;
	char inwall;
	char bounce;
	fix imageIndex;
} Hydragoop;

void createHydragoop(int x, int y, int hsp, int vsp);

typedef struct {
	int id;
	fix x, y;
	fix vsp;
	char bounce;
	fix imageIndex;
} Hydrarock;

void createHydrarock();

typedef struct {
	int id;
	int timer;
	fix x, y;
	fix angle;
	fix imageIndex;
} Hydrashock;

void createHydrashock(int x, int y);

#endif
