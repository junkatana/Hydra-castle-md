// Hydra Castle Labyrinth - Mega Drive: laco do jogo, salas, HUD, menus e gravacao. GPLv2.
// Baseado em game.c, inventory.c, titlescreen.c e options.c (https://github.com/ptitSeb/hydracastlelabyrinth).
#include "game.h"
#include "hero.h"
#include "text.h"
#include "stagedata.h"

enum { MUS_MAIN01, MUS_MAIN02, MUS_MAIN03, MUS_MAIN04, MUS_MAIN05, MUS_MAIN06, MUS_BOSS, MUS_LASTBOSS, MUS_NAZO, MUS_GAMEOVER, MUS_START, MUS_ALLCLEAR, MUS_ENDING, MUS_CLEAR, MUS_INIT };
static const signed char musica[9] = {MUS_MAIN01, MUS_MAIN02, MUS_MAIN02, MUS_MAIN05, MUS_MAIN03, MUS_MAIN05, MUS_MAIN02, MUS_MAIN04, MUS_MAIN06};
enum { SAVE_PONTO = 0, SAVE_AUTO = 200, SAVE_CONFIG = 400 };

static char forceGameExit;
static int drawhp;
static char autoSave = 1;

unsigned char collisionTiles[17][16];
PHL_Music bgmMusic, bgmSecret = MUS_NAZO, bgmGameover = MUS_GAMEOVER;
Object* objects[MAX_OBJECTS];
Effect* effects[MAX_EFFECTS];
Weapon* weapons[MAX_WEAPONS];
Enemy* enemies[MAX_ENEMIES];
Platform* platforms[MAX_PLATFORMS];

int secretTimer;
unsigned long playTime;
Door* lastDoor;
int quakeTimer, bellFlag, bossFlag, bossDefeatedFlag, roomSecret;
char roomDarkness;
int itemGotX, itemGotY;
unsigned char hasWeapon[5], hasItem[28], hasKey[8];
unsigned char flags[60];

static fix cutInTimer = 240;
int level = 0, screenX = 5, screenY = 2;

static int options(int only);
static void inventory();
static void drawHud();
static void freeArrays();
static void telaDungeon(int msg);
void gameDraw(char doDrawHud);
static int invSaida;
extern unsigned short pad_novo;
static void volta();
static int getTileType(int valx, int valy);

void PHL_PlayMusic(PHL_Music m) { mus_toca(m, m <= MUS_LASTBOSS); }
void PHL_StopMusic() { mus_para(); }

// tile do primeiro plano que mudou: 0 = bloco quebrado, 3 = escada
void trocaTile(int x, int y, int) { vid_troca(x, y); }

// ---------------------------------------------------------------- quadros
// A logica anda a 60 passos por segundo; quando um quadro atrasa, os passos seguintes rodam sem desenhar.
static int deve;

static void camera()
{
	int c = ((int)heroy * 19) >> 8;
	if (c < 0) c = 0;
	if (c > 16) c = 16;
	vid_cam = c;
}

static void quadro()		// fim de um passo com desenho
{
	if (vid_pula) return;
	vid_fim();
	deve += vid_quadros - 1;
	if (vid_custo < 250) deve = 0;		// cabe em um quadro: perdoa o atraso em vez de ficar a 30 para sempre
	if (deve > 3) deve = 3;
}

static void quadroCheio(int hud)	// desenha o jogo parado (caixas de texto)
{
	vid_pula = 0;
	camera();
	vid_anima();
	gameDraw(hud);
}

static int corteAltura(fix t) { int h = ((int)t * 120) >> 8; return h < 0 ? 0 : h; }

static void andaBarra()
{
	if (drawhp > (int)herohp) drawhp--;
	if (drawhp < (int)herohp) drawhp++;
}

void gameSetup()
{	
	//Reset Flags
	{
		quakeTimer = 0;
		secretTimer = 0;
		roomDarkness = 0;
		
		bellFlag = 0;
		bossFlag = 0;
		bossDefeatedFlag = 0;
		
		int i;
		for (i = 0; i < 60; i++) {
			flags[i] = 0;
		}
	}
	
	//Save Data
	{
		playTime = 0;
		
		//Inventory	
		int i;
		for (i = 0; i < 5; i++) {
			hasWeapon[i] = 0;
		}
		
		for (i = 0; i < 28; i++) {
			hasItem[i] = 0;
		}
		
		for (i = 0; i< 8; i++) {
			hasKey[i] = 0;
		}
	}
		
	//Room Data
	{
		roomSecret = 0;
		level = 0;
		screenX = 5;
		screenY = 2;
	}
	
	//Hero Setup
	{
		heroSetup();
		drawhp = herohp;
	}	
	
	//Reset object arrays
	freeArrays();
	
	//Setup screen transition
	cutInTimer = 240;
}

