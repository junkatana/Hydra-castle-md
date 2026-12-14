// Hydra Castle Labyrinth - Mega Drive: video. GPLv2.
// VRAM: 0x0000-0xBFFF tiles | 0xC000 plano A | 0xD000 janela (HUD) | 0xE000 plano B | 0xF000 sprites | 0xF400 hscroll
#include <genesis.h>
#include "video.h"
#include "arte.h"

#define W16(p) (*(const u16 *)(p))
#define S32_(p) (*(const u32 *)(p))
#define T_PRETO 1				// 1..8: tile com 8,1..7 linhas pretas em cima
#define T_ESC 16
#define T_HUD (T_ESC + N_ESC)			// 24x5
#define T_CAIXA (T_HUD + 120)			// 6 sprites de 4x4
#define T_SALA (T_CAIXA + 96)
#define T_SPR ((T_SALA + MAX_TILES_SALA + 3) & ~3)
#define T_FIM 1536
#define UNID ((T_FIM - T_SPR) / 4)
#define PA 0xC000
#define PJ 0xD000
#define PB 0xE000
#define HI 0x8000
#define PAL(n) ((n) << 13)

u16 pad_agora, vid_pula, vid_quadros, vid_esc;
s16 vid_cam, vid_treme;

static u16 ult_quadro;
static u32 cv32[960];				// 3840 bytes: area de desenho comum
#define cv ((u8 *)cv32)
static u32 hud32[960];
#define hud ((u8 *)hud32)
static u16 linha[64];

// ---------------------------------------------------------------- sprites
Spr lista[112];
u16 nlista;
vid_rep vid_r;				// o ultimo quadro desenhado, quando e um sprite so
static u16 sat[80 * 4], sat2[80 * 4];
#define MAXE 250
static struct { u16 q, tile, uso; } ent[MAXE + 1];
static u8 livre_e[MAXE + 1], nlivre_e;
static u8 vaga[N_QUADROS];
static u8 dono[UNID + 1];
static u16 cursor_u, relogio;
static const u16 *tab;

static void cache_zera(void)
{
	memset(vaga, 0, sizeof vaga);
	memset(dono, 0, sizeof dono);
	nlivre_e = 0;
	for (u16 i = MAXE; i; i--) livre_e[nlivre_e++] = i;
	cursor_u = 0;
}

static void solta_e(u8 e)
{
	u16 u = (ent[e].tile - T_SPR) >> 2;
	while (u < UNID && dono[u] == e) dono[u++] = 0;
	vaga[ent[e].q] = 0;
	livre_e[nlivre_e++] = e;
}

volatile u16 cont_carga, cont_passo;

static __attribute__((noinline)) u16 carrega(u16 q, const u8 *f)
{
	cont_carga++;
	u16 nt = f[1], n = (nt + 3) >> 2;
	for (u16 prot = 2; prot; prot--) {		// 1a volta protege o quadro anterior, que ainda esta na tela
		u16 u = cursor_u, ini = u, cont = 0;
		for (u16 passo = 0; passo < UNID + n; passo++) {
			cont_passo++;
			if (u >= UNID) { u = 0; ini = 0; cont = 0; }
			u8 d = dono[u];
			if (d && (u16)(relogio - ent[d].uso) < prot) { u++; ini = u; cont = 0; continue; }
			u++;
			if (++cont == n) {
				for (u16 k = ini; k < u; k++) if (dono[k]) solta_e(dono[k]);
				if (!nlivre_e) return 0;
				u8 e = livre_e[--nlivre_e];
				for (u16 k = ini; k < u; k++) dono[k] = e;
				ent[e].q = q; ent[e].tile = T_SPR + (ini << 2);
				vaga[q] = e;
				cursor_u = u;
				DMA_queueDma(DMA_VRAM, (void *)(A_tiles_spr + ((u32)W16(f + 4) << 5)), ent[e].tile << 5, nt << 4, 2);
				return e;
			}
		}
	}
	return 0;
}

void vid_celula(s16 x, s16 y, u16 cel, u16 alto)
{
	if (vid_pula) return;
	vid_r.n = 0;
	u16 q = tab[cel];
	if (!q) return;
	const u8 *f = A_quadros + ((u32)((const u16 *)A_quadros_off)[q] << 1);
	y -= vid_cam;
	if (x <= -64 || x >= 320 || y <= -64 || y >= 224) return;
	u16 e = vaga[q];
	if (!e) { e = carrega(q, f); if (!e) return; }
	ent[e].uso = relogio;
	u16 attr = ent[e].tile | PAL((u16)f[2]) | alto;
	u16 n = f[0];
	const s8 *p = (const s8 *)f + 8;
	vid_r.n = n;
	vid_r.dx = p[0]; vid_r.dy = p[1] - vid_cam; vid_r.tam = (u8)p[2]; vid_r.attr = attr + (u8)p[3];
	Spr *s = &lista[nlista];
	while (n--) {
		if (nlista >= 112) return;
		s16 sx = x + p[0], sy = y + p[1];
		if (sx > -32 && sx < 320 && sy > -32 && sy < 224) {
			s->x = sx; s->y = sy; s->tam = (u8)p[2]; s->attr = attr + (u8)p[3];
			s++; nlista++;
		}
		p += 4;
	}
}

