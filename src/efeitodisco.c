// Ver o porque em efeitodisco.h.
#include "efeitodisco.h"
#include "gl_compat.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ED_TAMANHO   0x8741   // GL_PROGRAM_BINARY_LENGTH
#define ED_NFORMATOS 0x87FE   // GL_NUM_PROGRAM_BINARY_FORMATS
#define ED_LEGIVEL   0x8257   // GL_PROGRAM_BINARY_RETRIEVABLE_HINT
#define ED_MAX       96
#define ED_MAX_UM    (1 << 20)
#define ED_MAX_ARQ   (8 << 20)

typedef unsigned long long U64;
typedef struct { char magica[8]; U64 driver, soma; unsigned n, bytes; } Cabeca;
typedef struct { U64 chave; unsigned modo, formato, tam, zero; } Ficha;   // + `tam` bytes, ate o proximo multiplo de 8
typedef struct { Ficha f; unsigned char *px; int meu, usado; } Item;      // meu = malloc proprio; senao aponta para `arq`

static const char MAGICA[8] = { 'N', 'V', 'E', 'F', 'E', 'I', 'T', '1' };
static void (*pegar)(GLuint, GLsizei, GLsizei *, GLenum *, void *);
static void (*por)(GLuint, GLenum, const void *, GLsizei);
static void (*parametro)(GLuint, GLenum, GLint);
static char caminho[700];
static unsigned char *arq;
static Item itens[ED_MAX];
static int nItens, ligado, mudou, lidos, recusados;
static U64 driver;

static U64 somaTexto(U64 h, const char *s) {
  for (; s && *s; s++) h = (h ^ (unsigned char)*s) * 1099511628211ull;
  return (h ^ 0xFF) * 1099511628211ull;   // separador: ("ab","c") nao vale ("a","bc")
}
static U64 somaBytes(const unsigned char *p, size_t n) {
  U64 h = 14695981039346656037ull, v;
  for (; n >= 8; p += 8, n -= 8) { memcpy(&v, p, 8); h = (h ^ v) * 1099511628211ull; h ^= h >> 29; }
  for (; n; p++, n--) h = (h ^ *p) * 1099511628211ull;
  return h;
}
static size_t cheio(unsigned tam) { return ((size_t)tam + 7u) & ~(size_t)7u; }
static void limparErros(void) { while (glGetError() != GL_NO_ERROR) { } }

unsigned long long efeitodisco_chave(const char *vs, const char *fs) {
  return somaTexto(somaTexto(14695981039346656037ull, vs), fs);
}

static void soltarTudo(void) {
  int i;
  for (i = 0; i < nItens; i++) if (itens[i].meu) free(itens[i].px);
  nItens = 0;
  free(arq); arq = NULL;
}

// 1 = arquivo inteiro, deste driver, com o conteudo que foi gravado.
static int ler(void) {
  FILE *f = fopen(caminho, "rb");
  Cabeca c;
  size_t k = 0;
  unsigned i;
  int ok = 0;
  if (!f) return 0;
  if (fread(&c, sizeof c, 1, f) == 1 && !memcmp(c.magica, MAGICA, sizeof MAGICA) && c.driver == driver &&
      c.n <= ED_MAX && c.bytes <= ED_MAX_ARQ && (arq = malloc((size_t)c.bytes + 1)) != NULL)
    ok = fread(arq, 1, (size_t)c.bytes + 1, f) == c.bytes && somaBytes(arq, c.bytes) == c.soma;
  fclose(f);
  for (i = 0; ok && i < c.n; i++) {
    Item *t = &itens[nItens];
    memset(t, 0, sizeof *t);
    if (k + sizeof t->f > c.bytes) { ok = 0; break; }
    memcpy(&t->f, arq + k, sizeof t->f); k += sizeof t->f;
    if (!t->f.tam || t->f.tam > ED_MAX_UM || k + cheio(t->f.tam) > c.bytes) { ok = 0; break; }
    t->px = arq + k; k += cheio(t->f.tam);
    nItens++;
  }
  if (!ok) soltarTudo();
  return ok;
}

void efeitodisco_iniciar(const char *arquivo, void *(*achar)(const char *nome), int confia) {
  GLint n = 0;
  int leu = 0;
  soltarTudo();
  ligado = mudou = lidos = recusados = 0;
  if (!arquivo || !*arquivo || !achar || strlen(arquivo) + 8 > sizeof caminho) return;
  snprintf(caminho, sizeof caminho, "%s", arquivo);
  *(void **)&pegar = achar("glGetProgramBinary");
  if (!pegar) *(void **)&pegar = achar("glGetProgramBinaryOES");
  *(void **)&por = achar("glProgramBinary");
  if (!por) *(void **)&por = achar("glProgramBinaryOES");
  *(void **)&parametro = achar("glProgramParameteri");
  glGetIntegerv(ED_NFORMATOS, &n);
  limparErros();
  ligado = pegar && por && n > 0;
  driver = somaTexto(14695981039346656037ull, (const char *)glGetString(GL_VENDOR));
  driver = somaTexto(driver, (const char *)glGetString(GL_RENDERER));
  driver = somaTexto(driver, (const char *)glGetString(GL_VERSION));
  if (!confia) remove(caminho);
  else if (ligado) leu = ler();
  printf("[efeitos] disco: %s, %d programas guardados%s\n", ligado ? "ligado" : "sem suporte do driver",
         nItens, !confia ? " (sessao anterior caiu: recomeca do zero)" : leu ? "" : " (compila nesta abertura)");
  fflush(stdout);
}