int gameStep()
{	
	//Manage Timers
	{
		playTime += 1;
		
		secretCountdown();
			
		if (quakeTimer > 0) {
			quakeTimer -= 1;
		}
		
		if (cutInTimer > 0) {
			cutInTimer -= 5;
			
			//Play music when the transition ends
			vid_corte(corteAltura(cutInTimer));
			if (cutInTimer <= 0 && bossDefeatedFlag == 0 && bossFlag == 0) {
				PHL_PlayMusic(bgmMusic);
			}
		}
	}
	
	//Hero step
	{
		//End game if hero died
		if (heroStep() == 1) {		
			return 0;
		}
	}
	
	//Menu button presses
	{
		if (getHeroState() <= 5 && cutInTimer <= 0) {
			if (btnSelect.pressed == 1)
			{
				int optionsResult = options(0);
				
				//Reset Game
				if (optionsResult == 1) {
					return 0;
				}
				volta();
			}else if (btnStart.pressed == 1) {	
				inventory();
				if (invSaida) return 0;
			}
		}
	}
	
	//Objects steps (varredura por ponteiro: a maior parte das casas esta vazia)
	for (Platform** p = platforms; p != platforms + MAX_PLATFORMS; p++) if (*p) platformStep(*p);
	for (Object** p = objects; p != objects + MAX_OBJECTS; p++) if (*p) (*p)->objectStep((*p)->data.p);
	for (Weapon** p = weapons; p != weapons + MAX_WEAPONS; p++) if (*p) weaponStep(*p);
	for (Effect** p = effects; p != effects + MAX_EFFECTS; p++) if (*p) effectStep(*p);
	for (Enemy** p = enemies; p != enemies + MAX_ENEMIES; p++) if (*p) (*p)->enemyStep((*p)->data.p);

	andaBarra();
	
	if (forceGameExit == 1) {
		forceGameExit = 0;
		return 0;
	}
	
	return -1;
}

void gameDraw(char doDrawHud)
{
	if (vid_pula) {				// sem desenho: so o que mexe em estado (animacao, piscar)
		for (Object** p = objects; p != objects + MAX_OBJECTS; p++) if (*p) (*p)->objectDraw((*p)->data.p);
		for (Enemy** p = enemies; p != enemies + MAX_ENEMIES; p++) if (*p) (*p)->enemyDraw((*p)->data.p);
		heroDraw();
		return;
	}
	for (Platform** p = platforms; p != platforms + MAX_PLATFORMS; p++) if (*p) platformDraw(*p);
	for (Object** p = objects; p != objects + MAX_OBJECTS; p++) if (*p) (*p)->objectDraw((*p)->data.p);
	for (Weapon** p = weapons; p != weapons + MAX_WEAPONS; p++) if (*p) weaponDraw(*p);

	//Draw effects under
	Effect* cima[MAX_EFFECTS + 1];
	Effect** c = cima;
	for (Effect** p = effects; p != effects + MAX_EFFECTS; p++)
		if (*p) { if ((*p)->depth == 1) *c++ = *p; else effectDraw(*p); }

	for (Enemy** p = enemies; p != enemies + MAX_ENEMIES; p++) if (*p) (*p)->enemyDraw((*p)->data.p);

	//Not Death, draw death later
	if (getHeroState() != 8) heroDraw();

	//Draw effects over
	for (Effect** p = cima; p != c; p++) effectDraw(*p);

	//Draw Darkness
	if (roomDarkness == 1) vid_escuro((int)herox >> 1, ((int)heroy + 20) >> 1, hasItem[18]);
	
	//Draw death over darkness
	if (getHeroState() == 8) {
		desenhoAlto = 0x8000;
		heroDraw();
		desenhoAlto = 0;
	}
	
	if (doDrawHud == 1 && cutInTimer <= 0) drawHud();
}

static void drawHud()
{
	int arma = 0;
	if (heroWeapon >= 0 && hasWeapon[heroWeapon]) arma = heroWeapon + 1;
	vid_hud((int)heroy <= 100, drawhp, (int)maxhp, getHeroPoisoned() > 0, heroAmmo, arma);
}

static int aperta() { return btnFaceDown.pressed || btnFaceRight.pressed || btnFaceLeft.pressed || btnStart.pressed; }

void getItem(int itemNum)
{
	setHeroState(6);
	setHeroImageIndex(0);
	int fase = 0, caixa = 0;
	for (;;) {
		secretCountdown();
		if (fase == 0) {
			setHeroImageIndex(getHeroImageIndex() + 0.3);
			if (getHeroImageIndex() > 3) fase = 1;
		} else if (fase == 1) {
			PHL_ScanInput();
			if (aperta()) fase = 2;
		} else {
			setHeroImageIndex(getHeroImageIndex() + 0.3);
			if (getHeroImageIndex() >= 7) {
				setHeroState(0);
				setHeroImageIndex(0);
				break;
			}
		}
		quadroCheio(1);
		if (getHeroImageIndex() >= 3) {
			if (!caixa) {
				caixa = 1;
				cv_limpa(24, 4, 1);
				cv_ret(0, 0, 180, 32, C_BRANCO);
				cv_ret(1, 1, 178, 30, C_ESCURO);
				cv_ret(4, 4, 24, 24, C_BRANCO);
				cv_icone(6, 6, A_item_icone + ((itemGotY / 40) * 16 + itemGotX / 40) * 200, 20, 20);
				int n = MSG_ITEM + itemNum, x = 28, y = 4, duas = textLength(n) + textLength(MSG_ACHOU) + 2 > 17;
				if (duas) y = 0;
				x = drawCharacter(17, 2, x, y);
				x = drawText(n, x, y);
				x = drawCharacter(18, 2, x, y);
				if (duas) { x = 32; y = 12; }
				drawText(MSG_ACHOU, x, y);
				cv_caixa_envia();
			}
			cv_caixa_mostra(70, 96);
		}
		quadro();
	}
}