/* Grupos: cada chamada de vid_grupo() abre um grupo de sprites (as cabecas da Hydra). Quando passam do limite de 320
   pixels por linha, o VDP some com os ultimos da lista; por isso a ordem dos grupos se inverte a cada quadro de video
   e as cabecas piscam de leve em vez de uma delas sumir de vez. */
static u16 grupo[8], ngrupo;
static vu16 ult_n, ult_g, vez_g;

void vid_grupo(void)
{
	if (!vid_pula && ngrupo < 8) grupo[ngrupo++] = nlista;
}

static u16 *poe_sat(u16 *d, u16 de, u16 ate, u16 *k)	// [de, ate) de tras para a frente
{
	Spr *s = &lista[ate];
	u16 n = ate - de, q = *k;
	while (n-- && q < 80) {				// o ultimo desenhado fica por cima
		s--;
		q++;
		*d++ = s->y + 128;
		*d++ = s->tam << 8 | q;
		*d++ = s->attr;
		*d++ = s->x + 128;
	}
	*k = q;
	return d;
}

static void fecha_sat(void)
{
	const u16 n = nlista, ng = ngrupo;
	u16 *d, k = 0;
	ult_g = 0;							// a interrupcao nao mexe enquanto as tabelas mudam
	d = poe_sat(sat, 0, n, &k);
	if (!k) { sat[0] = 0; sat[1] = 0; sat[2] = 0; sat[3] = 0; k = 1; }
	else d[-3] &= 0xFF00;
	DMA_queueDma(DMA_VRAM, sat, 0xF000, k << 2, 2);
	if (ng > 2) {
		u16 q = 0;
		d = poe_sat(sat2, grupo[ng - 1], n, &q);
		for (u16 i = 0; i + 1 < ng; i++) d = poe_sat(d, grupo[i], grupo[i + 1], &q);
		d = poe_sat(d, 0, grupo[0], &q);
		d[-3] &= 0xFF00;
		ult_n = q; vez_g = 0;
	}
	nlista = ngrupo = 0;
}

static void na_interrupcao(void)		// todo quadro de video, desenhe o jogo ou nao
{
	if (!ult_g) return;
	const u32 *p = (const u32 *)((vez_g ^= 1) ? sat2 : sat);
	*(vu32 *)VDP_CTRL_PORT = 0x70000003;		// VRAM 0xF000
	for (u16 n = ult_n; n; n--) { *(vu32 *)VDP_DATA_PORT = *p++; *(vu32 *)VDP_DATA_PORT = *p++; }
}

// ---------------------------------------------------------------- sala
static const u8 *sala_dins, *sala_var;
static u16 sala_n, hud_reenvia;
const u8 *vid_sala_fore;
u16 vid_sala_nobj;
static u16 sala_nf, sala_nd, sala_nvar, fase_a, passo_a, pos_a;
static u8 din[64];
#define MAXA 420
static u16 anim_of[MAXA], anim_pos[MAXA], nanim;
#define MAXC 640
static u16 fila_p[MAXC], fila_v[MAXC];
static volatile u16 nfila;

static void escreve_fila(void)
{
	vu32 *c = (vu32 *)VDP_CTRL_PORT;
	vu16 *d = (vu16 *)VDP_DATA_PORT;
	u16 *p = fila_p, *v = fila_v;
	for (u16 n = nfila; n; n--) {
		u16 a = PB + *p++;
		*c = 0x40000000 | (u32)(a & 0x3FFF) << 16 | (a >> 14);
		*d = *v++;
	}
	nfila = 0;
}

static inline u16 pos_plano(u16 pos)		// celula 0..1199 -> deslocamento no plano de 64 colunas
{
	u16 y = divu(pos, 40);
	return (y << 7) + ((pos - ((y << 5) + (y << 3))) << 1);
}

