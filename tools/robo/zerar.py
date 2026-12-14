"""Joga Hydra Castle do NEW GAME aos creditos. uso: zerar.py [seco|rom] [semente] [segundos]"""
from jogador import *
NOMES = 'picareta de cobre;picareta de prata;sino;semente dourada;bracelete;nadadeiras;capacete;mascara de gas;anel do veneno;anel verde;capa;amuleto;botas azuis;sapatos vermelhos;escudo;pergaminho verde;papel azul;pergaminho vermelho;lampada;luva do portao 1;luva do portao 0;quebra-estatua 1;quebra-estatua 0;luz 2;luz 6;luz 7 esq;luz 7 dir;pedra'.split(';')
ARMAS = 'flecha machado bumerangue fogo bomba'.split()
CHEFES = {0: (), 1: 40, 2: 41, 3: 42, 4: 43, 5: 44, 6: 45, 7: 46}
def casa(k, ox, oy): return (k % 12 * 16 + ox // 2, k // 12 * 12 + oy // 2)

class Partida(Jogador):
    treino = True      # quem morre volta ao comeco da tarefa; no fim os botoes sao refeitos desde ligar o console
    falhou = {}; medo_extra = 0; quer = False; pilha = []; cauto = 0
    def nome(s, i): return 'arma ' + ARMAS[i] if i < 5 else NOMES[i - 5] if i < 33 else f'chave {i - 32}'
    def tem(s, i): return s.armas()[i] if i < 5 else s.itens()[i - 5] if i < 33 else s.chaves()[i - 33]
    def alvo_item(s, i): return (ARMA, i) + (0,) * 6 if i < 5 else (ITEM, i - 5) + (0,) * 6 if i < 33 else (CHAVE, i - 33) + (0,) * 6
    def dist(s, c): return s.falta([c])
    def objs(s, k, *t): return [o for o in OBJ.get((s.v('level'), k), []) if o[0] in t]
    def sala_de(s, k, casas, nome):
        if s.k() == k and s.falta(casas) < 500: return True
        return s.vai((SALA, s.v('level'), k, 500, 0, 0, 0, 0), casas, nome, quieto=True)
    def escolhe_arma(s):
        """troca a arma secundaria quando vale a pena"""
        pass
    def revela(s, k):
        """faz aparecer o segredo da sala k (heroi ja dentro dela)"""
        if s.v('roomSecret') == 1: return True
        L = s.v('level'); bt = s.objs(k, 77); seg = (REVELOU,) + (0,) * 7; m = sala(L, k)
        if bt:
            for n in range(len(bt) - 1, -1, -1):
                cs = [c for o in bt for c in s.perto(k, o)]
                if not s.vai((BOTOES, n, k + 1, L, 0, 0, 0, 0), cs, f'botao ({n} faltam)'): return False
            return s.v('roomSecret') == 1
        if s.objs(k, 80): return s.vai(seg, [casa(k, o[1], o[2]) for o in s.objs(k, 80)], 'geradores')
        if s.objs(k, 71) or s.objs(k, 40, 41, 42, 43, 44, 45, 46, 47):
            if L < 9 and not s.objs(k, 40, 41, 42, 43, 44, 45, 46, 47): s.caca(k)
            if s.v('roomSecret') == 1: return True
            i = s.inimigos()
            if i and all(e[0] in (4, 5, 6, 7, 10, 25) for e in i): s.diz(f'sala {SALAS[L][k]}: cabeca fora do alcance das armas de agora'); s.quer = True; return False
            return s.k() == k and s.luta(lambda: s.v('roomSecret') == 1 or s.v('bossDefeatedFlag') == 1 or s.k() != k, f'luta na sala {SALAS[L][k]}', maxq=9000) and s.k() == k
        ys, xs = np.nonzero(m == SEGREDO)
        for y, x in zip(ys, xs):
            if s.dist((k % 12 * 16 + x, k // 12 * 12 + y)) < 1e6 and s.vai(seg, [(k % 12 * 16 + x, k // 12 * 12 + y)], f'bloco secreto da sala {SALAS[L][k]}', tent=5): return True
        if s.objs(k, 76): return s.vai(seg, [casa(k, o[1], o[2]) for o in s.objs(k, 76)], 'luz')
        s.diz('nao sei revelar a sala', SALAS[L][k]); return False
    def caca(s, k, tudo=False):
        """mata os inimigos da sala um golpe por vez, com a busca de caminhos"""
        for _ in range(60):
            if s.v('roomSecret') == 1 and not tudo or s.k() != k: return
            i = s.inimigos()
            if not i: s.manda([0] * 20); s.colhe(); return
            p = s.golpe(6000)
            if p is None: s.colhe(); return
            s.manda(p)
            if len(s.inimigos()) < len(i): s.manda([0] * 6); s.colhe()
    def tarefas(s):
        """[(distancia, chave, funcao)] do que da para fazer neste nivel agora"""
        L = s.v('level'); r = []; F = s.flags(); ch = tuple(s.itens()) + tuple(s.chaves()) + tuple(F) + tuple(s.armas()) + (s.v('heroAmmo') >= 12,)
        for (l, k), os in OBJ.items():
            if l != L: continue
            chefe = any(40 <= o[0] <= 47 for o in os); m = None
            def alvos(c):
                """casas de onde se trabalha numa sala: a do objeto e as dos blocos secretos"""
                return [c]
            def entra(k=k, os=os):
                """casas por onde comecar: gatilho da sala"""
                cs = [c for o in os if o[0] in (77, 80, 76) for c in s.perto(k, o)]
                if not cs: ys, xs = np.nonzero(sala(L, k) == SEGREDO); cs = [(k % 12 * 16 + x, k // 12 * 12 + y) for y, x in zip(ys, xs)]
                if any(o[0] == 71 for o in os):      # onde estao os inimigos
                    N = s.nivel(); pe = [(min(o[1] // 2 + a, 15), min(max(o[2] // 2 + b, 0), 11)) for o in os if o[0] < 40 for a in (0, 1) for b in (0, 1)]
                    pe = [(k % 12 * 16 + x, k // 12 * 12 + y) for x, y in pe]; pe = [c for c in pe if N.livre[c[1], c[0]]]
                    if pe and s.falta(pe) < 1e6: return pe
                    cs = []
                if not cs: cs = [(k % 12 * 16 + x, k // 12 * 12 + y) for y in range(12) for x in range(16)]
                N = s.nivel(); return [c for c in cs if N.livre[c[1], c[0]]]
            for o in os:
                id = (L, k) + tuple(o[:4])
                if s.falhou.get(id, (0, 0))[1] == ch and s.falhou[id][0] >= (4 if L == 8 else 1 if s.treino else 2): continue
                if (L, k) == (0, 90) and not s.itens()[13]: continue      # a capa fica sobre a lava: so com os sapatos
                if o[0] == 73 and not s.tem(o[3]) and not chefe:
                    if o[4]:
                        cs = entra(); d = s.falta(cs) if cs else 1e9
                        def f(k=k, o=o, cs=cs): return s.sala_de(k, cs, 'sala do bau') and s.revela(k) and s.vai(s.alvo_item(o[3]), [casa(k, o[1], o[2])], 'PEGOU ' + s.nome(o[3]), tent=5)
                    else:
                        d = s.dist(casa(k, o[1], o[2]))
                        def f(k=k, o=o): return s.vai(s.alvo_item(o[3]), [casa(k, o[1], o[2])], 'PEGOU ' + s.nome(o[3]))
                    if d < 1e6 and (o[4] or s.tem_volta(casa(k, o[1], o[2]))): r.append((d, id, f))
                elif o[0] in (52, 79) and not F[o[3]] and not chefe:
                    cs = entra(); d = s.falta(cs) if cs else 1e9
                    def f(k=k, o=o, cs=cs): return s.sala_de(k, cs, 'sala trancada') and s.revela(k) and (s.manda([0] * 30), s.flags()[o[3]] == 1)[1]
                    if d < 1e6: r.append((d, id, f))
                elif o[0] == 76 and not F[o[3]]:
                    it = {24: 23, 26: 24, 44: 25, 43: 26}[o[3]]; d = s.dist(casa(k, o[1], o[2]))
                    if s.itens()[it] and d < 1e6: r.append((d, id, lambda k=k, o=o: s.vai((FLAG, o[3], 0, 0, 0, 0, 0, 0), [casa(k, o[1], o[2])], f'luz {o[3]}')))
                elif 40 <= o[0] <= 47 and o[3] >= 50 and not F[o[3]]:        # dodos do nivel 8
                    cs = [(k % 12 * 16 + x, k // 12 * 12 + y) for y in range(12) for x in range(16)]; N = s.nivel(); cs = [c for c in cs if N.livre[c[1], c[0]]]; d = s.falta(cs)
                    def f(k=k, o=o, cs=cs): return s.sala_de(k, cs, 'sala do dodo') and s.luta(lambda: s.flags()[o[3]] == 1 or s.k() != k, 'dodo do castelo', paciencia=4000, H=110, rod=2500) and s.flags()[o[3]] == 1
                    if d < 1e6: r.append((d + 300, id, f))
                elif o[0] == 80 and not F[o[3]]:
                    d = s.dist(casa(k, o[1], o[2]))
                    if d < 1e6: r.append((d, id, lambda k=k, o=o: s.vai((FLAG, o[3], 0, 0, 0, 0, 0, 0), [casa(k, o[1], o[2])], f'gerador {o[3]}')))
        return sorted(r, key=lambda q: q[0]), ch
    def tem_volta(s, c):
        """da para sair do nivel depois de chegar na casa c?"""
        L = s.v('level'); N = s.nivel()
        pt = [casa(k, o[1], o[2]) for (l, k), os in OBJ.items() if l == L for o in os if (o[0] == 75 and not o[7] if L else o[0] == 74)]
        if L and L == 8: return True
        F = N.dist(pt); X, Y = c; m = min(F[Y + b, X + a].min() for a in (-1, 0, 1) for b in (-1, 0, 1) if 0 <= Y + b < 96 and 0 <= X + a < 192); return m < 1e6
    def perto(s, k, o):
        """casa do objeto, ou as vizinhas livres quando ele fica encostado na parede"""
        c = casa(k, o[1], o[2]); N = s.nivel()
        if N.livre[c[1], c[0]]: return [c]
        return [(c[0] + a, c[1] + b) for a, b in ((1, 0), (-1, 0), (0, -1)) if 0 <= c[0] + a < 192 and 0 <= c[1] + b < 96 and N.livre[c[1] + b, c[0] + a]] or [c]
    def protege(s, f, n=4):
        """no treino, quem morre volta ao comeco da tarefa e tenta de outro jeito"""
        if not s.treino: return f()
        e = s.estado(); m = len(s.pads); ok = False; s.grava(('parcial' if s.seco else 'parcial-rom') + str(s.sem)); s.medo_extra = s.extra
        for q in range(n):
            try: ok = f(); break
            except Morte as x: s.diz('  (treino) morreu em', x, 'tentando de novo'); s.repoe(e); del s.pads[m:]; s.p.pl_semente(s.sem * 100 + len(s.notas)); s.medo_extra = s.extra + 6 * (q + 1)
        s.medo_extra = 0; s.extra = max(0, s.extra - 5)
        if not ok: s.repoe(e); del s.pads[m:]
        else: s.pilha = s.pilha[-12:] + [(e, m)]
        return ok
    def salva(s, *a):
        """cura; no treino, se nao da para voltar vivo, desfaz a ultima tarefa e refaz com mais cuidado"""
        if s.protege(lambda: s.cura(*a), 2): s.cauto = 0; return True
        if not s.treino or not s.pilha: return False
        s.cauto += 1
        for _ in range(min(s.cauto, len(s.pilha))): e, m = s.pilha.pop()
        s.repoe(e); del s.pads[m:]; s.extra = 10 * s.cauto; s.diz('  (treino) sem volta: desfiz e refaco com cuidado', s.extra, s.onde()); return None
    extra = 0
    @property
    def lim(s): return {2: 45, 3: 32}.get(s.sem, 60)      # abaixo disto volta para salvar; varia com a semente
    def tenta(s, t, ch):
        d, id, f = t
        ok = s.protege(f)
        if not ok: a = s.falhou.get(id, (0, 0)); s.falhou[id] = (a[0] + 1 if a[1] == ch else 1, ch); s.diz('  deixei para depois', id)
        return ok
    def cura(s, minimo=70):
        """volta a uma pedra de salvar, que enche a vida"""
        if s.vida() >= minimo: return True
        L = s.v('level')
        if L == 0:
            cs = [(k, o) for (l, k), os in OBJ.items() if l == 0 for o in os if o[0] == 74 and (not o[3] or s.chaves()[7])]; cs = sorted((s.dist(casa(k, o[1], o[2])), k, o) for k, o in cs)
            for d, k, o in cs[:3]:
                if d < 1e6 and s.vai((CURA,) + (0,) * 7, [casa(k, o[1], o[2])], 'SALVOU (vida cheia)', medo=12): return True
            return False
        k, o = next((k, o) for (l, k), os in OBJ.items() if l == L for o in os if o[0] == 75 and not o[7])
        if s.dist(casa(k, o[1], o[2])) > 1e6: return False
        s.diz('vida baixa: sai da dungeon para salvar'); 
        return s.vai((NIVEL, 0) + (0,) * 6, [casa(k, o[1], o[2])], 'saiu', medo=14) and s.cura(999 if minimo > 128 else minimo) and s.entra(L)
    def junta(s, minimo=20, voltas=14):
        """mata inimigos faceis por perto ate juntar municao"""
        L = s.v('level'); N = s.nivel(); sl = []
        for (l, k), os in OBJ.items():
            n = sum(o[0] in (0, 1, 2, 3, 9, 17, 18) for o in os)
            if l == L and n >= 3 and not any(o[0] in (4, 5, 6, 7, 10) for o in os):
                cs = [(k % 12 * 16 + x, k // 12 * 12 + y) for y in range(12) for x in range(16) if N.livre[k // 12 * 12 + y, k % 12 * 16 + x]]; d = s.falta(cs)
                if d < 2500: sl.append((d - 60 * n, k, cs))
        sl = sorted(sl)[:3]; s.diz('juntando municao nas salas', [SALAS[L][q[1]] for q in sl])
        for v in range(voltas):
            if s.v('heroAmmo') >= minimo or len(sl) < 2: break
            if s.vida() < 50: s.cura()
            d, k, cs = sl[v % len(sl)]
            if s.sala_de(k, cs, 'sala de municao'): s.caca(k, True)
        s.diz('municao', s.v('heroAmmo'), s.onde()); return s.v('heroAmmo') >= minimo
    def entra(s, L):
        k, o = next((k, o) for (l, k), os in OBJ.items() if l == 0 for o in os if o[0] == 75 and o[3] == L)
        return s.vai((NIVEL, L) + (0,) * 6, [casa(k, o[1], o[2])], f'ENTROU na dungeon {L}', medo=10)
    def chefe(s, L):
        k, o = next((k, o) for (l, k), os in OBJ.items() if l == L for o in os if 40 <= o[0] <= 47 and o[3] < 50); N = s.nivel()
        cs = [(k % 12 * 16 + x, k // 12 * 12 + y) for y in range(12) for x in range(16) if N.livre[k // 12 * 12 + y, k % 12 * 16 + x]]
        if not cs or s.falta(cs) > 1e6: return None
        if s.k() != k and not s.sala_de(k, cs, 'sala do chefe'): return False
        s.diz(f'CHEFE {L}:', s.onde(), s.inimigos())
        if s.v('bossDefeatedFlag') != 1 and not s.luta(lambda: s.v('bossDefeatedFlag') == 1 or s.k() != k, f'CHEFE {L}', maxq=40000, paciencia=9000, H=110, rod=2500, bloco=2 if L == 8 else 1): return False
        s.manda([0] * 60); return s.k() == k
    def dungeon(s, L):
        """tudo que der na dungeon L, o chefe, a chave e a saida"""
        while True:
            t, ch = s.tarefas()
            if s.vida() < s.lim and s.salva() is None: continue
            if t: s.tenta(t[0], ch); continue
            if s.vida() < 100 and s.salva(100) is None: continue
            r = s.protege(lambda: s.chefe(L), 8)
            if r is None: s.diz('o chefe nao esta ao alcance', s.onde(), s.flags()); return False
            if r: break
        if L == 8: return True
        k = s.k(); b = s.objs(k, 73)[0]; p = s.objs(k, 75)[0]
        s.protege(lambda: s.vai(s.alvo_item(b[3]), [casa(k, b[1], b[2])], 'PEGOU ' + s.nome(b[3]))); s.manda([0] * 20)
        return s.vai((NIVEL, 0) + (0,) * 6, [casa(k, p[1], p[2])], f'SAIU da dungeon {L}, vencida')
    def tudo(s, ate=8):
        feitas = [False] * 9
        for l in range(1, 8): feitas[l] = bool(s.chaves()[l])
        if s.v('level'):
            L = s.v('level')
            if not s.dungeon(L): return False
            if L == 8: return s.coroa()
        while True:
            t, ch = s.tarefas()
            if s.vida() < s.lim and s.salva() is None: continue
            if t: s.tenta(t[0], ch); continue
            if s.quer and s.v('heroAmmo') < 12 and sum(s.armas()): s.quer = False; s.protege(s.junta); continue
            L = next((l for l in range(1, 9) if not feitas[l]), None); s.salva(110)
            if L is None or L > ate: return
            if not s.chaves()[L - 1] or not s.protege(lambda: s.entra(L)): s.diz('nao entro na', L, s.onde()); return
            if not s.dungeon(L): return
            feitas[L] = True
            if L == 8: return s.coroa()
    def coroa(s):
        ok = s.protege(lambda: s.vai1((COROA,) + (0,) * 7, [casa(77, 15, 14), casa(77, 16, 14)], 'COROA: FIM DE JOGO', tent=7))
        s.diz('ZEROU' if ok else 'faltou a coroa'); return ok

if __name__ == '__main__':
    import faulthandler, signal; faulthandler.register(signal.SIGUSR1)
    seco = (sys.argv[1:] or ['seco'])[0] == 'seco'; sem = int(sys.argv[2]) if len(sys.argv) > 2 else 1
    j = Partida(seco, sem); j.comeca()
    if len(sys.argv) > 3: j.refaz(sys.argv[3], int(sys.argv[4]) if len(sys.argv) > 4 else None)
    try: j.tudo()
    except Morte as e: j.diz('MORREU em', e)
    j.grava(f'{"seco" if seco else "rom"}{sem}'); j.diz('itens', sum(j.itens()), 'armas', sum(j.armas()), 'chaves', j.chaves(), 'desvios', j.desvios)