void saveScreen()
{
	PHL_PlaySound(sounds[sndPower02], CHN_SOUND);
	herohp = maxhp;
	setHeroHsp(0);
	quadroCheio(1);
	cv_limpa(24, 4, 1);
	cv_ret(0, 0, 180, 32, C_BRANCO);
	cv_ret(1, 1, 178, 30, C_AZUL);
	drawTextCentered(MSG_SALVANDO, 90, 4);
	cv_caixa_envia();
	for (int t = 60; t > 0; t--) {
		quadroCheio(1);
		cv_caixa_mostra(70, 96);
		quadro();
	}
	writeSave(SAVE_PONTO);
	sram_grava(SAVE_AUTO, 0, 0);
}

// ---------------------------------------------------------------- final
static char* num2(char* p, int v) { *p++ = '0' + v / 10; *p++ = '0' + v % 10; return p; }

void gameEnding()
{
	bgmMusic = MUS_ALLCLEAR;
	PHL_PlayMusic(bgmMusic);
	int n = 0;
	for (int i = 0; i < 5; i++) n += hasWeapon[i];
	for (int i = 0; i < 28; i++) n += hasItem[i];
	for (int i = 0; i < 8; i++) n += hasKey[i];
	n = n * 100 / 41;
	char tesouro[6], *p = tesouro, tempo[12];
	if (n >= 100) { *p++ = '1'; n -= 100; p = num2(p, n); }
	else if (n >= 10) p = num2(p, n);
	else *p++ = '0' + n;
	*p++ = '%'; *p = 0;
	unsigned long s = playTime / 60;
	unsigned long h = s / 3600;
	if (h > 99) h = 99;
	p = num2(tempo, h); *p++ = ':'; p = num2(p, (s / 60) % 60); *p++ = ':'; p = num2(p, s % 60); *p = 0;

	vid_hud_some();
	int trans = 0;
	for (int t = 1; trans < 250; t++) {
		if (t >= 500) trans += 8;
		for (int i = 0; i < MAX_EFFECTS; i++) if (effects[i] != NULL) effectStep(effects[i]);
		quadroCheio(0);
		int c = vid_cam * 2;
		PHL_DrawTextBoldCentered("--- ALL CLEAR! ---", 320, 48 + c, YELLOW);
		PHL_DrawTextBoldCentered("TIME", 320, 112 + c, YELLOW);
		PHL_DrawTextBoldCentered(tempo, 320, 128 + c, WHITE);
		PHL_DrawTextBoldCentered("TREASURE", 320, 176 + c, YELLOW);
		PHL_DrawTextBoldCentered(tesouro, 320, 192 + c, WHITE);
		if (trans) vid_corte(corteAltura(trans));
		quadro();
	}

	// creditos: texto no plano A, que tem 256 linhas e vai sendo reescrito enquanto sobe
	static const struct { short y; unsigned char cor; const char* s; } L[] = {
		{480, YELLOW, "- STAFF -"}, {560, YELLOW, "SPRITES"}, {576, WHITE, "BUSTER"}, {640, YELLOW, "PROGRAM"}, {656, WHITE, "BUSTER"},
		{720, YELLOW, "MUSIC"}, {736, WHITE, "MATAJUUROU"}, {800, YELLOW, "TEST PLAYER"}, {816, WHITE, "ZAC"},
		{912, YELLOW, "- SPECIAL THANKS -"}, {992, YELLOW, "QUADRUPLE D"}, {1008, WHITE, "SANDMAN"}, {1072, YELLOW, "KBGM"},
		{1088, WHITE, "KR.SHIN"}, {1152, YELLOW, "KBGMPLAYER"}, {1168, WHITE, "NARUTO"}, {1232, YELLOW, "SOUND EFFECT"},
		{1248, WHITE, "OSABISHIYUUKI"}, {1312, YELLOW, "EDGE"}, {1328, WHITE, "TAKABO"},
		{1440, YELLOW, "3DS PORT"}, {1456, WHITE, "ANONYMOUS"}, {1520, YELLOW, "SDL PORT"}, {1536, WHITE, "PTITSEB"},
		{1916, YELLOW, "THE END"}};
	PHL_StopMusic();
	bgmMusic = MUS_ENDING;
	PHL_PlayMusic(bgmMusic);
	tela_abre();
	vid_acende();
	int prox = 0, limpa = 28;
	fix img = 0;
	for (int t = 1; t < 2220; t++) {
		int v = t > 1720 ? 1720 : t;		// em pixels do jogo (2 por pixel de tela)
		img += 0.1;
		if (img >= 2) img -= 2;
		int topo = (v >> 1) >> 3;			// primeira linha de tiles visivel
		if (topo + 29 > limpa) { tela_apaga(0, limpa, 40, 1); limpa++; }
		while (prox < (int)(sizeof L / sizeof *L) && (L[prox].y >> 4) < limpa) {
			int k = 0; while (L[prox].s[k]) k++;
			tela_texto(L[prox].s, 20 - k / 2, L[prox].y >> 4, L[prox].cor);
			prox++;
		}
		tela_rola(v >> 1);
		vid_cam = 0;
		PHL_DrawSurfacePart(300, 1944 - v, (int)img * 40, 280, 40, 80, images[imgHero]);
		vid_fim();
	}
	PHL_StopMusic();
	forceGameExit = 1;
	vid_apaga();
}

