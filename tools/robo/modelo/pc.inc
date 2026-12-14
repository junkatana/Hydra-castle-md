// Fim de game.cpp na copia para PC: o laco do jogo sem video, um passo por chamada.
extern "C" {
extern unsigned short pc_alea; extern int pc_fim, pc_tempo;
void pc_inicio(unsigned short semente)
{
	colisaoInit(); pc_fim = 0; vid_pula = 1;
	gameSetup(); pc_alea = semente; bgmMusic = musica[level]; loadScreen(); vid_pula = 1;
}
int pc_passo(int pad)
{
	pad_agora = pad; pc_tempo = 0;
	PHL_ScanInput();
	int r = gameStep();
	if (r != -1) pc_fim = 1;
	vid_pula = 1;
	gameDraw(1);
	return pc_fim;
}
extern int pc_drawhp() { return drawhp; }
void pc_sala(int L, int sx, int sy, int x, int y) { level = L; screenX = sx; screenY = sy; herox = x; heroy = y; changeScreen(0, 0); vid_pula = 1; }
}