static void poe_var(const u8 *r)
{
	u16 nd = r[2], nf = r[3], m = 0;
	if (nd > 0 && din[r[4]]) m = 1;
	if (nd > 1 && din[r[5]]) m |= 2;
	if (nd > 2 && din[r[6]]) m |= 4;
	if (nd > 3 && din[r[7]]) m |= 8;
	u16 i = m;
	if (nf > 1) i = m * nf + fase_a;
	if (nfila >= MAXC) return;
	fila_p[nfila] = pos_plano(W16(r));
	fila_v[nfila++] = W16(r + 8 + (i << 1)) + T_SALA;
}

static void manda(const void *de, u16 para, u16 palavras)
{
	DMA_doDma(DMA_VRAM, (void *)de, para, palavras, 2);
}

static void sistema_tiles(void)
{
	memset(cv32, 0, 64 * 32);
	for (u16 i = 0; i < 8; i++)
		for (u16 y = 0; y < (i ? i : 8); y++) cv32[(T_PRETO + i) * 8 + y] = 0x11111111;
	manda(cv32, 0, 16 * 16);
	manda(A_esc_tiles, T_ESC << 5, N_ESC * 16);
}

static void limpa_plano(u16 end)
{
	DMA_doVRamFill(end, 0x1000, 0, 1);
	VDP_waitDMACompletion();
	VDP_setAutoInc(2);
}

static u16 acende;

void vid_apaga(void)
{
	acende = 0;
	VDP_setEnable(FALSE);
}

void vid_acende(void)
{
	acende = 1;
}

static u16 esc_mapa_ram[32 * 64];
static s16 esc_R;
static u16 esc_ok, corte_h;

const u8 *vid_sala(u16 n)
{
	DMA_clearQueue();
	nfila = 0; nlista = ngrupo = ult_g = 0;
	sala_n = n;
	cache_zera();
	hud_reenvia = 1;
	const u8 *s = arte + S32_(A_salas + (n << 2));
	PAL_setColors(0, (const u16 *)s, 16, CPU);
	s += 32;
	tab = (const u16 *)A_tabelas + (u32)s[1] * N_CELULAS;
	PAL_setColors(16, (const u16 *)A_pal_fixas, 32, CPU);
	PAL_setColors(48, (const u16 *)(A_pal3 + (s[1] << 5)), 16, CPU);
	PAL_setColor(0, 0);
	sala_nf = s[2]; sala_nd = s[3];
	u16 nt = W16(s + 4);
	sala_nvar = W16(s + 6);
	vid_sala_nobj = W16(s + 8);
	vid_sala_fore = s + 10;
	s += 10 + 192;
	sala_dins = s;
	s += sala_nd << 1;
	const u16 *lt = (const u16 *)s;
	u16 dest = T_SALA << 5;
	while (nt) {
		u16 k = nt > 120 ? 120 : nt;
		u32 *d = cv32;
		for (u16 i = k; i; i--) {
			const u32 *t = (const u32 *)(A_tiles_fundo + ((u32)*lt++ << 5));
			*d++ = *t++; *d++ = *t++; *d++ = *t++; *d++ = *t++;
			*d++ = *t++; *d++ = *t++; *d++ = *t++; *d++ = *t++;
		}
		manda(cv32, dest, k << 4);
		dest += k << 5;
		nt -= k;
	}
	const u16 *m = lt;
	for (u16 y = 0; y < 30; y++) {
		for (u16 x = 0; x < 40; x++) linha[x] = *m++ + T_SALA;
		manda(linha, PB + (y << 7), 40);
	}
	sala_var = (const u8 *)m;
	memset(din, 0, sizeof din);
	fase_a = passo_a = 0;
	nanim = 0;
	const u8 *r = sala_var;
	for (u16 i = 0; i < sala_nvar; i++) {
		if (r[3] > 1 && nanim < MAXA) { anim_of[nanim] = r - sala_var; anim_pos[nanim++] = pos_plano(W16(r)); }
		r += 8 + ((r[3] << r[2]) << 1);
	}
	pos_a = nanim;
	limpa_plano(PA);
	esc_ok = 0; corte_h = 0;
	VDP_setHorizontalScroll(BG_A, 0);
	VDP_setHorizontalScroll(BG_B, 0);
	VDP_setVerticalScroll(BG_A, 0);
	return r;
}

void vid_recarrega(void)
{
	u8 d[64];
	memcpy(d, din, sizeof d);
	vid_sala(sala_n);
	memcpy(din, d, sizeof d);
	const u8 *r = sala_var;
	for (u16 i = 0; i < sala_nvar; i++) {
		if (nfila >= MAXC) escreve_fila();
		poe_var(r);
		r += 8 + ((r[3] << r[2]) << 1);
	}
	escreve_fila();
}

