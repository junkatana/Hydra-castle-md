// Video layer of the port (SGDK). Coordinates are real room pixels: 320x240, the screen shows 224 lines.
#ifndef VIDEO_H
#define VIDEO_H
#ifdef __cplusplus
extern "C" {
#endif
typedef unsigned char b8;
typedef signed short i16;
typedef unsigned short w16;

typedef struct { i16 y0, y1, larg, alt, cols, base; } Regiao;

// input: controller bits
extern w16 pad_agora;
extern w16 vid_pula;			// 1 = this frame does not draw sprites (the game is late)
extern w16 vid_quadros;			// video frames spent by the last step
extern i16 vid_cam, vid_treme;
extern w16 vid_esc;			// dark room

void vid_init(void);
const b8* vid_sala(w16 sala);	// returns the room's objects
extern const b8* vid_sala_fore;
extern w16 vid_sala_nobj;
void vid_recarrega(void);		// back from a full screen to the same room
void vid_le_controle(void);
void tela_centro(w16 plano, i16 x, i16 y);
//		// loads the room (the screen stays off until vid_acende)
void vid_acende(void);
void vid_apaga(void);
void vid_troca(w16 tx, w16 ty);		// a dynamic tile changed (broken block or ladder)
extern w16 vid_custo;
void vid_marca(void);
void vid_anima(void);
typedef struct { i16 x, y; w16 tam, attr; } Spr;
typedef struct { i16 n, dx, dy; w16 tam, attr; } vid_rep;
extern Spr lista[112];
extern w16 nlista;
extern vid_rep vid_r;
// repeats the last drawn frame somewhere else; 0 = not possible (it has more than one piece)
static inline int vid_repete(i16 x, i16 y)
{
	if (vid_r.n != 1 || nlista >= 112) return 0;
	x += vid_r.dx; y += vid_r.dy;
	if ((w16)(x + 31) >= 351 || (w16)(y + 31) >= 255) return 1;
	Spr* s = &lista[nlista++];
	s->x = x; s->y = y; s->tam = vid_r.tam; s->attr = vid_r.attr;
	return 1;
}
void vid_grupo(void);
void vid_celula(i16 x, i16 y, w16 cel, w16 alto);
void vid_fim(void);			// closes the frame and waits for vblank
void vid_espera(void);

void vid_escuro(i16 cx, i16 cy, w16 grande);
void vid_corte(i16 h);			// entry curtain: h black lines at the top and bottom (0 = gone)

void vid_hud(w16 embaixo, i16 hp, i16 maxhp, w16 veneno, w16 municao, w16 arma);
void vid_hud_some(void);

// drawing canvas in RAM (boxes and text)
void cv_limpa(w16 larg_tiles, w16 alt_tiles, w16 caixa);
void cv_ret(i16 x, i16 y, i16 w, i16 h, w16 cor);
void cv_glifo(i16 x, i16 y, w16 g, w16 cor);
void cv_icone(i16 x, i16 y, const b8* p, i16 w, i16 h);
void cv_caixa_envia(void);
void cv_caixa_mostra(i16 x, i16 y);

// full screens (title, menus, inventory)
void tela_abre(void);
void tela_texto(const char* s, i16 col, i16 lin, w16 cor);
void tela_apaga(i16 col, i16 lin, i16 w, i16 h);
void tela_cv(i16 col, i16 lin);		// sends the drawing canvas to plane A
void tela_tiles(const b8* p, w16 n, w16 pos);
void tela_mapa(w16 plano, i16 col, i16 lin, i16 w, i16 h, w16 pos, w16 pal);
void tela_paleta(w16 n, const b8* p);
void tela_sprite(i16 x, i16 y, w16 tam, w16 pos, w16 pal);
void tela_rola(i16 y);
#define TELA_LIVRE 192			// first free position for tela_tiles (the font comes before it)

int sram_le(w16 pos, b8* d, w16 n);
void sram_grava(w16 pos, const b8* d, w16 n);
w16 vid_aleatorio(void);
void vid_morre(const char* msg);
void* mem_pega(w16 n);
void mem_solta(void* p);

void som_init(void);
void som_toca(w16 id, w16 canal);
void mus_toca(w16 id, w16 laco);
void mus_para(void);
#ifdef __cplusplus
}
#endif
#endif
