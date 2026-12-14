// Planner: searches for routes and fights in the copy of the game logic. The whole game state is the data area of libgame.so.
#include <stdlib.h>
#include <link.h>
#include <string.h>
#include <math.h>
#include <vector>
#include <queue>
#include <unordered_map>
#include <string>
#define malloc jogo_malloc
#define free jogo_free
#include "PHL.h"
#include "game.h"
#include "hero.h"
extern int level, screenX, screenY;
extern int state, canJump, onground, invincible, inWater, stun, poisoned, stoneState;
extern fix vsp;
extern "C" { extern int pc_coroa; int pc_passo(int); extern int pc_fim, pc_erro; void* pc_dummy(); extern unsigned short pc_alea; int pc_drawhp(); }
static char* base; static size_t tam;
static int acha(dl_phdr_info* i, size_t, void*)
{
	if (!i->dlpi_name || !strstr(i->dlpi_name, "libgame.so")) return 0;
	for (int k = 0; k < i->dlpi_phnum; k++) { auto& p = i->dlpi_phdr[k]; if (p.p_type == PT_LOAD && (p.p_flags & PF_W)) { base = (char*)i->dlpi_addr + p.p_vaddr; tam = p.p_memsz; } }
	return 1;
}
typedef std::vector<char> Est;
static inline void guarda(char* d) { memcpy(d, base, tam); }
static inline void volta_(const char* d) { memcpy(base, d, tam); }
enum { U = 1, D = 2, L_ = 4, R_ = 8, B1 = 0x10, B2 = 0x20, BA = 0x40 };
static unsigned long long sr = 88172645463325252ull;
static inline unsigned rr() { sr ^= sr << 13; sr ^= sr >> 7; sr ^= sr << 17; return sr >> 11; }
static inline int rn(int n) { return rr() % n; }

extern void hydraheadStep(Hydrahead*);
struct Ini { float x, y; int hp, tipo; void* d; bool vale; };
static int inis(Ini* v)
{
	int n = 0; bool cab = false;
	for (int i = 0; i < MAX_ENEMIES; i++) {
		Enemy* e = enemies[i]; if (!e) continue;
		void* p = e->data.p; Ini q = {0, 0, 1, e->type, p, true};
#define P(T, cx, cy) { T* t = (T*)p; q.x = t->x.v / 65536.f + cx; q.y = t->y.v / 65536.f + cy; }
#define H(T) q.hp = ((T*)p)->hp;
		switch (e->type) {
		case 0: case 9: P(Slime, 0, 28) H(Slime) break; case 1: P(Bat, 20, 16) break; case 2: P(Slug, 20, 24) break; case 3: P(Knight, 20, 24) H(Knight) break;
		case 12: P(Skull, 5, 5) break; case 13: P(Fish, 20, 20) break; case 14: P(WaterJumper, 20, 20) H(WaterJumper) break; case 15: P(Podoboo, 20, 20) H(Podoboo) break;
		case 16: P(Thwomp, 20, 20) H(Thwomp) break; case 17: P(Skeleton, 20, 20) H(Skeleton) break; case 18: P(Ghoul, 20, 24) H(Ghoul) break; case 19: P(Seal, 20, 20) H(Seal) break;
		case 20: P(Jellyfish, 20, 20) break; case 21: P(Wizard, 20, 20) break; case 24: P(Bee, 20, 20) break; case 26: P(Boar, 20, 24) H(Boar) break;
		case 27: P(Firewheel, 20, 20) H(Firewheel) break; case 28: P(Golem, 20, 20) H(Golem) break; case 29: P(Poisonknight, 20, 20) H(Poisonknight) break; case 30: P(Dog, 20, 20) H(Dog) break;
		case 31: P(Boomknight, 20, 20) H(Boomknight) break; case 32: P(Pumpkinenemy, 20, 24) H(Pumpkinenemy) break;
		case 4: case 5: case 6: case 7: case 10: case 25: { Head* h = (Head*)p; q.x = h->x + 20; q.y = h->y + 20; q.hp = h->hp; break; }
		case 40: P(Dodo, 0, 0) H(Dodo) break; case 41: P(Batboss, 0, 0) H(Batboss) break; case 42: P(Crab, 40, 60) H(Crab) break;
		case 43: { Gyra* g = (Gyra*)p; q.x = g->xrecord[128].v / 65536.f; q.y = g->yrecord[128].v / 65536.f; q.hp = g->hp; break; }
		case 44: P(Lolidra, 0, 0) H(Lolidra) break; case 45: P(Devil, 0, 0) H(Devil) break; case 46: P(Garm, 0, 70) H(Garm) break;
		case 47: { Hydra* h = (Hydra*)p; q.x = h->x.v / 65536.f; q.y = h->y.v / 65536.f + 50; q.hp = h->hp;
			if (!h->noheads) { q.vale = false; for (int k = 0; k < 4; k++) { int c = h->headid[k]; if (c < 0 || c >= MAX_ENEMIES || !enemies[c] || (void*)enemies[c]->enemyStep != (void*)hydraheadStep) continue; Hydrahead* z = (Hydrahead*)enemies[c]->data.p;
				if (z->state == 4 || z->hp <= 0) continue; v[n++] = {z->bodyposX[6].v / 65536.f, z->bodyposY[6].v / 65536.f, z->hp, 48, z, true}; } } break; }
		default: continue;
		}
		v[n++] = q;
	}
	return n;
}
static int quebras() { int n = 0; for (int i = 0; i < MAX_OBJECTS; i++) if (objects[i] && objects[i]->type == 3) n += 1 + ((Destroyable*)objects[i]->data.p)->hp; return n; }
static int estatuas() { int n = 0; for (int i = 0; i < MAX_OBJECTS; i++) { if (!objects[i]) continue; if (objects[i]->type == 54) n += ((Statue*)objects[i]->data.p)->hp; if (objects[i]->type == 53) n += !((Gate*)objects[i]->data.p)->open * 2; if (objects[i]->type == 77) n += !((FloorPad*)objects[i]->data.p)->pressed; if (objects[i]->type == 80) n += ((Generator*)objects[i]->data.p)->hp; } return n; }
static int somaFlags() { int n = 0; for (int i = 0; i < 60; i++) n += flags[i]; return n; }

