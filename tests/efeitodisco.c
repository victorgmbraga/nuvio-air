// EFEITOS PRONTOS EM DISCO (efeitodisco.h), com um GL de mentira: o que e gravado volta igual, e
// nada que nao seja deste driver, deste codigo e deste conteudo e aceito. O caminho com um GL de
// verdade esta em tests/efeitos_enxutos.sh.
//   bash tests/efeitodisco.sh
#include "efeitodisco.h"
#include "gl_compat.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// --- o driver: cada programa e um numero; o "binario" dele e um texto com o modo repetido
static const char *versao = "OpenGL ES 3.2 v1.r48p0";
static int formatos = 1, recusa = -1, prontos, apagados, pediuLegivel;
static GLuint proximo = 1;
static struct { int ok; char cont[80]; } P[4096];
const GLubyte *glGetString(GLenum n) { return (const GLubyte *)(n == GL_VERSION ? versao : n == GL_VENDOR ? "ARM" : "Mali-G51"); }
void glGetIntegerv(GLenum n, GLint *v) { if (n == 0x87FE) *v = formatos; }
GLenum glGetError(void) { return GL_NO_ERROR; }
GLuint glCreateProgram(void) { assert(proximo < 4096); return proximo++; }
void glDeleteProgram(GLuint p) { (void)p; apagados++; }
void glGetProgramiv(GLuint p, GLenum n, GLint *v) { *v = n == GL_LINK_STATUS ? P[p].ok : n == 0x8741 ? (GLint)strlen(P[p].cont) : 0; }
static void pegar(GLuint p, GLsizei max, GLsizei *n, GLenum *f, void *b) { *n = (GLsizei)strlen(P[p].cont); assert(*n <= max); *f = 0x8F61; memcpy(b, P[p].cont, (size_t)*n); }
static void por(GLuint p, GLenum f, const void *b, GLsizei n) {
  assert(f == 0x8F61 && n < 80);
  memcpy(P[p].cont, b, (size_t)n); P[p].cont[n] = 0;
  P[p].ok = atoi(P[p].cont) != recusa; prontos += P[p].ok;
}
static void parametro(GLuint p, GLenum n, GLint v) { (void)p; assert(n == 0x8257 && v == 1); pediuLegivel++; }
static void *achar(const char *n) {
  if (!strcmp(n, "glGetProgramBinary")) return (void *)pegar;
  if (!strcmp(n, "glProgramBinary")) return (void *)por;
  return !strcmp(n, "glProgramParameteri") ? (void *)parametro : NULL;
}
static void *nada(const char *n) { (void)n; return NULL; }

static char arq[600];
enum { N = 52 };
static const char *codigo = "void main(){}";
static unsigned long long chave(int m) { char fs[80]; snprintf(fs, sizeof fs, "%s // %d", m == 7 ? codigo : "x", m); return efeitodisco_chave("vs", fs); }
// O "binario" de um modo: um tamanho para cada um, para o alinhamento do arquivo contar.
static const char *corpo(int m) { static char q[80]; snprintf(q, sizeof q, "%d %.*s", m, m, "----------------------------------------------------"); return q; }
static GLuint compilar(int m) {
  GLuint p = glCreateProgram();
  efeitodisco_antes_do_link(p);
  P[p].ok = 1; snprintf(P[p].cont, sizeof P[p].cont, "%s", corpo(m));
  efeitodisco_guardar(p, m, chave(m));
  return p;
}
// Uma abertura do app: para cada modo tenta o disco e, se nao ha, compila. Devolve quantos compilou.
static int abertura(int confia) {
  int m, c = 0;
  efeitodisco_iniciar(arq, achar, confia);
  for (m = 0; m < N; m++) {
    GLuint p = efeitodisco_abrir(m, chave(m));
    if (!p) { c++; p = compilar(m); }
    assert(P[p].ok && !strcmp(P[p].cont, corpo(m)));   // o programa certo, com o conteudo inteiro
  }
  efeitodisco_fechar();
  usleep(60000);   // o fio que grava
  return c;
}
// Uma sessao curta: pede so os modos de `de` a `ate`, grava o que tem e o app morre sem chegar ao fim
// (a proxima abertura comeca de efeitodisco_iniciar, sem efeitodisco_fechar). Devolve quantos compilou.
static int curta(int de, int ate) {
  int m, c = 0;
  efeitodisco_iniciar(arq, achar, 1);
  for (m = de; m < ate; m++) if (!efeitodisco_abrir(m, chave(m))) { c++; compilar(m); }
  efeitodisco_gravar();
  efeitodisco_gravar();   // sem nada novo, nao faz nada
  usleep(60000);
  return c;
}
static void estragar(long onde, int corta) {
  FILE *f = fopen(arq, "r+b");
  long n;
  assert(f);
  fseek(f, 0, SEEK_END); n = ftell(f);
  if (corta) assert(!ftruncate(fileno(f), n - corta));
  else { int b; fseek(f, onde < 0 ? n + onde : onde, SEEK_SET); b = fgetc(f); fseek(f, -1, SEEK_CUR); fputc(b ^ 1, f); }
  fclose(f);
}

int main(int argc, char **argv) {
  assert(argc == 2);
  snprintf(arq, sizeof arq, "%s/efeitos.bin", argv[1]);
  assert(abertura(1) == N && pediuLegivel == N && !access(arq, R_OK));   // a primeira compila e guarda
  assert(abertura(1) == 0 && prontos == N);                              // as outras so carregam
  assert(abertura(1) == 0);
  codigo = "void main(){ novo }";                                        // mudou um shader: so ele
  assert(abertura(1) == 1 && abertura(1) == 0);
  versao = "OpenGL ES 3.2 v1.r52p0";                                     // a TV atualizou o driver: todos
  assert(abertura(1) == N && abertura(1) == 0);
  recusa = 11;                                                           // o driver recusa um: so ele
  assert(abertura(1) == 1 && apagados >= 1);
  recusa = -1; assert(abertura(1) == 0);
  estragar(-3, 0); assert(abertura(1) == N && abertura(1) == 0);         // um bit trocado no conteudo
  estragar(40, 0); assert(abertura(1) == N && abertura(1) == 0);         // ou numa ficha
  estragar(28, 0); assert(abertura(1) == N && abertura(1) == 0);         // ou no tamanho
  estragar(0, 9);  assert(abertura(1) == N && abertura(1) == 0);         // gravacao cortada
  assert(abertura(0) == N && abertura(1) == 0);                          // a sessao anterior caiu
  assert(!remove(arq) && curta(0, 12) == 12 && curta(0, 12) == 0);       // sessoes curtas vao somando
  assert(curta(10, 30) == 18 && curta(0, 30) == 0);                      // e nenhuma perde o que nao pediu
  codigo = "void main(){ outro }"; assert(curta(7, 8) == 1);             // troca a ficha velha, nao soma
  assert(abertura(1) == N - 30 && abertura(1) == 0);
  formatos = 0; assert(abertura(1) == N && abertura(1) == N); formatos = 1;   // driver sem formato de binario
  efeitodisco_iniciar(arq, nada, 1); assert(!efeitodisco_abrir(1, chave(1))); efeitodisco_fechar();
  efeitodisco_iniciar("", achar, 1); assert(!efeitodisco_abrir(1, chave(1))); efeitodisco_fechar();
  assert(efeitodisco_chave("ab", "c") != efeitodisco_chave("a", "bc"));
  puts("PASS: efeitos em disco");
  return 0;
}