// ---------------------------------------------------------------- salas
static void telaDungeon(int msg)
{
	tela_abre();
	cv_limpa(40, 2, 0);
	drawTextCentered(msg, 160, 0);
	tela_cv(0, 12);
	vid_acende();
	for (int t = 125; t > 0; t--) vid_fim();
}

void enterDoor()
{	
	//Is not leaving boss room prematurely
	bossFlag = 0;

	level = lastDoor->warplevel;
	
	screenX = lastDoor->warpcoords % 12;
	screenY = lastDoor->warpcoords / 12;
	
	herox = lastDoor->warpx;
	heroy = lastDoor->warpy;

	PHL_StopMusic();

	if (level != 0) {
		bgmMusic = MUS_START;
		PHL_PlayMusic(bgmMusic);
		
		telaDungeon(MSG_DUNGEON + level - 1);
		
		PHL_StopMusic();
		}
	
	
	bgmMusic = musica[level];
	
	changeScreen(0, 0);
	
	PHL_PlayMusic(bgmMusic);
}

void loadScreen()
{
	if (bossFlag == 1) {		//Stop music if you leave a boss room early
		PHL_StopMusic();
		bgmMusic = musica[level];
		PHL_PlayMusic(bgmMusic);
	}
	bossDefeatedFlag = bossFlag = 0;
	roomDarkness = 0;
	vid_apaga();
	if (autoSave == 1) writeSave(SAVE_AUTO);

	const unsigned char* o = vid_sala(stage[level][screenY * 12 + screenX]);
	for (int i = 0; i < (int)sizeof collisionTiles; i++) ((unsigned char*)collisionTiles)[i] = 0;
	const unsigned char* f = vid_sala_fore;
	for (int yy = 0; yy < 12; yy++) {
		for (int xx = 0; xx < 16; xx++) {
			int valx = *f & 15, valy = *f >> 4;
			f++;
			collisionTiles[xx][yy] = getTileType(valx, valy);
			if (valy == 11 && valx <= 2) createDestroyable(xx * 40, yy * 40, valx == 2);	//Breakable blocks
		}
	}
	for (int n = vid_sala_nobj; n; n--, o += 16) {
			int type = o[0];
			
			if (type <= 10)
			{			
				if (type == 0 || type == 9) { //Blue/Red Slime
					createSlime(o[1] * 20, o[2] * 20, o[3], o[4]);
				}
				else if (type == 1) { //Bat (grey/red)
					createBat(o[1] * 20, o[2] * 20, o[3]);
				}
				else if (type == 2) { //Slug
					createSlug(o[1] * 20, o[2] * 20, o[3]);
				}
				else if (type == 3) { //Knight
					createKnight(o[1] * 20, o[2] * 20, o[3]);
				}
				else if (type == 4) { //Rhyno head
					createHead(0, o[1] * 20, o[2] * 20, o[3], o[4], o[5]);
				}
				else if (type == 5) { //Dragon head
					createHead(2, o[1] * 20, o[2] * 20, o[3], o[4], o[5]);
				}
				else if (type == 6) { //Goblin/medusa head
					createHead(1, o[1] * 20, o[2] * 20, o[3], o[4], o[5]);
				}
				else if (type == 7) { //Demon head
					createHead(3, o[1] * 20, o[2] * 20, o[3], o[4], o[5]);
				}
				else if (type == 10) { //Fireball head
					createHead(4, o[1] * 20, o[2] * 20, 1, o[3], o[4]);
				}
			}
			
			else if (type <= 20)
			{
				if (type == 11) { //Poison Gas
					createGas(o[1] * 20, o[2] * 20, o[3]);
				}
				else if (type == 12) { //Flying skull
					createSkull(o[1] * 20, o[2] * 20);
				}
				else if (type == 13) { //Fish
					createFish(o[1] * 20, o[2] * 20, o[3]);
				}
				else if (type == 14) { //Water Jumper
					createWaterJumper(o[1] * 20, o[2] * 20, o[3], o[4], o[5]);
				}
				else if (type == 15) { //Podoboo
					createPodoboo(o[1] * 20, o[2] * 20, o[3], o[4]);
				}
				else if (type == 16) { //Thwomp
					createThwomp(o[1] * 20, o[2] * 20, o[3], o[4], o[5], o[6]);
				}
				else if (type == 17) { //Skeleton
					createSkeleton(o[1] * 20, o[2] * 20, o[3]);
				}
				else if (type == 18) { //Ghoul
					createGhoul(o[1]*20, o[2]*20, o[3]);
				}
				else if (type == 19) { //Seal
					createSeal(o[1]*20, o[2]*20);
				}
				else if (type == 20) { //Jellyfish
					createJellyfish(o[1]*20, o[2]*20);
				}
			}
			
			else if (type <= 30)
			{
				if (type == 21) { //Wizard
					createWizard(o[1]*20, o[2]*20);
				}
				else if (type == 22) { //Pendulum
					createPendulum(o[1]*20, o[2]*20, o[3]);
				}
				else if (type == 24) { //Bee
					createBee(o[1]*20, o[2]*20, o[3]);
				}
				else if (type == 25) { //Air Jar
					//createJar(o[1]*20, o[2]*20, o[3], o[4]);
					createHead(5, o[1] * 20, o[2] * 20, 0, o[3], o[4]);
				}
				else if (type == 26) { //Boar
					createBoar(o[1]*20, o[2]*20);
				}
				else if (type == 27) { //Fire Wheel
					createFirewheel(o[1]*20, o[2]*20, o[3]);
				}
				else if (type == 28) { //Rock Golem
					createGolem(o[1]*20, o[2]*20, o[3]);
				}
				else if (type == 29) { //Poison Knight
					createPoisonknight(o[1]*20, o[2]*20);
				}
				else if (type == 30) { //Electricity doggy
					createDog(o[1]*20, o[2]*20);
				}
			}
			
			else if (type < 40)
			{
				if (type == 31) {
					createBoomknight(o[1]*20, o[2]*20);
				}
				else if (type == 32) {
					createPumpkinenemy(o[1]*20, o[2]*20);
				}
			}
			
			else if (type < 50)
			{
				//Bosses
				if (type == 40) {
					createDodo(o[1] * 20, o[2] * 20, o[3]);
				}
				else if (type == 41) {
					createBatboss(o[1] * 20, o[2] * 20);
				}
				else if (type == 42) {
					createCrab(o[1] * 20, o[2] * 20);
				}
				else if (type == 43) {
					createGyra(o[1] * 20, o[2] * 20);
				}
				else if (type == 44) {
					createLolidra(o[1] * 20, o[2] * 20);
				}
				else if (type == 45) {
					createDevil(o[1] * 20, o[2] * 20);
				}
				else if (type == 46) {
					createGarm(o[1] * 20, o[2] * 20);
				}
				else if (type == 47) {
					createHydra(o[1] * 20);
				}
			}
			
			else if (type <= 60)
			{
				//Objects
				if (type == 50) { //Moving platforms
					createPlatform(0, o[1] * 20, o[2] * 20, o[3] * 20, o[4] * 20, o[5], o[6]);
				}
				else if (type == 51) { //Loose block
					createPlatform(1, o[1] * 20, o[2] * 20, 0, 0, 0, o[3]);
				}
				else if (type == 52) { //Locked Block
					createLockBlock(o[1] * 20, o[2] * 20, o[3]);
				}
				else if (type == 53) { //Gate
					createGate(o[1]*20, o[2]*20, o[3]);
				}
				else if (type == 54) { //Statue
					createStatue(o[1]*20, o[2]*20, o[3]);
				}
				else if (type == 55) { //Megaman block
					createPlatform(2, o[1] * 20, o[2] * 20, o[3], o[4], 0, 0);
				}
				else if (type == 56) { //Electric gate
					createShockgate(o[1] * 20, o[2] * 20, o[3]);
				}
				else if (type == 57) { //Hydra platform
					createPlatform(3, o[1] * 20, o[2] * 20, 0, 0, 0, 0);
				}
			}
			
			else if (type < 70)
			{
				
			}
			
			else/* if (type <= 80)*/
			{
				if (type == 70) { //Breakable Block
					createDestroyable(o[1] * 20, o[2] * 20, 1);
				}
				else if (type == 71) { //Secret Trigger
					createSecretTrigger(o[1], o[2], o[3]);
				}
				else if (type == 73) { //Chests
					createChest(o[1] * 20, o[2] * 20, o[3], o[4]);
				}
				else if (type == 74) { //Save Points
					createSavePoint(o[1] * 20, o[2] * 20, o[3]);
				}
				else if (type == 75) { //door
					createDoor(o[1] * 20, o[2] * 20, o[3], o[4], o[5] * 20, o[6] * 20, o[7]);
				}
				else if (type == 76) { //Light Switch
					createSwitch(o[1] * 20, o[2] * 20, o[3]);
				}
				else if (type == 77) { //Floor Button
					createFloorPad(o[1]*20, o[2]*20, o[3]);
				}
				else if (type == 78) {
					roomDarkness = 1;				
				}
				else if (type == 79) { //Ladder Spawner
					createLadder(o[1] * 20, o[2] * 20, o[3]);
				}
				else if (type == 80) { //Generator
					createGenerator(o[1] * 20, o[2] * 20, o[3]);
				}
				else if (type == 81) { //Crown
					createCrown(o[1] * 20, o[2] * 20);
				}
			}
	}
	vid_esc = roomDarkness;
	deve = 0;
	for (int t = 8; t; t--) vid_espera();	// a tela preta curta do original
	vid_pula = 0;
	vid_acende();
}

