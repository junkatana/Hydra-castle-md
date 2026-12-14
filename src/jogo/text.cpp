// Hydra Castle Labyrinth - Mega Drive: textos com a fonte do jogo, na tela de desenho (pixels reais). GPLv2.
#include "game.h"
#include "text.h"

static char gameLanguage = ENGLISH;

static const unsigned char* msg(int m) { return (gameLanguage == ENGLISH ? A_texto_en : A_texto_jp) + (m << 6); }

int textLength(int m)
{
	const unsigned char* p = msg(m);
	int n = 32;
	while (n && !p[n * 2 - 2] && !p[n * 2 - 1]) n--;
	return n;
}

int drawCharacter(int cx, int cy, int x, int y)
{
	if (cx | cy) cv_glifo(x, y, cy * 20 + cx, C_BRANCO);
	return x + 9;
}

int drawText(int m, int x, int y)
{
	const unsigned char* p = msg(m);
	for (int n = textLength(m); n; n--, p += 2) x = drawCharacter(p[0], p[1], x, y);
	return x;
}

void drawTextCentered(int m, int x, int y) { drawText(m, x - (textLength(m) / 2) * 9, y); }
void setLanguage(char l) { gameLanguage = l; }
char getLanguage() { return gameLanguage; }
