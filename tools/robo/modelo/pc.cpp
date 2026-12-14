// O que o jogo espera do video, do som e da memoria, para rodar a logica no PC.
#include "PHL.h"
int pc_desenha = 1;
extern "C" {
w16 pad_agora, vid_pula, vid_quadros = 1, vid_esc, vid_custo, vid_sala_nobj, nlista; i16 vid_cam, vid_treme; const b8* vid_sala_fore; Spr lista[112]; vid_rep vid_r;
unsigned short pc_alea = 0xC427; int pc_fim, pc_tempo, pc_erro, pc_coroa;
w16 vid_aleatorio(void) { w16 r = pc_alea; r ^= r >> 5; r ^= (w16)(r << 9); r ^= r >> 7; return pc_alea = r; }
static unsigned be32(const b8* p) { return p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
const b8* vid_sala(w16 n)
{
	const b8* s = arte + be32(A_salas + (n << 2)); int nd = s[35], nt = s[36] << 8 | s[37]; vid_sala_nobj = s[40] << 8 | s[41]; vid_sala_fore = s + 42;
	const b8* m = s + 42 + 192 + nd * 2 + nt * 2 + 1200 * 2; int nv = s[38] << 8 | s[39];
	for (int i = 0; i < nv; i++) m += 8 + ((m[3] << m[2]) << 1);
	return m;
}
void vid_fim(void) { pad_agora = (++pc_tempo & 8) ? 0x20 : 0; if (pc_tempo > 20000) { pc_fim = 2; } }	// caixas de texto: aperta C e solta
void vid_espera(void) {} void vid_marca(void) {} void vid_le_controle(void) {} void vid_anima(void) {} void vid_grupo(void) {}
void vid_acende(void) {} void vid_apaga(void) {} void vid_troca(w16, w16) {} void vid_recarrega(void) {} void vid_celula(i16, i16, w16, w16) {}
void vid_escuro(i16, i16, w16) {} void vid_corte(i16) {} void vid_hud(w16, i16, i16, w16, w16, w16) {} void vid_hud_some(void) {}
void cv_limpa(w16, w16, w16) {} void cv_ret(i16, i16, i16, i16, w16) {} void cv_glifo(i16, i16, w16, w16) {} void cv_icone(i16, i16, const b8*, i16, i16) {}
void cv_caixa_envia(void) {} void cv_caixa_mostra(i16, i16) {} void tela_abre(void) {} void tela_texto(const char*, i16, i16, w16) {} void tela_apaga(i16, i16, i16, i16) {}
void tela_cv(i16, i16) {} void tela_tiles(const b8*, w16, w16) {} void tela_mapa(w16, i16, i16, i16, i16, w16, w16) {} void tela_paleta(w16, const b8*) {}
void tela_sprite(i16, i16, w16, w16, w16) {} void tela_rola(i16) {} void tela_centro(w16, i16, i16) {}
int sram_le(w16, b8*, w16) { return 0; } void sram_grava(w16, const b8*, w16) {} void vid_morre(const char*) { pc_erro = 1; }
void som_toca(w16, w16) {} void mus_toca(w16, w16) {} void mus_para(void) {}
// blocos: mesmas quantidades do console, com tamanho de ponteiro de 64 bits
static unsigned long long peq[132][8], med[66][24], gra[6][40], enorme[400]; static unsigned char pl[132], ml[66], gl[6], np, nm, ng, eu, pronto;
void* mem_pega(w16 n)
{
	if (!pronto) { pronto = 1; for (int i = 0; i < 132; i++) pl[np++] = i; for (int i = 0; i < 66; i++) ml[nm++] = i; for (int i = 0; i < 6; i++) gl[ng++] = i; }
	if (n <= 64 && np) return peq[pl[--np]];
	if (n <= 192 && nm) return med[ml[--nm]];
	if (n <= 320 && ng) return gra[gl[--ng]];
	if (n <= 3200 && !eu) { eu = 1; return enorme; }
	pc_erro = 2; return enorme;
}
void mem_solta(void* p)
{
	char* a = (char*)p;
	if (a >= (char*)peq && a < (char*)(peq + 132)) pl[np++] = (a - (char*)peq) / sizeof peq[0];
	else if (a >= (char*)med && a < (char*)(med + 66)) ml[nm++] = (a - (char*)med) / sizeof med[0];
	else if (a >= (char*)gra && a < (char*)(gra + 6)) gl[ng++] = (a - (char*)gra) / sizeof gra[0];
	else eu = 0;
}
}
