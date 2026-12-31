#!/usr/bin/env python3
"""Gera a marca "NUVIO AIR" da build de src/semconta.h.

NUVIO sai das artes oficiais do logo Novo, sem redesenho. AIR entra no lugar de LEGACY,
no mesmo traco (Montserrat Regular, OFL) e espacamento: tools/marca/air.png. O simbolo e
o do logo Novo so em azul ("Ceu"): tools/marca/simbolo-ceu.svg, e o .png dele em 2x.
  marcas/logo-novo-horizontal.png -> marcas/nuvio-air-horizontal.png  (Sobre, tour)
  marcas/logo-novo-marca.png      -> marcas/nuvio-air-marca.png       (abertura; mesma tela
                                     do original, o app mede por ela)
  marcas/logo-novo-simbolo.png    -> marcas/nuvio-air-simbolo.png     (dentro do app)
  tizen/icon.png                  -> tizen/icon-nuvio-air.png         (icone da TV)
Mudou a arte ao puxar o upstream, rode de novo:

    python3 tools/marca_nuvio_air.py
"""
import pathlib, struct, sys, zlib

APP = pathlib.Path(__file__).resolve().parent.parent / "deploy/app"
MARCAS = APP / "art/marcas"
AIR = pathlib.Path(__file__).resolve().parent / "marca/air.png"
CEU = AIR.with_name("simbolo-ceu.png")


def ler(p):
    """PNG de 8 bits, RGB ou RGBA, sem entrelace -> (larg, alt, linhas RGBA)."""
    d = p.read_bytes()
    pos, dados, w = 8, b"", 0
    while pos < len(d):
        n, tipo = struct.unpack(">I4s", d[pos:pos + 8])
        c = d[pos + 8:pos + 8 + n]
        if tipo == b"IHDR":
            w, h, bits, cor, _, _, ent = struct.unpack(">IIBBBBB", c)
            if bits != 8 or cor not in (2, 6) or ent:
                sys.exit("marca_nuvio_air: %s: formato de PNG nao previsto" % p)
        elif tipo == b"IDAT":
            dados += c
        pos += 12 + n
    b, bruto, ant, out = 4 if cor == 6 else 3, zlib.decompress(dados), None, []
    t = w * b
    for y in range(h):
        f, l = bruto[y * (t + 1)], bytearray(bruto[y * (t + 1) + 1:(y + 1) * (t + 1)])
        ant = ant or bytearray(t)
        for i in range(t):
            e, c, q = l[i - b] if i >= b else 0, ant[i], ant[i - b] if i >= b else 0
            if f == 1: l[i] = l[i] + e & 255
            elif f == 2: l[i] = l[i] + c & 255
            elif f == 3: l[i] = l[i] + (e + c >> 1) & 255
            elif f == 4:
                v = e + c - q
                de, dc, dq = abs(v - e), abs(v - c), abs(v - q)
                l[i] = l[i] + (e if de <= dc and de <= dq else c if dc <= dq else q) & 255
        ant = l
        out.append(l if b == 4 else bytearray(x for i in range(w) for x in (*l[i * 3:i * 3 + 3], 255)))
    return w, h, out


def gravar(p, w, linhas):
    def bloco(t, c): return struct.pack(">I", len(c)) + t + c + struct.pack(">I", zlib.crc32(t + c))
    p.write_bytes(b"\x89PNG\r\n\x1a\n" + bloco(b"IHDR", struct.pack(">IIBBBBB", w, len(linhas), 8, 6, 0, 0, 0))
                  + bloco(b"IDAT", zlib.compress(b"".join(b"\0" + bytes(l) for l in linhas), 9)) + bloco(b"IEND", b""))
    print("%s: %dx%d" % (p.name, w, len(linhas)))


def trechos(linhas, x0, x1, y0, y1):
    """Colunas com tinta em [x0,x1) x [y0,y1), agrupadas: cada letra e um trecho."""
    out, ini = [], None
    for x in range(x0, x1 + 1):
        tem = x < x1 and any(linhas[y][x * 4 + 3] > 8 for y in range(y0, y1))
        if tem and ini is None: ini = x
        if not tem and ini is not None: out.append((ini, x)); ini = None
    return out


def faixa(linhas, x0, x1, y0, y1):
    ys = [y for y in range(y0, y1) if any(linhas[y][x * 4 + 3] > 8 for x in range(x0, x1))]
    return ys[0], ys[-1] + 1


def recorte(linhas, x0, x1, y0, y1):
    return x1 - x0, y1 - y0, [linhas[y][x0 * 4:x1 * 4] for y in range(y0, y1)]


def escala(img, w2):
    """Reducao por area, com alfa pre-multiplicado."""
    w, h, L = img
    k = w / w2
    h2, out = round(h / k), []
    for y in range(h2):
        l = bytearray()
        for x in range(w2):
            s, a = [0.0] * 4, 0.0
            for yy in range(int(y * k), min(h, int((y + 1) * k) + 1)):
                py = min(yy + 1, (y + 1) * k) - max(yy, y * k)
                for xx in range(int(x * k), min(w, int((x + 1) * k) + 1)):
                    p = py * (min(xx + 1, (x + 1) * k) - max(xx, x * k))
                    if p <= 0: continue
                    r, g, b, al = L[yy][xx * 4:xx * 4 + 4]
                    a += p; s[3] += p * al
                    s[0] += p * al * r; s[1] += p * al * g; s[2] += p * al * b
            l += bytes((*(round(s[i] / s[3]) if s[3] else 0 for i in range(3)), round(s[3] / a)))
        out.append(l)
    return w2, h2, out


