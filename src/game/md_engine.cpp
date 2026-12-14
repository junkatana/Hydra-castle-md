// Hydra Castle Labyrinth - Mega Drive: fixed-point maths, controller and sprite drawing. GPLv2.
#include "game.h"
#include "sine.h"

// sine in 2.14, quarter degrees, one and a quarter turns (for the cosine)
#include "sine14.h"

int fx_mul(int a, int b)
{
	s16_ ah = a >> 16, bh = b >> 16;
	u16_ al = a, bl = b;
	int r = (int)(mulu_w(al, bl) >> 16);
	if (bh == 0) ;
	else if (bh == -1) r -= al;
	else { r += (int)mulu_w(al, (u16_)bh); if (bh < 0) r -= alto(al); }
	if (ah == 0) return r;
	if (ah == -1) r -= bl;
	else { r += (int)mulu_w(bl, (u16_)ah); if (ah < 0) r -= alto(bl); }
	return r + alto(muls_w(ah, bh));
}

int fx_div(int a, int b)
{
	if (!b) return 0;
	bool n = (a < 0) != (b < 0);
	unsigned ua = a < 0 ? -a : a, ub = b < 0 ? -b : b, q = ua / ub, r = ua % ub;
	for (int i = 0; i < 16; i++) { r <<= 1; q <<= 1; if (r >= ub) { r -= ub; q |= 1; } }
	return n ? -(int)q : (int)q;
}

fix sind(fix g)
{
	short d = g.v >> 16;
	if ((unsigned short)d >= 360) {
		d = mods_w(d, 360);
		if (d < 0) d += 360;
	}
	return fix::raw(T_SENO[(d << 2) + ((g.v >> 14) & 3)]);
}

fix atan2d(fix y, fix x)
{
	int a = y.v >> 12, b = x.v >> 12;
	bool ny = a < 0, nx = b < 0;
	if (ny) a = -a;
	if (nx) b = -b;
	if (!(a | b)) return fix(0);
	fix r;
	if (a > 32000 || b > 32000) { a >>= 4; b >>= 4; }
	if (a <= b) r = fix::raw(T_ATAN[((unsigned)a << 8) / (unsigned)b]);
	else r = fix::raw((90 << 16) - T_ATAN[((unsigned)b << 8) / (unsigned)a]);
	if (nx) r = 180 - r;
	return ny ? -r : r;
}

fix distf(fix a, fix b)
{
	int x = a.v >> 10, y = b.v >> 10;
	if (x < 0) x = -x;
	if (y < 0) y = -y;
	if (x > 46000) x = 46000;
	if (y > 46000) y = 46000;
	unsigned s = mulu_w(x, x) + mulu_w(y, y), r = 0, t = 1u << 30;
	while (t > s) t >>= 2;
	while (t) { if (s >= r + t) { s -= r + t; r = (r >> 1) + t; } else r >>= 1; t >>= 2; }
	return fix::raw((int)(r << 10));
}

// ---------------------------------------------------------------- controller
Button btnUp, btnDown, btnLeft, btnRight, btnFaceUp, btnFaceDown, btnFaceLeft, btnFaceRight;
Button btnL, btnR, btnStart, btnSelect, btnAccept, btnDecline;

// 'pressed' is always relative to the last reading the game used: skipped steps read the controller more than once
// per frame, and comparing with the previous hardware reading lost the button press.
static unsigned short pad_usado;
unsigned short pad_novo;

static void bt(Button& b, int m)
{
	int a = (pad_agora & m) != 0, v = (pad_usado & m) != 0;
	b.held = a; b.pressed = a && !v; b.released = !a && v;
}

// B sword | C jump | A weapon | X/Z (or down + A) switch weapon | START items | MODE menu
void PHL_ScanInput()
{
	bt(btnUp, 1); bt(btnDown, 2); bt(btnLeft, 4); bt(btnRight, 8);
	bt(btnFaceLeft, 0x10); bt(btnFaceDown, 0x20); bt(btnFaceRight, 0x40);
	bt(btnStart, 0x80); bt(btnR, 0x100); bt(btnFaceUp, 0x200); bt(btnL, 0x400); bt(btnSelect, 0x800);
	bt(btnAccept, 0x20); bt(btnDecline, 0x10);
	pad_novo = pad_agora & ~pad_usado;
	pad_usado = pad_agora;
	if (btnFaceRight.pressed && btnDown.held) { btnFaceRight.pressed = 0; btnR.pressed = 1; }
	if (btnFaceUp.pressed) { btnFaceUp.pressed = 0; btnR.pressed = 1; }
}

// ---------------------------------------------------------------- sprites
static const Regiao R_[] = { REG_E, REG_M, REG_B, REG_H, REG_X, REG_T, REG_F, REG_I, REG_L, REG_1, REG_2, REG_3, REG_4, REG_5, REG_6, REG_7, REG_8 };
// image -> first region (H and bosses 4, 5 and 8 have more than one)
static const unsigned char PRIM[15] = {0, 0, 0, 1, 2, 3, 8, 5, 0, 6, 0, 9, 0, 7, 0};
static const unsigned char BOSS[9] = {0, 10, 11, 12, 13, 15, 17, 18, 19};
static unsigned char boss_r = 10;
unsigned short desenhoAlto;

static void esqueceRecorte();
void folhaBoss(int n) { boss_r = BOSS[n]; esqueceRecorte(); }

static unsigned ucxy;			// the same crop usually comes several times in a row
static short uimg = -1, ucel;
static void esqueceRecorte() { uimg = -1; }

void desenhaParte(int xv, int yv, unsigned cxy, int img)
{
	if (cxy != ucxy || (short)img != uimg) {
		const Regiao* r = &R_[img == imgBoss ? boss_r : PRIM[img]];
		short cx = (short)(cxy >> 16) >> 1, cy = (short)cxy >> 1;
		if (cx < 0 || cy < 0) return;
		while (cy >= r->y1) r++;
		int cel = r->base + (int)mulu_w(divu_w((u16_)(cy - r->y0), r->alt), r->cols) + divu_w((u16_)cx, r->larg);
		ucxy = cxy; uimg = img; ucel = cel;
	}
	int cel = ucel;
	short sy = (short)(yv >> 16) >> 1;
	if (quakeTimer > 0) { int q = quakeTimer & 3; if (q == 0) sy--; else if (q == 2) sy++; }
	vid_celula((short)(xv >> 16) >> 1, sy, cel, desenhoAlto);
}

void PHL_DrawTextBold(const char* s, int x, int y, int cor)
{
	short sx = x >> 1, sy = y >> 1;
	static const int base = R_[9].base;
	for (; *s; s++, sx += 8) if (*s != ' ') vid_celula(sx, sy, base + (cor << 6) + ((*s - 32) & 63), 0x8000);
}

void PHL_DrawTextBoldCentered(const char* s, int x, int y, int cor)
{
	int n = 0; while (s[n]) n++;
	PHL_DrawTextBold(s, x - n * 8, y, cor);
}
