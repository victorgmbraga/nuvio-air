// REPOUSO: COM A TELA PARADA, O APP DESENHA MENOS.
//
// O laco de main.c redesenhava a tela inteira a cada quadro mesmo quando nada
// mudava. MEDIDO: na pagina do titulo parada, 240 de 240 quadros saiam identicos ao
// anterior; numa fileira, todos, um segundo depois da ultima tecla. Era GPU e
// energia gastas para pintar a mesma imagem 60 vezes por segundo.
//
// COMO SABE QUE NADA MUDOU. gfx.c resume num numero tudo o que o quadro mandou a
// GPU (gfx_digital_colher). Numero igual ao do quadro anterior, sem textura nem texto
// novos = a mesma tela. Depois de REPOUSO_DEPOIS_MS assim, e sem tecla nesse tempo, o
// laco passa a desenhar um quadro a cada REPOUSO_MS.
//
// NUNCA PARA DE VEZ, e por isso nao ha tela presa: o que mudar sem passar pelo
// numero aparece em ate REPOUSO_MS, e qualquer mudanca vista devolve o ritmo cheio no
// quadro seguinte. Um evento (tecla, janela) acorda na hora.
//
// OS MEDIDORES NAO VEEM LENTIDAO. A escada de efeitos (gpunivel.h) e o vigia do 4K
// (resolucao.h) leem o FPS da cena parada para saber se a TV aguenta. Um quadro que
// esperou vale os quadros que teriam saido no lugar dele, no ritmo medido logo antes de
// descansar (repouso_vale). E numa TV que nao passa de 45 quadros por segundo nem
// parada, o app continua em ritmo cheio e as medidas sao as de sempre. Passou uma vez,
// vale ate a proxima tecla: com o protetor de tela da TV por cima, a GPU dividida derruba
// o app para 19 por segundo, e sem isto o minuto do relogio o acordava de vez.
#ifndef NV_REPOUSO_H
#define NV_REPOUSO_H

#define REPOUSO_DEPOIS_MS 1500u   // parado por este tempo antes de descansar
#define REPOUSO_MS          83u   // um quadro a cada 5 de 60 Hz
#define REPOUSO_PASSO_MS     4u   // de quanto em quanto a espera olha os eventos
#define REPOUSO_FLUIDO_MS (1000.0 / 45.0)   // media maxima; 45 e nao 55 por causa das TVs a 50 Hz

typedef struct {
  unsigned digital;    // o numero do ultimo quadro
  unsigned desde;      // ms do ultimo quadro diferente, ou do ultimo evento
  unsigned desenhou;   // ms em que o ultimo quadro comecou
  double   soma;       // duracao dos quadros iguais em ritmo cheio, ms
  int      n;          // quantos foram
  int      parado;     // 1 = o proximo quadro espera (main.c decide)
  int      fluido;     // 1 = desde a ultima tecla, a TV ja passou no teste da media
} Repouso;

// Quadro diferente: ritmo cheio, e a contagem recomeca.
static inline void repouso_acorda(Repouso *r, unsigned agora) {
  r->desde = agora; r->soma = 0.0; r->n = 0; r->parado = 0;
}
// Evento (tecla, janela): idem, e a TV e medida de novo.
static inline void repouso_evento(Repouso *r, unsigned agora) {
  repouso_acorda(r, agora); r->fluido = 0;
}

// Depois de desenhar. `mudou` = textura ou texto novos neste quadro; `dtms` = a duracao
// dele, ou < 0 se ela inclui uma espera; `limiteMs` = a duracao media que ainda conta
// como fluida. Devolve 1 quando ja pode descansar.
static inline int repouso_quadro(Repouso *r, unsigned inicio, unsigned digital, int mudou,
                                 double dtms, double limiteMs) {
  r->desenhou = inicio;
  if (mudou || digital != r->digital) {
    r->digital = digital;
    repouso_acorda(r, inicio);
    return 0;
  }
  if (dtms >= 0.0) { r->soma += dtms; r->n++; }
  if (inicio - r->desde < REPOUSO_DEPOIS_MS) return 0;
  if (r->soma <= r->n * limiteMs) r->fluido = 1;
  return r->fluido;
}

// Quantos quadros do ritmo cheio cabem num quadro que durou `dtms` por ter esperado.
static inline double repouso_vale(const Repouso *r, double dtms) {
  return r->n && r->soma > 0.0 ? dtms * r->n / r->soma : 1.0;
}

// Quanto falta para o proximo quadro, em ms. 0 = desenhe agora.
static inline unsigned repouso_falta(const Repouso *r, unsigned agora) {
  unsigned passou = agora - r->desenhou;
  return r->parado && passou < REPOUSO_MS ? REPOUSO_MS - passou : 0u;
}
#endif