void changeScreen(int dx, int dy)
{
	roomSecret = 0;
	freeArrays();
	screenX += dx;
	screenY += dy;
	loadScreen();
}

static int getTileType(int valx, int valy) {
	int result = 0;

	if (valy == 11 && valx == 8) {
		result = 3; //Ladder Top
	}else
	if (valy == 1 && valx == 1) {
		result = 5; //Lava
	}else
	if (valy > 7) {
		result = 1; //Solid
	}else
	//specifics
	if (valy == 0 && (valx == 3 || valx == 5)) {
		result = 2; //Ladders
	}else	
	if (valy == 1 && valx == 5) {
		result = 4; //Water
	}else
	if (valx == 0 && (valy == 1 || valy == 2)) {
		result = 6; //Spikes
	}else
	if (valy == 11 && (valx == 0 || valx == 1 || valx == 2)) {
		result = 1; //Breakable solid block
	}
	
	if (level == 4 && valy == 3 && (valx == 0 || valx == 1 || valx == 2)) {
		result = 6; //Spikes
	}

	return result;
}

static void freeArrays()
{
	int i;
	for (i = 0; i < MAX_EFFECTS; i++) {
		effectDestroy(i);
	}
	
	for (i = 0; i < MAX_OBJECTS; i++) {
		objectDestroy(i);
	}
	
	for (i = 0; i < MAX_ENEMIES; i++) {
		enemyDestroy(i);
	}
	
	for (i = 0; i < MAX_WEAPONS; i++) {
		weaponDestroy(i);
	}
	
	for (i = 0; i < MAX_PLATFORMS; i++) {
		platformDestroy(i);
	}
}

