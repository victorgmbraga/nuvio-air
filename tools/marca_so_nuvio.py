#!/usr/bin/env python3
"""Gera a marca so com "Nuvio" (sem "Legacy") da build de src/semconta.h.

Recorta as letras NUVIO das artes oficiais do logo Novo; nada e redesenhado:
  marcas/logo-novo-horizontal.png -> marcas/nuvio-horizontal.png  (Sobre, tour)
  marcas/logo-novo-marca.png      -> marcas/nuvio-marca.png       (abertura; mesma tela
                                     do original, o app mede por ela)
  tizen/icon.png                  -> tizen/icon-nuvio.png         (icone da TV)
Mudou a arte ao puxar o upstream, rode de novo:

    python3 tools/marca_so_nuvio.py
"""
import pathlib, struct, sys, zlib

APP = pathlib.Path(__file__).resolve().parent.parent / "deploy/app"
MARCAS = APP / "art/marcas"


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
                sys.exit("marca_so_nuvio: %s: formato de PNG nao previsto" % p)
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
    print("%s: %dx%d" % (p.relative_to(APP), w, len(linhas)))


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


def letras(linhas, x0, x1, y0, y1, nome):
    """N U V I O: os cinco primeiros trechos da linha do nome (LEGACY sao mais seis)."""
    t = trechos(linhas, x0, x1, y0, y1)
    if len(t) != 11: sys.exit("marca_so_nuvio: %s: esperava 11 letras, achei %d" % (nome, len(t)))
    return t[0][0], t[4][1]


def main():
    w, h, L = ler(MARCAS / "logo-novo-horizontal.png")
    sim = trechos(L, 0, w, 0, h)[0]
    a, b = letras(L, sim[1], w, 0, h, "horizontal")
    gravar(MARCAS / "nuvio-horizontal.png", b + sim[0], [l[:(b + sim[0]) * 4] for l in L])

    w, h, L = ler(MARCAS / "logo-novo-marca.png")
    vazia = [y for y in range(h) if not any(L[y][3::4])]
    corte = next(y for y in vazia if y > h // 3)          # o respiro entre o simbolo e o nome
    a, b = letras(L, 0, w, corte, h, "marca")
    y0, y1 = faixa(L, a, b, corte, h)
    nome = recorte(L, a, b, y0, y1)
    nova = [bytearray(l) if y < corte else bytearray(w * 4) for y, l in enumerate(L)]
    colar(nova, nome, (w - nome[0]) // 2, y0)
    gravar(MARCAS / "nuvio-marca.png", w, nova)

    w, h, I = ler(APP / "tizen/icon.png")
    fundo = [bytearray(bytes(I[y][:4]) * w) for y in range(h)]
    sw, sh, S = ler(MARCAS / "logo-novo-simbolo.png")
    simbolo, texto = escala((sw, sh, S), 250), escala(nome, 270)
    vao = 38
    y = (h - simbolo[1] - vao - texto[1]) // 2
    colar(fundo, simbolo, (w - simbolo[0]) // 2 + 8, y)    # o play pesa a esquerda
    colar(fundo, texto, (w - texto[0]) // 2, y + simbolo[1] + vao)
    gravar(APP / "tizen/icon-nuvio.png", w, fundo)


if __name__ == "__main__":
    main()