void vid_troca(u16 tx, u16 ty)
{
	u16 k;
	for (k = 0; k < sala_nd; k++)
		if (sala_dins[k * 2] == tx && sala_dins[k * 2 + 1] == ty) break;
	if (k == sala_nd || din[k]) return;
	din[k] = 1;
	const u8 *r = sala_var;
	for (u16 i = 0; i < sala_nvar; i++) {
		u16 nd = r[2];
		for (u16 j = 0; j < nd; j++) if (r[4 + j] == k) { poe_var(r); break; }
		r += 8 + ((r[3] << nd) << 1);
	}
}

void vid_anima(void)
{
	if (!nanim) return;
	if (++passo_a == 8) {
		passo_a = 0;
		if (++fase_a >= sala_nf) fase_a = 0;
		pos_a = 0;
	}
	for (u16 i = 64; i && pos_a < nanim; i--, pos_a++) {
		const u8 *r = sala_var + anim_of[pos_a];
		if (r[2]) { poe_var(r); continue; }
		if (nfila >= MAXC) return;
		fila_p[nfila] = anim_pos[pos_a];
		fila_v[nfila++] = W16(r + 8 + (fase_a << 1)) + T_SALA;
	}
}

// ---------------------------------------------------------------- quadro
void vid_le_controle(void)
{
	pad_agora = JOY_readJoypad(JOY_1);
}

static u16 troca_janela = 0xFFFF;		// comando pendente do registrador da janela

void vid_espera(void)
{
	SYS_doVBlankProcess();
	if (troca_janela != 0xFFFF) { VDP_setWindowVPos(troca_janela >> 8, troca_janela & 0xFF); troca_janela = 0xFFFF; }
	if (nfila) escreve_fila();
	if (acende) { acende = 0; VDP_setEnable(TRUE); }
	vid_quadros = vtimer - ult_quadro;
	ult_quadro = vtimer;
	vid_le_controle();
}

volatile u16 mede_linhas;
u16 vid_custo;					// linhas de video gastas pelo ultimo passo desenhado
static u16 marca, vid_g;

u16 vid_agora(void);
u16 vid_agora(void)				// tempo em linhas (da a volta, so serve para diferencas)
{
	u16 t, v;
	do { t = vtimer; v = GET_VCOUNTER; } while (t != (u16)vtimer);
	return t * 262 + (v >= 224 ? v - 224 : v + 38);
}

void vid_marca(void) { marca = vid_agora(); }

void vid_fim(void)
{
	if (!vid_pula) {
		vid_g = ngrupo;
		fecha_sat();
		VDP_setVerticalScrollVSync(BG_B, vid_cam + vid_treme);
	}
	vid_custo = vid_agora() - marca;
	mede_linhas = vid_custo;
	vid_espera();
	if (!vid_pula) ult_g = vid_g > 2;
	relogio++;
}

// ---------------------------------------------------------------- escuridao e cortina
void vid_escuro(s16 cx, s16 cy, u16 grande)
{
	if (vid_pula) return;
	s16 x = cx - 80, y = cy - 80 - vid_cam;
	s16 R = y >> 3;
	if (!esc_ok || R != esc_R) {
		const u8 *m = A_esc_mapa + (grande ? 400 : 0);
		u16 de = 0, ate = 32;
		if (!esc_ok) {
			for (u16 i = 0; i < 32 * 64; i++) esc_mapa_ram[i] = HI | PAL(1) | T_PRETO;
		} else {
			s16 a = min(R, esc_R), b = max(R, esc_R) + 20;
			for (s16 l = max(a, -1); l < min(b, 29); l++) {
				u16 *d = &esc_mapa_ram[(l & 31) << 6];
				for (u16 i = 20; i; i--) *d++ = HI | PAL(1) | T_PRETO;
			}
			de = a < 0 ? 0 : a; ate = b > 29 ? 32 : b;
			if (a < 0) ate = 32;
		}
		for (s16 k = 0; k < 20; k++) {
			s16 l = R + k;
			if (l < -1 || l > 28) continue;
			u16 *d = &esc_mapa_ram[(l & 31) << 6];
			const u8 *q = m + k * 20;
			for (u16 i = 20; i; i--) *d++ = (HI | PAL(1) | T_ESC) + *q++;
		}
		if (de < ate) DMA_queueDma(DMA_VRAM, &esc_mapa_ram[de << 6], PA + (de << 7), (ate - de) << 6, 2);
		esc_R = R; esc_ok = 1;
	}
	VDP_setHorizontalScrollVSync(BG_A, x);
	VDP_setVerticalScrollVSync(BG_A, -(y & 7));
}

static void corte_linha(u16 l, u16 at)
{
	for (u16 i = 0; i < 40; i++) linha[i] = at;
	DMA_copyAndQueueDma(DMA_VRAM, linha, PA + (l << 7), 40, 2);
}

