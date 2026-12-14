// Hydra Castle Labyrinth - Mega Drive: what the original game expects from the PHL library. GPLv2.
#ifndef PHL_H
#define PHL_H
#include "../fix.h"
#include "../video.h"
#include "art.h"

#ifndef NULL
#define NULL 0
#endif

template<class T> static inline typename se<ehint<T>::v, T&>::t operator+=(T& a, fix b) { a = (T)(int)(fix(a) + b); return a; }
template<class T> static inline typename se<ehint<T>::v, T&>::t operator-=(T& a, fix b) { a = (T)(int)(fix(a) - b); return a; }
template<class T> static inline typename se<ehint<T>::v, T&>::t operator*=(T& a, fix b) { a = (T)(int)(b * a); return a; }

typedef struct { short x, y, w, h; } PHL_Rect;
typedef struct { unsigned char pressed, held, released; } Button;
extern Button btnUp, btnDown, btnLeft, btnRight, btnFaceUp, btnFaceDown, btnFaceLeft, btnFaceRight;
extern Button btnL, btnR, btnStart, btnSelect, btnAccept, btnDecline;
void PHL_ScanInput();

typedef signed char PHL_Music;
typedef int PHL_Sound;
struct Indice { constexpr int operator[](int i) const { return i; } };
static constexpr Indice sounds = {}, images = {};
typedef int PHL_Surface;

void PHL_PlayMusic(PHL_Music m);
void PHL_StopMusic();
static inline void PHL_PlaySound(PHL_Sound s, int canal) { som_toca(s, canal); }

#define WHITE 0
#define RED 1
#define YELLOW 2
void PHL_DrawTextBold(const char* s, int x, int y, int cor);
void PHL_DrawTextBoldCentered(const char* s, int x, int y, int cor);

void folhaBoss(int n);
void desenhaParte(int x, int y, unsigned cxy, int img);
static inline void PHL_DrawSurfacePart(fix x, fix y, int cropx, int cropy, int, int, int img)
{
	if (!vid_pula) desenhaParte(x.v, y.v, ((unsigned)cropx << 16) | (unsigned short)cropy, img);
}

static inline anyp malloc(unsigned long n) { return anyp(mem_pega(n)); }
static inline void free(void* p) { if (p) mem_solta(p); }
static inline int rnd() { return vid_aleatorio() & 0x7FFF; }
#endif
