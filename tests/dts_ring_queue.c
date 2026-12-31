// Regressao da fila circular Q, buffer de resample persistente e encodeReady
// diretamente sobre src/dts/dts_remux.c (compilado com stubs minimos de FFmpeg).
//   bash tests/dts_ring_queue.sh
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NV_DTS_FFMPEG 1
#define NV_DTS_REMUX_TEST 1

// Contadores para verificar reutilizacao de buffers e silence parcial.
static int g_samples_allocs;
static int g_silence_calls;
static int g_silence_last_offset;
static int g_silence_last_count;
static int g_frame_get_buffer_calls;
static int g_frame_make_writable_calls;
static int g_fifo_size_fake;
static int g_fifo_read_calls;

#include "../src/dts/dts_remux.c"

int main(void) {
  // 1. Ring buffer Q: push, wrap-around com head > 0, crescimento 64->128->256,
  //    preservacao estrita de ordem FIFO, qAt(), e contabilidade de gQueued.
  Q q = {0};
  atomic_store(&gQueued, 0);

  // Enche 50 pacotes e remove 40 -> head = 40, n = 10, cap = 64
  for (int i = 0; i < 50; i++) {
    AVPacket *p = av_packet_alloc();
    p->size = 100 + i;
    p->pts = i;
    assert(qPush(&q, p, i / 10, 1) == 0);
  }
  assert(q.n == 50 && q.cap == 64 && q.head == 0);
  for (int i = 0; i < 40; i++) {
    AVPacket *p = qPop(&q);
    assert(p->pts == i && p->size == 100 + i);
    av_packet_free(&p);
  }
  assert(q.n == 10 && q.head == 40);

  // Empurra mais 200 pacotes -> forca wrap-around (40..63, 0..39) e dois grows (64->128->256)
  for (int i = 50; i < 250; i++) {
    AVPacket *p = av_packet_alloc();
    p->size = 100 + i;
    p->pts = i;
    assert(qPush(&q, p, i / 10, 1) == 0);
  }
  assert(q.n == 210 && q.cap == 256);

  // Verifica qAt() em toda a fila sem alterar nada
  for (int i = 0; i < q.n; i++) {
    QPkt *it = qAt(&q, i);
    assert(it->p->pts == 40 + i);
    assert(it->seg == (40 + i) / 10);
  }

  // Remove 150 pacotes em ordem FIFO exata
  for (int i = 40; i < 190; i++) {
    AVPacket *p = qPop(&q);
    assert(p->pts == i);
    av_packet_free(&p);
  }
  assert(q.n == 60 && q.head == 150);

  // qClear() limpa o restante e zera gQueued sem vazamento
  qClear(&q);
  assert(q.n == 0 && q.head == 0 && q.bytes == 0);
  assert(atomic_load(&gQueued) == 0);
  free(q.v);

  // 2. Buffer de resample persistente (ensureResampleBuf) reutiliza alocacao.
  DtsRemux src = {0};
  src.info.out_channels = 6;
  DtsRemuxGen g = {0};
  g.src = &src;
  g.frame = 1536;
  g.ef = av_frame_alloc();
  g.op = av_packet_alloc();
  g.fifo = (AVAudioFifo *)1;
  g.enc = calloc(1, sizeof *g.enc);
  assert(g.ef && g.op && g.enc);

  g_samples_allocs = 0;
  for (int i = 0; i < 500; i++) {
    assert(ensureResampleBuf(&g, 6, 2048) == 0);
  }
  assert(g_samples_allocs == 1); // 1 alocacao para 500 chamadas!
  // Cresce sob demanda quando cap > 4096
  assert(ensureResampleBuf(&g, 6, 8192) == 0);
  assert(g_samples_allocs == 2);

  // 3. encodeReady: reutiliza AVFrame (make_writable) e so zera silencio quando take < frame.
  char err[64] = "";
  g_frame_get_buffer_calls = 0;
  g_frame_make_writable_calls = 0;
  g_silence_calls = 0;
  g_fifo_size_fake = 1536 * 3; // 3 frames cheios
  assert(encodeReady(&g, 0, err, sizeof err) == 0);
  assert(g_frame_get_buffer_calls == 1);    // alocou 1 vez
  assert(g_frame_make_writable_calls == 2); // reutilizou 2 vezes
  assert(g_silence_calls == 0);             // 0 chamadas a set_silence em frames cheios!

  // Frame parcial no final (take = 500 < 1536): silencio apenas em [500..1536)
  g_fifo_size_fake = 500;
  assert(encodeReady(&g, 1, err, sizeof err) == 0);
  assert(g_frame_get_buffer_calls == 1);
  assert(g_frame_make_writable_calls == 3);
  assert(g_silence_calls == 1);
  assert(g_silence_last_offset == 500 && g_silence_last_count == 1536 - 500);

  if (g.rsBuf) { av_freep(&g.rsBuf[0]); av_freep(&g.rsBuf); }
  if (g.silBuf) { av_freep(&g.silBuf[0]); av_freep(&g.silBuf); }
  av_frame_free(&g.ef);
  av_packet_free(&g.op);
  free(g.enc);
  puts("dts_ring_queue: ok");
  return 0;
}