void vid_corte(s16 h)
{
	// so as linhas entre a borda velha e a nova mudam
	if (vid_esc) return;
	if (h < 0) h = 0;
	if (h > 112) h = 112;
	u16 a = corte_h, l0 = min(a, h) >> 3, l1 = (max(a, h) + 7) >> 3;
	if (a == (u16)h) return;
	for (u16 l = l0; l < l1 && l < 14; l++) {
		s16 r = h - (l << 3);
		u16 t = r <= 0 ? 0 : (HI | PAL(1) | (r >= 8 ? T_PRETO : T_PRETO + r));
		corte_linha(l, t);
		corte_linha(27 - l, t ? t | 0x1000 : 0);
	}
	corte_h = h;
}

// ---------------------------------------------------------------- HUD (janela, 24x5 tiles na RAM)
static s16 hud_hp, hud_max;
static u16 hud_mun, hud_arma, hud_ven, hud_lado, hud_esc, hud_vivo;

static inline void hpx(u8 *b, s16 x, s16 y, u8 c)
{
	u8 *p = b + ((((y >> 3) * 24) + (x >> 3)) << 5) + ((y & 7) << 2) + ((x & 7) >> 1);
	if (x & 1) *p = (*p & 0xF0) | c; else *p = (*p & 0x0F) | c << 4;
}

static void hud_figura(s16 x, s16 y, const u8 *p, s16 w, s16 h)
{
	for (s16 j = 0; j < h; j++)
		for (s16 i = 0; i < w; i += 2) {
			u8 v = *p++;
			hpx(hud, x + i, y + j, v >> 4);
			hpx(hud, x + i + 1, y + j, v & 15);
		}
}

static void hud_barra(s16 de, s16 ate, u8 c)
{
	for (s16 x = de; x < ate; x++) { hpx(hud, 38 + x, 8, c); hpx(hud, 38 + x, 9, c); hpx(hud, 38 + x, 10, c); }
}

static void hud_mapa(void)
{
	// em cima: linhas 0-4; embaixo: 22-26 (as demais da janela ficam vazias, ou pretas na sala escura)
	u16 v = vid_esc ? (HI | PAL(1) | T_PRETO) : 0;
	u16 l0 = hud_lado ? 22 : 0, n = hud_lado ? 6 : 5;
	for (u16 l = 0; l < n; l++) {
		for (u16 x = 0; x < 40; x++)
			linha[x] = (x < 24 && l < 5) ? (HI | PAL(1) | (T_HUD + l * 24 + x)) : v;
		DMA_copyAndQueueDma(DMA_VRAM, linha, PJ + ((l0 + l) << 7), 40, 2);
	}
	hud_esc = vid_esc;
	troca_janela = hud_lado ? (1 << 8 | 22) : 5;
}

void vid_hud_some(void)
{
	hud_vivo = 0;
	troca_janela = 0xFFFF;
	VDP_setWindowVPos(0, 0);
}

void vid_hud(u16 lado, s16 hp, s16 mx, u16 ven, u16 mun, u16 arma)
{
	u16 l1 = 0, tudo = 0;
	if (vid_pula) return;
	if (hp < 0) hp = 0;
	if (mx > 148) mx = 148;
	if (hp > mx) hp = mx;
	ven = ven > 0;
	if (hud_esc != vid_esc) hud_vivo = 0;		// na sala escura o fundo do HUD e preto
	if (!hud_vivo) {
		memset(hud32, 0, sizeof hud32);
		if (vid_esc) for (u16 i = 0; i < 960; i++) hud32[i] = 0x11111111;
		const u8 *p = A_hud_base;
		for (s16 j = 0; j < 32; j++)
			for (s16 i = 0; i < 184; i += 2) {
				u8 v = *p++;
				if (v >> 4) hpx(hud, 4 + i, 4 + j, v >> 4);
				if (v & 15) hpx(hud, 5 + i, 4 + j, v & 15);
			}
		hud_barra(0, mx, C_VERM);
		hud_barra(0, hp, ven ? C_ROSA : C_VERDE);
		hud_hp = hp; hud_max = mx; hud_ven = ven;
		hud_mun = hud_arma = 0xFFFF;
		hud_vivo = 1; hud_lado = !lado;
		tudo = 1;
	}
	if (mx != hud_max) { hud_barra(hud_max, mx, C_VERM); hud_max = mx; l1 = 1; }
	if (ven != hud_ven) { hud_barra(0, hp, ven ? C_ROSA : C_VERDE); hud_barra(hp, mx, C_VERM); hud_hp = hp; hud_ven = ven; l1 = 1; }
	if (hp != hud_hp) {
		if (hp > hud_hp) hud_barra(hud_hp, hp, ven ? C_ROSA : C_VERDE);
		else hud_barra(hp, hud_hp, C_VERM);
		hud_hp = hp; l1 = 1;
	}
	if (hud_reenvia) { hud_reenvia = 0; hud_lado = !lado; tudo = 1; }
	if (arma != hud_arma) { hud_figura(12, 12, A_hud_armas + arma * 128, 16, 16); hud_arma = arma; tudo = 1; }
	if (mun != hud_mun) {
		u16 d = divu(mun, 10);
		for (u16 k = 0; k < 2; k++) {
			const u8 *g = A_fonte_8 + (16 + (k ? mun - d * 10 : d)) * 32;
			for (u16 y = 0; y < 8; y++) for (u16 x = 0; x < 8; x++) {
				u8 v = g[y * 4 + (x >> 1)];
				v = x & 1 ? v & 15 : v >> 4;
				hpx(hud, 37 + k * 8 + x, 22 + y, v ? v : 1);
			}
		}
		hud_mun = mun; tudo = 1;
	}
	if (tudo) DMA_queueDma(DMA_VRAM, hud32, T_HUD << 5, 120 * 16, 2);
	else if (l1) DMA_queueDma(DMA_VRAM, hud + 24 * 32, (T_HUD + 24) << 5, 24 * 16, 2);
	if (lado != hud_lado || hud_esc != vid_esc) { hud_lado = lado; hud_mapa(); }
}