void playSecret()
{
	PHL_StopMusic();	
	secretTimer = 210;
}

void secretCountdown()
{
	if (secretTimer > 0) {
		secretTimer -= 1;
		if (secretTimer <= 0) {
			PHL_StopMusic();
			if (bossFlag == 0 && bossDefeatedFlag == 0) {
				PHL_PlayMusic(bgmMusic);
			}
		}else if (secretTimer == 180) {
			PHL_PlayMusic(bgmSecret);
		}
	}
}

int getDrawHP()
{
	return drawhp;
}

void setDrawHP(int val)
{
	drawhp = val;
}

int getLevel()
{
	return level;
}

void setBossRoom()
{	
	bossFlag = 1;
	PHL_StopMusic();
	secretTimer = 0;
	
	if (level != 8) {
		bgmMusic = MUS_BOSS;
	}else{
		bgmMusic = MUS_LASTBOSS;
	}
	PHL_PlayMusic(bgmMusic);
}

void setAutoSave(char val)
{
	autoSave = val;
}

char getAutoSave()
{
	return autoSave;
}

// ---------------------------------------------------------------- gravacao (SRAM)
struct Gravacao {
	unsigned char hp, maxhp, ammo, maxammo, arma, nivel, tela, dir;
	short x, y;
	unsigned long tempo;
	unsigned char flags[60], armas[5], itens[28], chaves[8];
};

static void copia(unsigned char* d, const unsigned char* s, int n) { while (n--) *d++ = *s++; }

void writeSave(int slot)
{
	Gravacao g;
	g.hp = (int)herohp; g.maxhp = (int)maxhp; g.ammo = heroAmmo; g.maxammo = maxAmmo;
	g.arma = heroWeapon < 0 ? 0 : heroWeapon;
	g.nivel = level; g.tela = screenX + screenY * 12; g.dir = getHeroDirection() == 1 ? 0 : 1;
	g.x = (int)herox; g.y = (int)heroy; g.tempo = playTime;
	copia(g.flags, flags, 60); copia(g.armas, hasWeapon, 5); copia(g.itens, hasItem, 28); copia(g.chaves, hasKey, 8);
	sram_grava(slot, (const unsigned char*)&g, sizeof g);
}

int loadSave(int slot)
{
	Gravacao g;
	if (!sram_le(slot, (unsigned char*)&g, sizeof g)) return 0;
	herohp = g.hp; drawhp = g.hp; maxhp = g.maxhp; heroAmmo = g.ammo; maxAmmo = g.maxammo;
	copia(flags, g.flags, 60); copia(hasWeapon, g.armas, 5); copia(hasItem, g.itens, 28); copia(hasKey, g.chaves, 8);
	heroWeapon = hasWeapon[g.arma] ? g.arma : -1;
	level = g.nivel; screenX = g.tela % 12; screenY = g.tela / 12;
	setHeroDirection(g.dir ? -1 : 1);
	herox = g.x; heroy = g.y; playTime = g.tempo;
	return 1;
}

