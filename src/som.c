/* Som pelo XGM2: musica (FM, PSG e bateria no canal 1 de PCM) e efeitos nos canais 2 e 3 de PCM.
   O jogo tem 5 canais logicos de efeito; cada um fica num dos dois, e toma o outro se o seu estiver ocupado. */
#include <genesis.h>
#include "video.h"
#include "som_dados.h"

extern const struct { const u8 *d; u32 n; } som_efeitos[];
extern const u8 *const som_musicas[];
static u8 onde[8], prio[2];
static s16 tocando;

void som_init(void)
{
	XGM2_loadDriver(TRUE);
	tocando = -1;
}

void som_toca(u16 id, u16 c)
{
	// prioridade por canal logico: -, geral, heroi, armas, inimigos, efeitos
	static const u8 P[8] = { 0, 12, 8, 7, 9, 8, 8, 8 };
	if (id >= N_EFEITOS) return;
	c &= 7;
	const u16 ocup = XGM2_isPlayingPCM(SOUND_PCM_CH2_MSK | SOUND_PCM_CH3_MSK);
	u16 k = onde[c];
	if (ocup & (SOUND_PCM_CH2_MSK << k)) {
		// o mesmo canal logico corta o proprio som, como no original; se for de outro, procura lugar
		const u16 meu = prio[k] >> 4 == c;
		if (!meu) {
			if (!(ocup & (SOUND_PCM_CH2_MSK << (k ^ 1)))) k ^= 1;
			else if ((prio[k] & 15) > (prio[k ^ 1] & 15)) k ^= 1;
			if ((ocup & (SOUND_PCM_CH2_MSK << k)) && (prio[k] & 15) > P[c]) return;
		}
	}
	onde[c] = k; prio[k] = c << 4 | P[c];
	XGM2_playPCMEx(som_efeitos[id].d, som_efeitos[id].n, k ? SOUND_PCM_CH3 : SOUND_PCM_CH2, 15, FALSE, FALSE);
}

void mus_toca(u16 id, u16 laco)
{
	if (id >= N_MUSICAS) { mus_para(); return; }
	if (laco && tocando == (s16)id) return;
	XGM2_setLoopNumber(laco ? -1 : 0);
	XGM2_play(som_musicas[id]);
	tocando = id;
}

void mus_para(void)
{
	if (tocando >= 0) XGM2_stop();
	tocando = -1;
}