// ---------------------------------------------------------------- tela de desenho na RAM
static u16 cv_w, cv_h, cv_cx;

static inline u8 *cv_end(s16 x, s16 y)
{
	u16 t;
	if (cv_cx) t = ((x >> 5) << 4) + (((x >> 3) & 3) << 2) + (y >> 3);	// sprites de 4x4
	else t = (y >> 3) * cv_w + (x >> 3);
	return cv + (t << 5) + ((y & 7) << 2) + ((x & 7) >> 1);
}

static inline void cpx(s16 x, s16 y, u8 c)
{
	u8 *p = cv_end(x, y);
	if (x & 1) *p = (*p & 0xF0) | c; else *p = (*p & 0x0F) | c << 4;
}

void cv_limpa(u16 w, u16 h, u16 caixa)
{
	cv_w = w; cv_h = h; cv_cx = caixa;
	memset(cv32, 0, w * h * 32);
}

void cv_ret(s16 x, s16 y, s16 w, s16 h, u16 cor)	// por palavras de 8 pixels
{
	u32 v = cor | cor << 4; v |= v << 8; v |= v << 16;
	const s16 fx = x + w;
	for (s16 t = x & ~7; t < fx; t += 8) {
		u32 m = 0xFFFFFFFF;
		if (t < x) m >>= (x - t) << 2;
		if (t + 8 > fx) m &= 0xFFFFFFFF << ((t + 8 - fx) << 2);
		const u32 c = v & m, nm = ~m;
		for (s16 j = y; j < y + h; ) {
			u32 *p = (u32 *)cv_end(t, j);
			do { *p = (*p & nm) | c; p++; j++; } while (j < y + h && (j & 7));
		}
	}
}

void cv_glifo(s16 x, s16 y, u16 g, u16 cor)
{
	static const u16 N[16] = { 0, 0xF, 0xF0, 0xFF, 0xF00, 0xF0F, 0xFF0, 0xFFF, 0xF000, 0xF00F, 0xF0F0, 0xF0FF, 0xFF00, 0xFF0F, 0xFFF0, 0xFFFF };
	const u16 *g0 = (const u16 *)(A_fonte_kana + (g << 5));
	u32 v = cor | cor << 4; v |= v << 8; v |= v << 16;
	const u16 d = (x & 7) << 2;
	const s16 lim = cv_w << 3, alt = min(16, (cv_h << 3) - y);
	for (u16 c = 0; c < 3; c++) {			// ate 3 tiles de largura
		const s16 tx = (x & ~7) + (c << 3);
		if (tx >= lim) break;
		if (c == 2 && !d) break;
		const u16 *q = g0;
		for (s16 j = 0; j < alt; ) {
			u32 *p = (u32 *)cv_end(tx, y + j);
			do {
				const u16 b = *q++;
				u32 m = 0;
				if (b) {
					const u32 e = (u32)N[b >> 12] << 16 | N[(b >> 8) & 15], r = (u32)N[(b >> 4) & 15] << 16 | N[b & 15];
					if (c == 0) m = e >> d;
					else if (c == 1) m = d ? (e << (32 - d)) | (r >> d) : r;
					else m = r << (32 - d);
					if (m) *p = (*p & ~m) | (v & m);
				}
				p++; j++;
			} while (j < alt && ((y + j) & 7));
		}
	}
}