// ---------------------------------------------------------------- inventario
static const unsigned char ORDEM[28] = {13, 17, 16, 15, 8, 10, 9, 18, 4, 6, 5, 7, 3, 11, 14, 12, 1, 2, 22, 26, 27, 21, 25, 28, 23, 20, 19, 24};
static int cursorX, cursorY;
#define T_INV TELA_LIVRE
#define T_CUR (T_INV + 432)

static void casa(int col, int lin, int cel) { tela_mapa(0, col, lin, 3, 3, T_INV + cel * 9, 2 + A_inv_itens_pal[cel]); }

static void volta()		// de uma tela cheia para a sala
{
	vid_recarrega();
	vid_esc = roomDarkness;
	camera();
	deve = 0;
	gameDraw(1);
	vid_acende();
}

static void invTexto()
{
	int i = cursorX + cursorY * 7;
	cv_limpa(38, 3, 0);
	cv_ret(0, 0, 304, 24, C_BRANCO);
	cv_ret(1, 1, 302, 22, C_AZUL);
	if (hasItem[i]) {
		int x = drawText(MSG_ITEM + 5 + i, 5, 4);
		x = drawCharacter(6, 0, x, 4);
		drawText(MSG_DESC + i, x, 4);
	}
	tela_cv(1, 25);
}

static void invAbre()
{
	tela_abre();
	tela_paleta(2, A_inv_pal);
	tela_paleta(3, A_inv_pal + 32);
	tela_tiles(A_inv_itens, 432, T_INV);
	tela_tiles(A_inv_cursor, 9, T_CUR);
	tela_texto("SUB WEAPON", 1, 1, YELLOW);
	tela_texto("ITEM", 1, 6, YELLOW);
	tela_texto("KEY", 1, 20, YELLOW);
	tela_texto("A: MENU", 31, 1, WHITE);
	for (int i = 0; i < 5; i++) casa(1 + i * 3, 2, hasWeapon[i] ? i + 1 : 0);
	for (int i = 0; i < 28; i++) {
		if (i == 14) vid_espera();
		casa(1 + (i % 7) * 3, 7 + (i / 7) * 3, hasItem[i] ? ORDEM[i] + 6 : 0);
	}
	vid_espera();
	for (int i = 0; i < 8; i++) casa(1 + i * 3, 21, hasKey[i] ? 35 + i : 0);
	invTexto();
	vid_acende();
}


static void inventory()
{
	invSaida = 0;
	PHL_PlaySound(sounds[sndPi04], CHN_SOUND);
	invAbre();
	for (;;) {
		tela_sprite(8 + cursorX * 24, 56 + cursorY * 24, 10, T_CUR, 1);
		vid_fim();
		PHL_ScanInput();
		secretCountdown();
		int dx = btnRight.pressed - btnLeft.pressed, dy = btnDown.pressed - btnUp.pressed;
		if (dx || dy) {
			cursorX = (cursorX + dx + 7) % 7;
			cursorY = (cursorY + dy + 4) & 3;
			PHL_PlaySound(sounds[sndPi01], CHN_SOUND);
			invTexto();
		}
		if (btnStart.pressed || btnFaceLeft.pressed || btnFaceDown.pressed) break;
		if (pad_novo & 0x840) {		// A ou MODE
			if (options(0) == 1) { invSaida = 1; return; }
			break;
		}
	}
	volta();
}

// ---------------------------------------------------------------- menu e opcoes
static void gravaConfig()
{
	unsigned char c[2] = {(unsigned char)getLanguage(), (unsigned char)autoSave};
	sram_grava(SAVE_CONFIG, c, 2);
}

// 0 = continua, 1 = reinicia
static int options(int only)
{
	int page = only, cur = 0, muda = 1, res = -1;
	tela_abre();
	vid_acende();
	while (res < 0) {
		int n = 3;
		if (muda) {
			tela_apaga(8, 8, 24, 11);
			if (page == 0) {
				tela_texto("CONTINUE", 16, 8, YELLOW);
				tela_texto("RESET", 17, 10, YELLOW);
				tela_texto("OPTIONS", 16, 12, YELLOW);
				tela_texto("<", 14, 8 + cur * 2, RED);
				tela_texto(">", 25, 8 + cur * 2, RED);
			} else {
				tela_texto("LANGUAGE", 13, 8, YELLOW);
				tela_texto(getLanguage() == ENGLISH ? "EN" : "JP", 23, 8, YELLOW);
				tela_texto("AUTO SAVE", 13, 10, YELLOW);
				tela_texto(autoSave ? "ON" : "OFF", 23, 10, YELLOW);
				tela_texto("BACK", 13, 12, YELLOW);
				tela_texto(">", 11, 8 + cur * 2, RED);
			}
			muda = 0;
		}
		vid_fim();
		PHL_ScanInput();
		secretCountdown();
		int d = btnDown.pressed - btnUp.pressed;
		if (d) { cur = (cur + d + n) % n; PHL_PlaySound(sounds[sndPi01], 1); muda = 1; }
		int ok = btnAccept.pressed || btnStart.pressed || btnFaceRight.pressed, nao = btnDecline.pressed || btnSelect.pressed;
		if (page == 0) {
			if (ok) {
				PHL_PlaySound(sounds[sndOk], 1);
				if (cur == 1) PHL_StopMusic();
				if (cur == 2) { page = 1; cur = 0; muda = 1; }
				else res = cur;
			} else if (nao) { res = 0; PHL_PlaySound(sounds[sndOk], 1); }
		} else if (ok && cur < 2) {
			if (cur == 0) setLanguage(getLanguage() == ENGLISH ? JAPANESE : ENGLISH);
			else autoSave = !autoSave;
			PHL_PlaySound(sounds[sndOk], 1);
			muda = 1;
		} else if (ok || nao) {
			gravaConfig();
			PHL_PlaySound(sounds[sndOk], 1);
			if (only) res = 0;
			page = 0; cur = 2; muda = 1;
		}
	}
	return res;
}