def colar(fundo, img, x0, y0):
    w, h, L = img
    for y in range(h):
        for x in range(w):
            r, g, b, a = L[y][x * 4:x * 4 + 4]
            i, f = (x0 + x) * 4, fundo[y0 + y]
            if not a: continue
            fa = f[i + 3]
            t = a * 255 + fa * (255 - a)
            for j, c in enumerate((r, g, b)): f[i + j] = round((c * a * 255 + f[i + j] * fa * (255 - a)) / t)
            f[i + 3] = round(t / 255)


def nuvio(linhas, x0, x1, y0, y1, nome):
    """As letras NUVIO (5 primeiros trechos; LEGACY sao mais seis), o vao ate o L e a
    altura do L, que e a do AIR."""
    t = trechos(linhas, x0, x1, y0, y1)
    if len(t) != 11: sys.exit("marca_nuvio_air: %s: esperava 11 letras, achei %d" % (nome, len(t)))
    ly0, ly1 = faixa(linhas, *t[5], y0, y1)
    return t[0][0], t[4][1], t[5][0] - t[4][1], ly0, ly1


def air(altura):
    w, h, L = ler(AIR)
    return escala((w, h, L), round(w * altura / h))


def nome_air(linhas, x0, x1, y0, y1, nome):
    """NUVIO AIR numa tela transparente do tamanho exato."""
    a, b, vao, ly0, ly1 = nuvio(linhas, x0, x1, y0, y1, nome)
    ny0, ny1 = faixa(linhas, a, b, y0, y1)
    A = air(ly1 - ly0)
    tela = [bytearray(l[a * 4:b * 4]) + bytearray((vao + A[0]) * 4) for l in linhas[ny0:ny1]]
    colar(tela, A, b - a + vao, min(ly0 - ny0, ny1 - ny0 - A[1]))
    return (b - a + vao + A[0], ny1 - ny0, tela), a, ny0


def caixa(img, y1=None):
    w, h, L = img
    y1 = y1 or h
    t = trechos(L, 0, w, 0, y1)
    y0, yf = faixa(L, t[0][0], t[-1][1], 0, y1)
    return t[0][0], t[-1][1], y0, yf


def caber(img, larg, alt):
    """`img` na maior largura que cabe em larg x alt."""
    w, h, _ = img
    while round(h * larg / w) > alt: larg -= 1
    return escala(img, larg)


def main():
    ceu = ler(CEU)
    ceu = recorte(ceu[2], *caixa(ceu))

    w, h, L = ler(MARCAS / "logo-novo-horizontal.png")
    sim = trechos(L, 0, w, 0, h)[0]
    nome, a, y0 = nome_air(L, sim[1], w, 0, h, "horizontal")
    nw = a + nome[0] + sim[0]
    nova = [bytearray(nw * 4) for _ in L]
    sy0, sy1 = faixa(L, *sim, 0, h)
    colar(nova, caber(ceu, sim[1] - sim[0], sy1 - sy0), sim[0], sy0)
    colar(nova, nome, a, y0)
    gravar(MARCAS / "nuvio-air-horizontal.png", nw, nova)

    w, h, L = ler(MARCAS / "logo-novo-simbolo.png")
    x0, x1, sy0, sy1 = caixa((w, h, L))
    nova = [bytearray(w * 4) for _ in L]
    colar(nova, caber(ceu, x1 - x0, sy1 - sy0), x0, sy0)
    gravar(MARCAS / "nuvio-air-simbolo.png", w, nova)

    w, h, L = ler(MARCAS / "logo-novo-marca.png")
    vazia = [y for y in range(h) if not any(L[y][3::4])]
    corte = next(y for y in vazia if y > h // 3)          # o respiro entre o simbolo e o nome
    nome, a, y0 = nome_air(L, 0, w, corte, h, "marca")
    x0, x1, sy0, sy1 = caixa((w, h, L), corte)
    nova = [bytearray(w * 4) for _ in L]
    colar(nova, caber(ceu, x1 - x0, sy1 - sy0), x0, sy0)
    colar(nova, nome, (w - nome[0]) // 2, y0)
    gravar(MARCAS / "nuvio-air-marca.png", w, nova)

    w, h, I = ler(APP / "tizen/icon.png")
    fundo = [bytearray(bytes(I[y][:4]) * w) for y in range(h)]
    simbolo, texto = escala(ceu, 270), escala(nome, 330)
    vao = 48
    y = (h - simbolo[1] - vao - texto[1]) // 2
    colar(fundo, simbolo, (w - simbolo[0]) // 2 + 8, y)    # o play pesa a esquerda
    colar(fundo, texto, (w - texto[0]) // 2, y + simbolo[1] + vao)
    gravar(APP / "tizen/icon-nuvio-air.png", w, fundo)


if __name__ == "__main__":
    main()