void cv_icone(s16 x, s16 y, const u8 *p, s16 w, s16 h)
{
	for (s16 j = 0; j < h; j++)
		for (s16 i = 0; i < w; i += 2) {
			u8 v = *p++;
			if (v >> 4) cpx(x + i, y + j, v >> 4);
			if (v & 15) cpx(x + i + 1, y + j, v & 15);
		}
}

void cv_caixa_envia(void)
{
	DMA_queueDma(DMA_VRAM, cv32, T_CAIXA << 5, 96 * 16, 2);
}

void cv_caixa_mostra(s16 x, s16 y)
{
	if (vid_pula) return;
	for (u16 i = 0; i < 6 && nlista < 112; i++) {
		Spr *s = &lista[nlista++];
		s->x = x + (i << 5); s->y = y; s->tam = 15; s->attr = HI | PAL(1) | (T_CAIXA + (i << 4));
	}
}

// ---------------------------------------------------------------- telas cheias
void tela_abre(void)
{
	vid_apaga();
	DMA_clearQueue();
	nfila = nlista = ngrupo = ult_g = 0; nanim = 0; pos_a = 0;
	vid_hud_some();
	limpa_plano(PA);
	limpa_plano(PB);
	VDP_setHorizontalScroll(BG_A, 0);
	VDP_setHorizontalScroll(BG_B, 0);
	VDP_setVerticalScroll(BG_A, 0);
	VDP_setVerticalScroll(BG_B, 0);
	manda(A_fonte_8, T_SALA << 5, 192 * 16);
	PAL_setColors(16, (const u16 *)A_pal_fixas, 32, CPU);
	PAL_setColor(0, 0);
	cache_zera();
	vid_cam = vid_treme = 0;
	esc_ok = 0;
}

void tela_texto(const char *s, s16 col, s16 lin, u16 cor)
{
	u16 n = 0;
	while (*s && n < 40) linha[n++] = HI | PAL(1) | (T_SALA + (cor << 6) + ((*s++ - 32) & 63));
	if (n) DMA_copyAndQueueDma(DMA_VRAM, linha, PA + ((lin & 31) << 7) + (col << 1), n, 2);
}

void tela_apaga(s16 col, s16 lin, s16 w, s16 h)
{
	memset(linha, 0, sizeof linha);
	for (s16 i = 0; i < h; i++) DMA_copyAndQueueDma(DMA_VRAM, linha, PA + (((lin + i) & 31) << 7) + (col << 1), w, 2);
}

void tela_cv(s16 col, s16 lin)
{
	u16 base = T_FIM - 120;
	DMA_queueDma(DMA_VRAM, cv32, base << 5, (cv_w * cv_h) << 4, 2);
	for (u16 y = 0; y < cv_h; y++) {
		for (u16 x = 0; x < cv_w; x++) linha[x] = PAL(1) | base++;
		DMA_copyAndQueueDma(DMA_VRAM, linha, PA + ((lin + y) << 7) + (col << 1), cv_w, 2);
	}
}

void tela_tiles(const u8 *p, u16 n, u16 pos) { manda(p, (T_SALA + pos) << 5, n << 4); }

void tela_mapa(u16 plano, s16 col, s16 lin, s16 w, s16 h, u16 pos, u16 pal)
{
	for (s16 y = 0; y < h; y++) {
		for (s16 x = 0; x < w; x++) linha[x] = PAL(pal) | (T_SALA + pos++);
		DMA_copyAndQueueDma(DMA_VRAM, linha, (plano ? PB : PA) + ((lin + y) << 7) + (col << 1), w, 2);
	}
}

void tela_paleta(u16 n, const u8 *p) { PAL_setColors(n << 4, (const u16 *)p, 16, CPU); PAL_setColor(0, 0); }

void tela_sprite(s16 x, s16 y, u16 tam, u16 pos, u16 pal)
{
	if (nlista >= 112) return;
	Spr *s = &lista[nlista++];
	s->x = x; s->y = y; s->tam = tam; s->attr = PAL(pal) | (T_SALA + pos);
}

void tela_centro(u16 p, s16 x, s16 y)
{
	VDP_setHorizontalScroll(p ? BG_B : BG_A, -x);
	VDP_setVerticalScroll(p ? BG_B : BG_A, y);
	if (p) vid_cam = y;
}

void tela_rola(s16 y) { VDP_setVerticalScrollVSync(BG_A, y); }