// ---------------------------------------------------------------- titulo
// 0 = novo jogo, 1 = carrega, 2 = opcoes, 3 = retoma a gravacao automatica
static int titleScreen()
{
	Gravacao g;
	int temAuto = sram_le(SAVE_AUTO, (unsigned char*)&g, sizeof g), temPonto = sram_le(SAVE_PONTO, (unsigned char*)&g, sizeof g);
	int n = temAuto ? 4 : 3, cur = temAuto ? 3 : temPonto ? 1 : 0;
	tela_abre();
	tela_paleta(2, A_tit_pal);
	tela_tiles(A_tit_img, 19 * 11, T_INV);
	tela_tiles(A_tit_cursor, 24, T_CUR);
	tela_mapa(1, 10, 3, 19, 11, T_INV, 2);
	tela_centro(1, -4, -4);
	tela_texto("NEW GAME", 16, 16, YELLOW);
	tela_texto("LOAD GAME", 16, 18, YELLOW);
	tela_texto("OPTIONS", 16, 20, YELLOW);
	if (temAuto) tela_texto("RESUME", 17, 22, YELLOW);
	tela_texto("(C) 2011 E.HASHIMOTO", 10, 25, WHITE);
	tela_texto("GPL2 PTITSEB", 14, 27, WHITE);
	vid_acende();
	for (;;) {
		for (int i = 0; i < 3; i++) tela_sprite(114 + i * 32, 124 + cur * 16, 13, T_CUR + i * 8, 2);
		vid_fim();
		rnd();
		PHL_ScanInput();
		int d = btnDown.pressed - btnUp.pressed;
		if (d) { cur = (cur + d + n) % n; PHL_PlaySound(sounds[sndPi01], 1); }
		if (btnAccept.pressed || btnStart.pressed || btnFaceRight.pressed) {
			if (cur == 1 && !temPonto) { PHL_PlaySound(sounds[sndNg], 1); continue; }
			PHL_PlaySound(sounds[sndOk], 1);
			return cur;
		}
	}
}

#ifdef TESTE
volatile unsigned short medidas[4];
extern "C" unsigned short vid_agora();
#ifdef PERFILD		// perfil so do desenho
extern "C" volatile unsigned short perfil_liga;
#define MEDIR(n) if (!vid_pula) { medidas[n] = vid_agora(); perfil_liga = n == 1; }
#else
#define MEDIR(n) if (!vid_pula) medidas[n] = vid_agora()
#endif
volatile int teste_vai, teste_vida, teste_mus, teste_som, teste_forte;	// tools/teste.py escreve aqui
static void heroSetup2() { fix x = herox, y = heroy; heroSetup(); herox = x; heroy = y; maxhp = herohp = drawhp = 128; hasItem[13] = 1; }
#else
#define MEDIR(n)
#endif

void game()
{
	unsigned char c[2];
	colisaoInit();
	if (sram_le(SAVE_CONFIG, c, 2)) { setLanguage(c[0] ? ENGLISH : JAPANESE); autoSave = c[1] != 0; }
	for (;;) {
		PHL_StopMusic();
		int r = titleScreen();
		if (r == 2) { options(1); continue; }
		gameSetup();
		if (r == 1) loadSave(SAVE_PONTO);
		if (r == 3) loadSave(SAVE_AUTO);
		bgmMusic = musica[level];
		loadScreen();
		for (;;) {
			vid_pula = deve > 0;
			if (deve > 0) { deve--; vid_le_controle(); }
			else vid_marca();
			PHL_ScanInput();
#ifdef TESTE
			if (teste_vai) { teste_vai = 0; heroSetup2(); changeScreen(0, 0); }
			if (teste_vida) herohp = drawhp = (int)maxhp;
#endif
#ifdef TESTE
			if (teste_mus) { PHL_StopMusic(); if (teste_mus > 0) PHL_PlayMusic(teste_mus - 1); teste_mus = 0; }
			if (teste_som) { som_toca(teste_som - 1, 1); teste_som = 0; }
#endif
			MEDIR(0);
			if (gameStep() != -1) break;
			MEDIR(1);
			camera();
			vid_anima();
			gameDraw(1);
			MEDIR(2);
			quadro();
		}
		vid_pula = 0;
		vid_esc = roomDarkness = 0;
		freeArrays();
		sram_grava(SAVE_AUTO, 0, 0);
	}
}

extern "C" void hydra_game(void) { game(); }