static void tirar(int i) {
  if (itens[i].meu) free(itens[i].px);
  itens[i] = itens[--nItens];
}

unsigned efeitodisco_abrir(int modo, unsigned long long chave) {
  int i;
  for (i = 0; ligado && i < nItens; i++) {
    GLuint p;
    GLint ok = 0;
    if (itens[i].f.modo != (unsigned)modo || itens[i].f.chave != chave) continue;
    p = glCreateProgram();
    limparErros();
    por(p, itens[i].f.formato, itens[i].px, (GLsizei)itens[i].f.tam);
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    limparErros();
    if (ok) { itens[i].usado = 1; lidos++; return p; }
    glDeleteProgram(p);
    tirar(i);
    recusados++; mudou = 1;
    return 0;
  }
  return 0;
}

void efeitodisco_antes_do_link(unsigned prog) {
  if (ligado && parametro) { parametro(prog, ED_LEGIVEL, 1); limparErros(); }
}

void efeitodisco_guardar(unsigned prog, int modo, unsigned long long chave) {
  Item t;
  GLint tam = 0;
  GLsizei n = 0;
  GLenum formato = 0;
  int i;
  if (!ligado) return;
  for (i = 0; i < nItens; i++) if (itens[i].f.modo == (unsigned)modo) { tirar(i); break; }   // o shader mudou
  limparErros();
  glGetProgramiv(prog, ED_TAMANHO, &tam);
  if (nItens >= ED_MAX || tam <= 0 || tam > ED_MAX_UM) { limparErros(); return; }
  memset(&t, 0, sizeof t);
  if (!(t.px = calloc(1, cheio((unsigned)tam)))) return;
  pegar(prog, tam, &n, &formato, t.px);
  if (glGetError() != GL_NO_ERROR || n <= 0 || n > tam) { free(t.px); limparErros(); return; }
  t.f.chave = chave; t.f.modo = (unsigned)modo; t.f.formato = formato; t.f.tam = (unsigned)n;
  t.meu = t.usado = 1;
  itens[nItens++] = t;
  mudou = 1;
}

typedef struct { char caminho[700]; unsigned char *b; size_t n; } Gravar;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;   // duas gravacoes usam o mesmo arquivo provisorio
static void *gravar(void *u) {
  Gravar *g = u;
  char tmp[720];
  FILE *f;
  int ok = 0;
  snprintf(tmp, sizeof tmp, "%s.novo", g->caminho);
  pthread_mutex_lock(&trava);
  if ((f = fopen(tmp, "wb")) != NULL) {
    ok = fwrite(g->b, 1, g->n, f) == g->n;
    if (fclose(f) != 0) ok = 0;
    if (!ok || rename(tmp, g->caminho) != 0) { remove(tmp); ok = 0; }
  }
  pthread_mutex_unlock(&trava);
  printf("[efeitos] disco: %s (%zu KB)\n", ok ? "guardado" : "NAO guardado", g->n / 1024);
  fflush(stdout);
  free(g->b); free(g);
  return NULL;
}

// `tudo` 0 = sem os que esta sessao nao pediu: sao de um modo que o app deixou de ter.
static void levarAoDisco(int tudo) {
  Gravar *g;
  size_t n = sizeof(Cabeca);
  int i;
  if (!ligado || !mudou) return;
  mudou = 0;
  for (i = 0; i < nItens; i++) if (tudo || itens[i].usado) n += sizeof(Ficha) + cheio(itens[i].f.tam);
  if ((g = calloc(1, sizeof *g)) != NULL && (g->b = calloc(1, n)) != NULL) {
    Cabeca c;
    size_t k = sizeof c;
    pthread_t t;
    memset(&c, 0, sizeof c);
    memcpy(c.magica, MAGICA, sizeof MAGICA);
    for (i = 0; i < nItens; i++) if (tudo || itens[i].usado) {
      memcpy(g->b + k, &itens[i].f, sizeof(Ficha)); k += sizeof(Ficha);
      memcpy(g->b + k, itens[i].px, itens[i].f.tam); k += cheio(itens[i].f.tam);
      c.n++;
    }
    c.driver = driver; c.bytes = (unsigned)(n - sizeof c); c.soma = somaBytes(g->b + sizeof c, n - sizeof c);
    memcpy(g->b, &c, sizeof c);
    g->n = n;
    snprintf(g->caminho, sizeof g->caminho, "%s", caminho);
    if (pthread_create(&t, NULL, gravar, g) == 0) pthread_detach(t);
    else gravar(g);
    g = NULL;
  }
  free(g);
}

void efeitodisco_gravar(void) { levarAoDisco(1); }

void efeitodisco_fechar(void) {
  if (ligado) {
    printf("[efeitos] disco: %d carregados, %d recusados, %s\n", lidos, recusados, mudou ? "grava" : "nada a gravar");
    fflush(stdout);
  }
  levarAoDisco(0);
  soltarTudo();
  ligado = mudou = 0;
}