// ---------------------------------------------------------------- SRAM (so com as interrupcoes desligadas)
int sram_le(u16 pos, u8 *d, u16 n)
{
	u8 s = 0x5A, m;
	SYS_disableInts();
	SRAM_enableRO();
	m = SRAM_readByte(pos);
	for (u16 i = 0; i < n; i++) { d[i] = SRAM_readByte(pos + 2 + i); s = (s << 1 | s >> 7) ^ d[i]; }
	u8 c = SRAM_readByte(pos + 1);
	SRAM_disable();
	SYS_enableInts();
	return m == 0xA7 && c == s;
}

void sram_grava(u16 pos, const u8 *d, u16 n)
{
	u8 s = 0x5A;
	SYS_disableInts();
	SRAM_enable();
	SRAM_writeByte(pos, d ? 0xA7 : 0);
	for (u16 i = 0; d && i < n; i++) { SRAM_writeByte(pos + 2 + i, d[i]); s = (s << 1 | s >> 7) ^ d[i]; }
	SRAM_writeByte(pos + 1, s);
	SRAM_disable();
	SYS_enableInts();
}

u16 vid_aleatorio(void) { return random(); }

// ---------------------------------------------------------------- memoria dos objetos: blocos de tamanho fixo
static u32 peq[132][6], med[66][24], gra[6][40];
static u32 enorme[400];
u16 mem_min[3] = {132, 66, 6};			// menor sobra de cada tamanho (para medir)
static u8 peq_l[132], med_l[66], gra_l[6], npeq, nmed, ngra, enorme_u;

static void mem_init(void)
{
	for (u16 i = 0; i < 132; i++) peq_l[npeq++] = i;
	for (u16 i = 0; i < 66; i++) med_l[nmed++] = i;
	for (u16 i = 0; i < 6; i++) gra_l[ngra++] = i;
}

void *mem_pega(u16 n)
{
	if (n <= 24 && npeq) { npeq--; if (npeq < mem_min[0]) mem_min[0] = npeq; return peq[peq_l[npeq]]; }
	if (n <= 96 && nmed) { nmed--; if (nmed < mem_min[1]) mem_min[1] = nmed; return med[med_l[nmed]]; }
	if (n <= 160 && ngra) { ngra--; if (ngra < mem_min[2]) mem_min[2] = ngra; return gra[gra_l[ngra]]; }
	if (n <= 1600 && !enorme_u) { enorme_u = 1; return enorme; }
	vid_morre("SEM MEMORIA");
	return 0;
}

void mem_solta(void *p)
{
	u32 a = (u32)p;
	if (a >= (u32)peq && a < (u32)(peq + 132)) peq_l[npeq++] = divu(a - (u32)peq, 24);
	else if (a >= (u32)med && a < (u32)(med + 66)) med_l[nmed++] = divu(a - (u32)med, 96);
	else if (a >= (u32)gra && a < (u32)(gra + 6)) gra_l[ngra++] = divu(a - (u32)gra, 160);
	else enorme_u = 0;
}

volatile u16 vid_erro;

void vid_morre(const char *msg)
{
	vid_erro = 1;
	SYS_die(msg);
}

#ifdef PERFIL
extern void perfil_hint(void);
u32 perfil_buf[512];
vu16 perfil_n;
vu16 perfil_liga = 1;
__asm__(".text\n.globl perfil_hint\nperfil_hint:\n tst.w perfil_liga\n beq.s 1f\n movem.l %d0/%a0,-(%sp)\n move.w perfil_n,%d0\n lea perfil_buf,%a0\n"
	" move.l 10(%sp),(%a0,%d0.w)\n addq.w #4,%d0\n and.w #0x7FC,%d0\n move.w %d0,perfil_n\n movem.l (%sp)+,%d0/%a0\n1: rte\n");
#endif

void vid_init(void)
{
	SYS_disableInts();
	VDP_setEnable(FALSE);
	VDP_setScreenWidth320();
	VDP_setPlaneSize(64, 32, FALSE);
	VDP_setBGAAddress(PA);
	VDP_setWindowAddress(PJ);
	VDP_setBGBAddress(PB);
	VDP_setSpriteListAddress(0xF000);
	SYS_setVIntCallback(na_interrupcao);
	VDP_setHScrollTableAddress(0xF400);
	VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
	VDP_setBackgroundColor(0);
	DMA_doVRamFill(0, 0, 0, 1);
	VDP_waitDMACompletion();
	VDP_setAutoInc(2);
	sistema_tiles();
	cache_zera();
	mem_init();
	VDP_setWindowVPos(0, 0);
	tab = (const u16 *)A_tabelas;
	SYS_enableInts();
	ult_quadro = vtimer;
#ifdef PERFIL
	SYS_setHIntCallback(perfil_hint);
	VDP_setHIntCounter(6);
	VDP_setHInterrupt(TRUE);
#endif
}
