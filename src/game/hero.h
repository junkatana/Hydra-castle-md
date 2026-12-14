// Hydra Castle Labyrinth - Mega Drive. Based on the GPLv2 port (https://github.com/ptitSeb/hydracastlelabyrinth).
#ifndef HERO_H
#define HERO_H

#include "PHL.h"
#include "collision.h"

extern fix herox, heroy;
extern fix herohp, maxhp;
extern int heroAmmo, maxAmmo;
extern int heroWeapon;

extern Mask heroMask;
extern Mask shieldMask;

void heroSetup();
void heroCleanup();
int heroStep();
void heroDraw();

int heroHit(int damage, int centerx);

void heroPoison();
void heroStone();

const Mask& getHeroMask();

int getHeroState();
void setHeroState(int s);

int getHeroInvincible();

int getHeroDirection();
void setHeroDirection(int d);

fix getHeroImageIndex();
void setHeroImageIndex(fix index);

fix getHeroVsp();
fix getHeroHsp();

void setHeroHsp(fix newHsp);
void setHeroVsp(fix newVsp);

int getHeroOnground();
void setHeroOnground(int val);

void setHeroTimer(int t);

int getHeroPoisoned();

void heroStun();

void setHeroCanjump(int set);

#endif