static int soma_(int sem = 0) { Ini v[48]; int n = inis(v), s = 0; for (int i = 0; i < n; i++) if (!sem || v[i].tipo != 25) s += 1 + (v[i].hp > 0 ? v[i].hp : 0); return s; }
extern void ammoStep(Ammo*);
static int coisas(float* s) { int n = 0; for (int i = 0; i < MAX_OBJECTS; i++) if (objects[i] && (void*)objects[i]->objectStep == (void*)ammoStep) { Ammo* a = (Ammo*)objects[i]->data.p; if (s) { s[n * 3] = a->type; s[n * 3 + 1] = a->x.v >> 16; s[n * 3 + 2] = (a->y.v >> 16) + 26; } n++; } return n; }
struct Alvo { int tipo, a, b, c, d, e, f, g; };
static bool vale(const Alvo& t)
{
	int k = screenX + 12 * screenY;
	switch (t.tipo) {
	case 0: return level == t.a && k == t.b && abs((herox.v >> 16) - t.c) <= t.e && abs((heroy.v >> 16) - t.d) <= t.f && (!t.g || onground == 1 && state == 0);
	case 1: return level == t.a && k == t.b && (state == 0 || state == 3) && herohp > 0;
	case 2: return hasItem[t.a] == 1; case 3: return hasWeapon[t.a] == 1; case 4: return hasKey[t.a] == 1;
	case 5: return flags[t.a] == 1; case 6: return collisionTiles[t.a][t.b] == 0 && level == t.c && k == t.d;
	case 7: return roomSecret == 1; case 8: return level == t.a && state == 0; case 9: return bossDefeatedFlag == 1;
	case 10: { Ini v[48]; return inis(v) == 0; }
	case 11: { if (t.b && (level != t.c || k != t.b - 1)) return false; int n = 0; for (int i = 0; i < MAX_OBJECTS; i++) if (objects[i] && objects[i]->type == 77 && !((FloorPad*)objects[i]->data.p)->pressed) n++; return n <= t.a || roomSecret == 1; }
	case 12: return herohp >= maxhp;
	case 15: return pc_coroa != 0;
	case 14: return level == t.b && k == t.c && herohp.v / 65536 + heroAmmo * 2 > t.a;
	case 13: return level == t.b && k == t.c && soma_(t.d) < t.a;
	}
	return false;
}
struct Campo { const float* F; int J, A; };
static float h_(const Campo& c)
{
	int xx = herox.v >> 16, yy = (heroy.v >> 16) + 26; if (xx < 0) xx = 0; if (xx > 639) xx = 639; if (yy < 0) yy = 0; if (yy > 479) yy = 479;
	int X = screenX * 16 + xx / 40, Y = screenY * 12 + yy / 40, k = c.J, a = c.A;
	if (!onground && state != 3) { float v = vsp.v < 0 ? -vsp.v / 65536.f : 0; k = (int)(v * v / 24 + .5f); if (k > c.J) k = c.J; a = v > 0 ? (c.A < 3 ? c.A : 3) : 1; if (c.J > 2 && canJump) { k = k + 2 > c.J ? c.J : k + 2; a = c.A; } }
	int S = (c.J + 1) * (c.A + 1); float m = c.F[(Y * 192 + X) * S + k * (c.A + 1) + a];
	if (m < 1e6f) return m + fabsf((xx % 40) - 20) * .1f;
	for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) { int y = Y + j, x = X + i; if (y < 0 || x < 0 || y > 95 || x > 191) continue; float v = c.F[(y * 192 + x) * S + k * (c.A + 1) + a] + 40; if (v < m) m = v; }
	return m;
}
typedef std::vector<unsigned char> Ac;
static Ac rep(std::initializer_list<std::pair<int, int>> l) { Ac r; for (auto& p : l) for (int i = 0; i < p.second; i++) r.push_back(p.first); return r; }
static std::vector<Ac> QUEBRA3, DUPLO, SEGURA, CARGA; static int fino = 0, carga = 0, tiros = 0;
static int bloco(int d) { if (hasItem[0] != 1) return 0; for (int i = 0; i < MAX_OBJECTS; i++) if (objects[i] && objects[i]->type == 3) { Destroyable* b = (Destroyable*)objects[i]->data.p; int dx = (b->x + 20 - (herox.v >> 16)) * d, dy = b->y + 20 - ((heroy.v >> 16) + 20); if (dx > 0 && dx < 62 && dy > -26 && dy < 26) return 1; } return 0; }
static std::vector<Ac> CHAO, ESC, HITA, PEDRA; static bool feito;
static void monta()
{
	if (feito) return; feito = true;
	for (int d : std::initializer_list<int>{L_, R_, 0}) SEGURA.push_back(rep({{d | B2, 6}}));
	for (int d : {L_, R_}) {
		for (int w : {4, 12, 18}) DUPLO.push_back(rep({{d | B2, 24}, {d, w}, {d | B2, 24}, {d, 6}}));
		DUPLO.push_back(rep({{B2, 24}, {0, 2}, {d | B2, 24}, {d, 4}})); DUPLO.push_back(rep({{d | B2, 12}, {d, 2}})); DUPLO.push_back(rep({{d | B2, 24}, {d | U, 8}}));
		for (int k : {1, 12, 24}) CARGA.push_back(rep({{d, 1}, {B1, 100}, {d | B1 | B2, k}, {d, 62}}));
		CARGA.push_back(rep({{d, 1}, {B1, 100}, {d | B1 | B2, 24}, {d | B2, 62}, {d, 1}, {d | B2, 24}}));
		QUEBRA3.push_back(rep({{d, 1}, {B1, 3}, {0, 21}, {B1, 3}, {0, 21}, {B1, 3}, {0, 21}}));
		for (int n : {3, 8, 20}) CHAO.push_back(rep({{d, n}}));
		for (int n : {5, 10, 16, 26}) CHAO.push_back(rep({{d | B2, n}, {d, 2}}));
		CHAO.push_back(rep({{B2, 24}, {d, 8}})); CHAO.push_back(rep({{d, 1}, {B1, 3}, {0, 20}})); CHAO.push_back(rep({{d | B2, 10}, {d | B1, 3}, {d, 18}})); CHAO.push_back(rep({{d | B2, 20}, {B1, 3}, {0, 18}}));
		CHAO.push_back(rep({{d, 1}, {BA, 2}, {0, 10}})); CHAO.push_back(rep({{d | B2, 24}, {BA, 2}, {0, 12}})); CHAO.push_back(rep({{d | D, 8}}));
		for (int n : {2, 8, 14}) ESC.push_back(rep({{d | B2, n}, {d | B1, 3}, {d, 18}}));
		ESC.push_back(rep({{d | B2, 2}, {d, 14}})); ESC.push_back(rep({{d, 6}}));
	}
	CHAO.push_back(rep({{0, 6}})); CHAO.push_back(rep({{0, 24}})); CHAO.push_back(rep({{B2, 24}, {0, 2}})); CHAO.push_back(rep({{B2, 8}, {0, 2}})); CHAO.push_back(rep({{0, 1}, {U, 3}, {0, 3}})); CHAO.push_back(rep({{U, 10}})); CHAO.push_back(rep({{D, 10}}));
	CHAO.push_back(rep({{D, 1}, {D | BA, 2}, {0, 1}}));
	for (int d : {U, D}) for (int n : {6, 20, 50}) ESC.push_back(rep({{d, n}}));
	ESC.push_back(rep({{0, 12}}));
	for (int d : std::initializer_list<int>{0, L_, R_}) HITA.push_back(rep({{d, 100}})); HITA.push_back(rep({{0, 12}}));
	{ Ac q; for (int i = 0; i < 90; i++) { q.push_back(B2); q.push_back(B2); q.push_back(0); q.push_back(0); } PEDRA.push_back(q); }
}
// after arriving: 45 idle steps may not kill or cost more than 25 health
static bool seguro(Est& t)
{
	guarda(t.data()); fix h0 = herohp; int L = level; bool r = true;
	for (int i = 0; i < 160 && r && (i < 45 || !(onground == 1 || state == 3)); i++) { pc_passo(0); if (level != L) break; if (pc_fim || herohp <= 0 || state == 8 || (h0.v - herohp.v) > (25 << 16)) r = false; }
	volta_(t.data()); return r;
}
struct No { int pai; Ac ac; float g; int est; };
extern "C" {
int pl_tam() { monta(); dl_iterate_phdr(acha, 0); return tam; }
void pl_guarda(char* d) { guarda(d); }
void pl_volta(const char* d) { volta_(d); }
void pl_semente(unsigned long long s) { sr = s * 2654435761ull + 88172645463325252ull; }
void pl_fino(int n) { fino = n & 1; carga = n >> 1 & 1; tiros = n >> 2 & 1; }
int pl_coisas(float* s) { return coisas(s); }
int pl_soma(int sem) { return soma_(sem); }
int pl_vale(const Alvo* a) { return vale(*a); }
float pl_h(const float* F, int J, int A) { Campo c = {F, J, A}; return h_(c); }
int pl_inimigos(float* s) { Ini v[48]; int n = inis(v); for (int i = 0; i < n; i++) { s[i * 4] = v[i].tipo; s[i * 4 + 1] = v[i].x; s[i * 4 + 2] = v[i].y; s[i * 4 + 3] = v[i].hp; } return n; }
// A*: returns the number of steps written to sai (0 = not found). inf[0] = nodes, inf[1] = shortest distance, inf[2] = cost, inf[3] = health at the end
int pl_busca(const float* F, int J, int A, const Alvo* alvo, float peso, float medo, int maxnos, int vidamin, unsigned char* sai, int maxsai, float* inf)
{
	Campo c = {F, J, A}; std::vector<No> nos; std::vector<std::vector<char>> ests; std::unordered_map<unsigned long long, float> visto;
	typedef std::pair<float, int> Q; std::priority_queue<Q, std::vector<Q>, std::greater<Q>> fila;
	Est ini(tam); guarda(ini.data()); int L0 = level; float hp0 = herohp.v / 65536.f; int achou = -1, exp = 0; float menor = F ? h_(c) : 0; inf[1] = menor;
	nos.push_back({-1, {}, 0, -1}); fila.push({0, 0}); Est tmp(tam), tmp2(tam);
	bool fixo = false; for (int i = 0; i < MAX_PLATFORMS; i++) if (platforms[i]) fixo = true;
	while (!fila.empty() && exp < maxnos && achou < 0) {
		int n = fila.top().second; fila.pop(); exp++;
		if (nos[n].pai < 0) memcpy(tmp.data(), ini.data(), tam);
		else { volta_(ests[nos[nos[n].pai].est].data()); for (int t : nos[n].ac) pc_passo(t); guarda(tmp.data()); }
		nos[n].est = ests.size(); ests.push_back(tmp);
		volta_(tmp.data());
		const std::vector<Ac>& lista = state == 3 ? ESC : state == 4 ? PEDRA : (state == 2 || state == 9 || state == 7 || state == 8) ? HITA : CHAO;
		int nl = lista.size(), extra = &lista == &CHAO && onground == 1 && state == 0 ? 2 : 0, ed = &lista == &CHAO && hasItem[12] == 1 && (onground == 1 || fino) ? DUPLO.size() : 0, es = &lista == &CHAO && (onground == 1 || canJump == 1 || vsp.v < 0 && !nos[n].ac.empty() && (nos[n].ac.back() & B2)) ? 3 : 0, ec = &lista == &CHAO && onground == 1 && state == 0 && hasItem[17] == 1 && carga ? CARGA.size() : 0;
		for (int ia = 0; ia < nl + extra + ed + es + ec; ia++) {
			const Ac& a = ia < nl ? lista[ia] : ia < nl + extra ? QUEBRA3[ia - nl] : ia < nl + extra + ed ? DUPLO[ia - nl - extra] : ia < nl + extra + ed + es ? SEGURA[ia - nl - extra - ed] : CARGA[ia - nl - extra - ed - es];
			if (ia >= nl && ia < nl + extra) { volta_(tmp.data()); if (!bloco(ia == nl ? -1 : 1)) continue; }
			{ bool tiro = false; for (int q = 0; q < (int)a.size() && q < 30; q++) if (a[q] & BA) tiro = true; if (tiro && (!tiros || heroAmmo <= 0 || heroWeapon < 0)) continue; }
			volta_(tmp.data()); int hit = state == 2 || state == 9 || state == 7 || state == 4, p = 0; bool ok = false, morto = false;
			for (; p < (int)a.size(); p++) {
				pc_passo(a[p]);
				if (pc_coroa && alvo->tipo == 15) { ok = true; p++; break; }
				if (vale(*alvo) && (alvo->tipo != 1 || !alvo->c || !F || h_(c) <= alvo->c)) { p++; ok = seguro(tmp2); if (!ok) { morto = true; } break; }
				if (pc_fim || pc_erro || herohp <= 0 || state == 8) { morto = true; break; }
				if (hit && state == 0) { p++; break; }
			}
			if (morto || (alvo->tipo != 8 && level != L0)) continue;
			float hp = herohp.v / 65536.f; if (hp < vidamin && hp < hp0) continue;
			float g = nos[n].g + p; float cu = g + medo * (hp0 - hp > 0 ? hp0 - hp : 0) + (poisoned > 0 ? 60 : 0);
			if (ok) { Ac b(a.begin(), a.begin() + p); nos.push_back({n, b, g, -1}); achou = nos.size() - 1; inf[3] = hp; inf[2] = cu; break; }
			float h = F ? h_(c) : 0; if (h > 1e6f) continue;
			unsigned long long k = (unsigned long long)(screenX + 12 * screenY); int x = herox.v >> 16, y = heroy.v >> 16;
			int fase = fixo || platforms[0] ? playTime / 16 % 24 : enemies[0] ? playTime / 30 % 4 : 0; if (!platforms[0] && !fixo) for (int i = 0; i < MAX_ENEMIES; i++) if (enemies[i] && (enemies[i]->type == 6 || enemies[i]->type == 4 || enemies[i]->type == 7 || enemies[i]->type == 5)) { Head* hd = (Head*)enemies[i]->data.p; int dy = (hd->y.v >> 16) - y; if (dy > -60 && dy < 60) { fase = hd->state * 12 + (hd->timer / 15 > 11 ? 11 : hd->timer / 15); break; } }
			if (platforms[0] || fixo) { unsigned q = 0; for (int i = 0; i < MAX_PLATFORMS; i++) if (platforms[i]) q = q * 31 + ((int)platforms[i]->x >> 4) * 7 + ((int)platforms[i]->y >> 4); fase = q % 4093; }
			int nin = 0; for (int i = 0; i < MAX_ENEMIES; i++) if (enemies[i] && enemies[i]->type != -1) nin++;
			k = k * 128 + (x + 40) / (fino ? 6 : 12); k = k * 128 + (y + 60) / (fino ? 5 : 10); if (fino) k = k * 16 + ((vsp.v >> 16) + 8 & 15); k = k * 5 + (vsp.v == 0 ? 0 : vsp.v > 0 ? 1 : vsp.v > -(3 << 16) ? 2 : 3); k = k * 11 + state; k = k * 2 + (onground != 0); k = k * 2 + (canJump != 0); k = k * 2 + (p > 0 && (a[p - 1] & B2) != 0);
			k = k * 4093 + fase; k = k * 127 + quebras(); k = k * 23 + estatuas(); k = k * 61 + somaFlags(); k = k * 2 + (roomSecret != 0); k = k * 8 + (nin & 7); k = k * 7 + heroWeapon + 1; for (int i = 0; i < MAX_WEAPONS; i++) if (weapons[i] && weapons[i]->type != SWORD) k = k * 1009 + ((int)weapons[i]->x >> 5) * 23 + ((int)weapons[i]->y >> 5) + 7; if (alvo->tipo == 13 || alvo->tipo == 10) k = k * 64 + (soma_() & 63);
			auto it = visto.find(k); if (it != visto.end() && it->second <= cu) continue;
			visto[k] = cu; if (h < menor) menor = h;
			nos.push_back({n, p == (int)a.size() ? a : Ac(a.begin(), a.begin() + p), g, -1}); fila.push({cu + peso * h, (int)nos.size() - 1});
		}
	}
	volta_(ini.data()); inf[0] = exp; inf[1] = menor < 1e9f ? menor : 1e9f; if (achou < 0) inf[2] = inf[3] = 0;
	if (achou < 0) return 0;
	std::vector<int> cad; for (int n = achou; n >= 0; n = nos[n].pai) cad.push_back(n);
	int m = 0; for (int i = cad.size() - 1; i >= 0; i--) for (int t : nos[cad[i]].ac) if (m < maxsai) sai[m++] = t;
	return m;
}
// Fight: picks the next H inputs. plano = the rest of the previous plan comes in, the best one goes out. F2 = distance between room cells (192 x 192) or 0
static float perto(const float* F2, int* qual)
{
	Ini v[48]; int n = inis(v); float m = 1e9; int hx = herox.v >> 16, hy = (heroy.v >> 16) + 26;
	for (int i = 0; i < n; i++) { if (!v[i].vale) continue; float dx = fabsf(v[i].x - hx), dy = fabsf(v[i].y - hy), e = dx + 1.2f * dy;
		if (F2 && e > 70) { int a = (hx < 0 ? 0 : hx > 639 ? 639 : hx) / 40 + (hy < 0 ? 0 : hy > 479 ? 479 : hy) / 40 * 16, x = v[i].x < 0 ? 0 : v[i].x > 639 ? 639 : v[i].x, y = v[i].y < 0 ? 0 : v[i].y > 479 ? 479 : v[i].y; float f = F2[(x / 40 + y / 40 * 16) * 192 + a] * 3; if (f < 6000 && f > e) e = f; }
		if (e < m) m = e; }
	return m;
}
static float vidas(int* n) { Ini v[48]; int k = inis(v); float s = 0; for (int i = 0; i < k; i++) { if (v[i].tipo >= 40) s += v[i].hp > 0 ? v[i].hp : 0; else s += 3 + (v[i].hp > 0 && v[i].hp < 20 ? v[i].hp : 0); } *n = k; return s; }
static float avalia(const unsigned char* p, int H, const float* F2, float pdano, float pvida, int* hpfim)
{
	int n0, n1; float v0 = vidas(&n0), hp0 = herohp.v / 65536.f, soma = 0, r = 0; int lv = level, sx = screenX, sy = screenY, am = heroAmmo, q = 0; float vmin = v0, minh = hp0; int bd = bossDefeatedFlag, rs = roomSecret;
	for (int i = 0; i < H; i++) {
		pc_passo(p[i]);
		if (pc_fim || herohp <= 0 || state == 8) return -1e6f + i * 10;
		if (level != lv || screenX != sx || screenY != sy) return -5e4f;
		float hp = herohp.v / 65536.f; if (hp < minh) minh = hp;
		if (i % 6 == 5) { float v = vidas(&n1); if (v < vmin) { r += (vmin - v) * pdano * (1.f - .35f * i / H); vmin = v; } float d = perto(F2, 0); if (d < 1e8) { soma += d < 34 ? 34 : d; q++; } }
	}
	if (bossDefeatedFlag && !bd) r += 2000; if (roomSecret && !rs) r += 2000;
	float hp = herohp.v / 65536.f; r -= (hp0 - hp) * pvida; if (state == 4) r -= 300; if (poisoned > 0) r -= 60; if (state == 2) r -= 40;
	if (q) r -= .25f * soma / q; r -= (am - heroAmmo > 0 ? am - heroAmmo : 0) * 1.5f;
	for (int i = 1; i < H; i++) { if ((p[i] ^ p[i - 1]) & (L_ | R_)) r -= 1.5f; if ((p[i] & ~p[i - 1]) & (B1 | B2)) r -= 1; }
	*hpfim = hp; return r;
}
static void sorteia(unsigned char* p, int de, int H, int agua)
{
	int dirs[6] = {L_, R_, L_, R_, 0, 0}; if (rn(6) == 0) dirs[4] = U; if (rn(8) == 0) dirs[5] = D;
	for (int i = de; i < H;) { int d = dirs[rn(6)], n = 4 + rn(40); for (; n && i < H; n--) p[i++] = d; }
	for (int k = rn(4); k; k--) { int t = de + rn(H - de), n = 3 + rn(24); if (t) p[t - 1] &= ~B2; for (int q = t; q < t + n && q < H; q++) p[q] |= B2; if (t + n < H) p[t + n] &= ~B2; }
	if (rn(8)) { int b = rn(3) == 0 && heroAmmo > 0 && heroWeapon >= 0 ? BA : B1; for (int t = de + rn(30); t < H; t += 18 + rn(40)) { if (t) p[t - 1] &= ~b; for (int q = t; q < t + 3 && q < H; q++) p[q] |= b; if (t + 3 < H) p[t + 3] &= ~b; } }
}
float pl_luta(const float* F2, unsigned char* plano, int tem, int H, int rodadas, float pdano, float pvida, int bloco)
{
	Est ini(tam); guarda(ini.data()); const int E = 12; std::vector<std::vector<unsigned char>> el; std::vector<float> no; int hpf;
	auto poe = [&](std::vector<unsigned char>& p) {
		if (bloco > 1) for (int i = 0; i < H; i++) if (i % bloco) p[i] = p[i - i % bloco];
		volta_(ini.data()); float v = avalia(p.data(), H, F2, pdano, pvida, &hpf); int i = 0; while (i < (int)no.size() && no[i] >= v) { if (no[i] == v) return; i++; }
		if (i < E) { no.insert(no.begin() + i, v); el.insert(el.begin() + i, p); if ((int)no.size() > E) { no.pop_back(); el.pop_back(); } } };
	std::vector<unsigned char> p(H);
	if (tem) { p.assign(plano, plano + H); if (tem < H) sorteia(p.data(), tem, H, 0); poe(p); for (int k = 0; k < rodadas / 8; k++) { p.assign(plano, plano + H); sorteia(p.data(), tem < H ? tem : H / 2, H, 0); poe(p); } }
	for (int k = 0; k < rodadas; k++) {
		if (k < rodadas / 3 || el.empty()) { std::fill(p.begin(), p.end(), 0); sorteia(p.data(), 0, H, 0); }
		else { p = el[rn(el.size())]; int q = rn(5);
			if (q == 0) sorteia(p.data(), rn(H * 3 / 4), H, 0);
			else if (q == 1) { int d = 1 + rn(8), t = rn(H - d); if (rn(2)) memmove(&p[t + d], &p[t], H - t - d); else memmove(&p[t], &p[t + d], H - t - d); }
			else if (q == 2) { int b = rn(3) ? B1 : B2, t = rn(H - 26), n = b == B1 ? 3 : 4 + rn(20); for (int i = 0; i < n; i++) p[t + i] |= b; if (t) p[t - 1] &= ~b; }
			else if (q == 3) { int t = rn(H), n = 4 + rn(30), d = (int[]){0, L_, R_}[rn(3)]; for (int i = t; i < H && i < t + n; i++) p[i] = (p[i] & ~(L_ | R_)) | d; }
			else { auto& o = el[rn(el.size())]; int t = rn(H); for (int i = t; i < H; i++) p[i] = o[i]; } }
		poe(p);
	}
	volta_(ini.data()); memcpy(plano, el[0].data(), H); return no[0];
}
}
