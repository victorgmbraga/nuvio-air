#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
TMP="${TMPDIR:-/tmp}/nuvio-dts-ring-$$"
OUT="$TMP/dts_ring_queue"
INC="$TMP/inc"
mkdir -p "$INC/libavformat" "$INC/libavcodec" "$INC/libavutil" "$INC/libswresample"

cat > "$INC/libavutil/opt.h" <<'EOF'
#ifndef MOCK_OPT_H
#define MOCK_OPT_H
#include <stdint.h>
typedef struct AVChannelLayout { int nb_channels; } AVChannelLayout;
static inline int av_opt_set(void *o, const char *n, const char *v, int f) { (void)o;(void)n;(void)v;(void)f; return 0; }
static inline int av_opt_set_int(void *o, const char *n, int64_t v, int f) { (void)o;(void)n;(void)v;(void)f; return 0; }
static inline int av_opt_set_chlayout(void *o, const char *n, const AVChannelLayout *l, int f) { (void)o;(void)n;(void)l;(void)f; return 0; }
#endif
EOF

cat > "$INC/libavutil/channel_layout.h" <<'EOF'
#ifndef MOCK_CHLAYOUT_H
#define MOCK_CHLAYOUT_H
#include <libavutil/opt.h>
#include <stdio.h>
static inline void av_channel_layout_default(AVChannelLayout *l, int ch) { l->nb_channels = ch; }
static inline void av_channel_layout_uninit(AVChannelLayout *l) { l->nb_channels = 0; }
static inline int av_channel_layout_copy(AVChannelLayout *d, const AVChannelLayout *s) { *d = *s; return 0; }
static inline int av_channel_layout_compare(const AVChannelLayout *a, const AVChannelLayout *b) { return a->nb_channels != b->nb_channels; }
static inline int av_channel_layout_describe(const AVChannelLayout *l, char *b, size_t n) { return snprintf(b, n, "%dch", l->nb_channels); }
#endif
EOF

cat > "$INC/libavutil/audio_fifo.h" <<'EOF'
#ifndef MOCK_FIFO_H
#define MOCK_FIFO_H
#include <stdlib.h>
typedef struct AVAudioFifo { int dummy; } AVAudioFifo;
static inline AVAudioFifo *av_audio_fifo_alloc(int fmt, int ch, int nb) { (void)fmt;(void)ch;(void)nb; return calloc(1, sizeof(AVAudioFifo)); }
static inline void av_audio_fifo_free(AVAudioFifo *f) { if (f && f != (AVAudioFifo *)1) free(f); }
static inline int av_audio_fifo_size(AVAudioFifo *f) { (void)f; return g_fifo_size_fake; }
static inline int av_audio_fifo_read(AVAudioFifo *f, void **d, int n) { (void)f;(void)d; g_fifo_read_calls++; g_fifo_size_fake -= n; return n; }
static inline int av_audio_fifo_write(AVAudioFifo *f, void **d, int n) { (void)f;(void)d; g_fifo_size_fake += n; return n; }
#endif
EOF

cat > "$INC/libavutil/dovi_meta.h" <<'EOF'
#ifndef MOCK_DOVI_H
#define MOCK_DOVI_H
typedef struct AVDOVIDecoderConfigurationRecord { int dv_profile, el_present_flag, dv_bl_signal_compatibility_id; } AVDOVIDecoderConfigurationRecord;
#endif
EOF

cat > "$INC/libswresample/swresample.h" <<'EOF'
#ifndef MOCK_SWR_H
#define MOCK_SWR_H
#include <stdint.h>
#include <libavutil/channel_layout.h>
typedef struct SwrContext { int dummy; } SwrContext;
static inline int swr_alloc_set_opts2(SwrContext **s, const AVChannelLayout *o, int of, int orate, const AVChannelLayout *i, int ifmt, int irate, int lo, void *lc) {
  (void)o;(void)of;(void)orate;(void)i;(void)ifmt;(void)irate;(void)lo;(void)lc; *s = calloc(1, sizeof(SwrContext)); return 0;
}
static inline int swr_init(SwrContext *s) { (void)s; return 0; }
static inline void swr_free(SwrContext **s) { if (*s) { free(*s); *s = NULL; } }
static inline int64_t swr_get_delay(SwrContext *s, int64_t b) { (void)s;(void)b; return 0; }
static inline int swr_convert(SwrContext *s, uint8_t **o, int oc, const uint8_t **i, int ic) { (void)s;(void)o;(void)oc;(void)i; return ic; }
#endif
EOF

cat > "$INC/libavcodec/avcodec.h" <<'EOF'
#ifndef MOCK_AVCODEC_H
#define MOCK_AVCODEC_H
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <libavutil/channel_layout.h>

#define AVERROR(e) (-(e))
#define AVERROR_EOF (-541478725)
#define AVERROR_EXIT (-1414092869)
#define AV_NOPTS_VALUE ((int64_t)UINT64_C(0x8000000000000000))
#define AV_TIME_BASE 1000000
#define AV_TIME_BASE_Q ((AVRational){1, 1000000})
#define AV_INPUT_BUFFER_PADDING_SIZE 64
#define AV_LOG_ERROR 16
#define AV_SAMPLE_FMT_FLTP 8
#define AV_PKT_FLAG_KEY 1
#define AV_CODEC_FLAG_GLOBAL_HEADER (1 << 22)
#define AV_PROFILE_AAC_LOW 1
#define AV_ROUND_UP 3
#define AV_ROUND_NEAR_INF 5
#define AV_DISPOSITION_ATTACHED_PIC 0x0400
#define AVDISCARD_ALL 48
#define AVSEEK_FLAG_BACKWARD 1
#define AVINDEX_KEYFRAME 1
#define AVFMT_AVOID_NEG_TS_DISABLED 0
#define MKTAG(a,b,c,d) ((uint32_t)((a) | ((b)<<8) | ((c)<<16) | ((d)<<24)))

enum AVCodecID { AV_CODEC_ID_HEVC = 1, AV_CODEC_ID_H264, AV_CODEC_ID_DTS, AV_CODEC_ID_TRUEHD, AV_CODEC_ID_MLP, AV_CODEC_ID_AC3, AV_CODEC_ID_AAC };
enum AVMediaType { AVMEDIA_TYPE_VIDEO = 0, AVMEDIA_TYPE_AUDIO = 1 };
enum AVPacketSideDataType { AV_PKT_DATA_ENCRYPTION_INIT_INFO = 1, AV_PKT_DATA_DOVI_CONF, AV_PKT_DATA_MASTERING_DISPLAY_METADATA, AV_PKT_DATA_CONTENT_LIGHT_LEVEL };
enum AVColorTransferCharacteristic { AVCOL_TRC_UNSPECIFIED = 2, AVCOL_TRC_SMPTE2084 = 16, AVCOL_TRC_ARIB_STD_B67 = 18 };

typedef struct AVRational { int num, den; } AVRational;
typedef struct AVDictionary { int dummy; } AVDictionary;
typedef struct AVDictionaryEntry { const char *key, *value; } AVDictionaryEntry;
typedef struct AVPacketSideData { enum AVPacketSideDataType type; uint8_t *data; size_t size; } AVPacketSideData;
typedef struct AVBufferRef { uint8_t *data; size_t size; } AVBufferRef;
typedef struct AVPacket { AVBufferRef *buf; uint8_t *data; int size, stream_index, flags; int64_t pts, dts, duration; } AVPacket;
typedef struct AVFrame { uint8_t *data[8]; uint8_t **extended_data; int format, sample_rate, nb_samples; int64_t pts, best_effort_timestamp; AVChannelLayout ch_layout; } AVFrame;
typedef struct AVCodecParameters { enum AVMediaType codec_type; enum AVCodecID codec_id; uint32_t codec_tag; int width, height, sample_rate, extradata_size; uint8_t *extradata; enum AVColorTransferCharacteristic color_trc; AVChannelLayout ch_layout; AVPacketSideData *coded_side_data; int nb_coded_side_data; } AVCodecParameters;
typedef struct AVCodec { enum AVCodecID id; } AVCodec;
typedef struct AVCodecContext { void *priv_data; AVRational pkt_timebase, time_base; AVChannelLayout ch_layout; int sample_rate, sample_fmt, profile, flags, frame_size; int64_t bit_rate; } AVCodecContext;

static inline double av_q2d(AVRational a) { return a.den ? (double)a.num / (double)a.den : 0.0; }
static inline AVRational av_inv_q(AVRational a) { return (AVRational){ a.den, a.num }; }
static inline int64_t av_rescale_q(int64_t a, AVRational bq, AVRational cq) { (void)bq;(void)cq; return a; }
static inline int64_t av_rescale_rnd(int64_t a, int64_t b, int64_t c, int r) { (void)r; return c ? (a * b) / c : 0; }
static inline void *av_malloc(size_t s) { return malloc(s); }
static inline void *av_memdup(const void *p, size_t s) { void *r = malloc(s); if (r) memcpy(r, p, s); return r; }
static inline void av_free(void *p) { free(p); }
static inline void av_freep(void *p) { void **pp = p; if (pp && *pp) { free(*pp); *pp = NULL; } }
static inline void av_strerror(int e, char *b, size_t n) { snprintf(b, n, "err %d", e); }
static inline void av_log_set_callback(void (*cb)(void *, int, const char *, va_list)) { (void)cb; }
static inline AVPacket *av_packet_alloc(void) { return calloc(1, sizeof(AVPacket)); }
static inline void av_packet_free(AVPacket **p) { if (p && *p) { free(*p); *p = NULL; } }
static inline void av_packet_unref(AVPacket *p) { if (p) memset(p, 0, sizeof *p); }
static inline void av_packet_move_ref(AVPacket *d, AVPacket *s) { *d = *s; memset(s, 0, sizeof *s); }
static inline AVPacket *av_packet_clone(const AVPacket *s) { AVPacket *p = calloc(1, sizeof *p); if (p) *p = *s; return p; }
static inline void av_packet_rescale_ts(AVPacket *p, AVRational a, AVRational b) { (void)p;(void)a;(void)b; }
static inline AVBufferRef *av_buffer_create(uint8_t *d, size_t s, void (*f)(void *, uint8_t *), void *o, int fl) {
  (void)f;(void)o;(void)fl; AVBufferRef *b = calloc(1, sizeof *b); if (b) { b->data = d; b->size = s; } return b;
}
static inline void av_buffer_default_free(void *o, uint8_t *d) { (void)o; free(d); }
static inline void av_buffer_unref(AVBufferRef **b) { if (b && *b) { free((*b)->data); free(*b); *b = NULL; } }
static inline AVFrame *av_frame_alloc(void) { AVFrame *f = calloc(1, sizeof *f); if (f) f->extended_data = f->data; return f; }
static inline void av_frame_unref(AVFrame *f) { if (f) { free(f->data[0]); memset(f, 0, sizeof *f); f->extended_data = f->data; } }
static inline void av_frame_free(AVFrame **f) { if (f && *f) { av_frame_unref(*f); free(*f); *f = NULL; } }
static inline int av_frame_get_buffer(AVFrame *f, int a) {
  (void)a; g_frame_get_buffer_calls++; f->data[0] = calloc(1, 65536); f->extended_data = f->data; return f->data[0] ? 0 : -1;
}
static inline int av_frame_make_writable(AVFrame *f) { (void)f; g_frame_make_writable_calls++; return 0; }
static inline int av_samples_alloc_array_and_samples(uint8_t ***data, int *ls, int ch, int nb, int fmt, int al) {
  (void)ls;(void)fmt;(void)al; g_samples_allocs++;
  uint8_t **arr = calloc((size_t)ch, sizeof(uint8_t *));
  uint8_t *blk = calloc((size_t)ch * (size_t)nb, sizeof(float));
  for (int i = 0; i < ch; i++) arr[i] = blk + (size_t)i * (size_t)nb * sizeof(float);
  *data = arr; return 0;
}
static inline int av_samples_set_silence(uint8_t **d, int off, int nb, int ch, int fmt) {
  (void)d;(void)ch;(void)fmt; g_silence_calls++; g_silence_last_offset = off; g_silence_last_count = nb; return 0;
}
static inline AVCodecParameters *avcodec_parameters_alloc(void) { return calloc(1, sizeof(AVCodecParameters)); }
static inline void avcodec_parameters_free(AVCodecParameters **p) { if (p && *p) { free(*p); *p = NULL; } }
static inline int avcodec_parameters_copy(AVCodecParameters *d, const AVCodecParameters *s) { *d = *s; return 0; }
static inline int avcodec_parameters_to_context(AVCodecContext *c, const AVCodecParameters *p) { (void)c;(void)p; return 0; }
static inline int avcodec_parameters_from_context(AVCodecParameters *p, const AVCodecContext *c) { (void)p;(void)c; return 0; }
static inline const AVCodec *avcodec_find_decoder(enum AVCodecID id) { (void)id; return NULL; }
static inline const AVCodec *avcodec_find_encoder(enum AVCodecID id) { (void)id; return NULL; }
static inline AVCodecContext *avcodec_alloc_context3(const AVCodec *c) { (void)c; return calloc(1, sizeof(AVCodecContext)); }
static inline void avcodec_free_context(AVCodecContext **c) { if (c && *c) { free(*c); *c = NULL; } }
static inline int avcodec_open2(AVCodecContext *c, const AVCodec *k, AVDictionary **o) { (void)c;(void)k;(void)o; return 0; }
static inline int avcodec_send_packet(AVCodecContext *c, const AVPacket *p) { (void)c;(void)p; return 0; }
static inline int avcodec_receive_frame(AVCodecContext *c, AVFrame *f) { (void)c;(void)f; return AVERROR(EAGAIN); }
static inline int avcodec_send_frame(AVCodecContext *c, const AVFrame *f) { (void)c;(void)f; return 0; }
static inline int avcodec_receive_packet(AVCodecContext *c, AVPacket *p) { (void)c;(void)p; return AVERROR(EAGAIN); }
static inline const char *avcodec_get_name(enum AVCodecID id) { (void)id; return "mock"; }
static inline const char *avcodec_profile_name(enum AVCodecID id, int p) { (void)id;(void)p; return NULL; }
static inline const AVPacketSideData *av_packet_side_data_get(const AVPacketSideData *s, int n, enum AVPacketSideDataType t) { (void)s;(void)n;(void)t; return NULL; }
static inline void av_packet_side_data_free(AVPacketSideData **s, int *n) { (void)s; *n = 0; }
static inline AVPacketSideData *av_packet_side_data_add(AVPacketSideData **s, int *n, enum AVPacketSideDataType t, void *d, size_t sz, int f) { (void)s;(void)n;(void)t;(void)d;(void)sz;(void)f; return NULL; }
static inline AVDictionaryEntry *av_dict_get(const AVDictionary *m, const char *k, const AVDictionaryEntry *p, int f) { (void)m;(void)k;(void)p;(void)f; return NULL; }
static inline int av_dict_set(AVDictionary **m, const char *k, const char *v, int f) { (void)m;(void)k;(void)v;(void)f; return 0; }
static inline void av_dict_free(AVDictionary **m) { (void)m; }
#endif
EOF

cat > "$INC/libavformat/avformat.h" <<'EOF'
#ifndef MOCK_AVFORMAT_H
#define MOCK_AVFORMAT_H
#include <libavcodec/avcodec.h>
typedef struct AVIOContext { unsigned char *buffer; int error, eof_reached; } AVIOContext;
typedef struct AVInputFormat { const char *name; } AVInputFormat;
typedef struct AVStream { int index, disposition, discard; AVCodecParameters *codecpar; AVRational time_base, avg_frame_rate, r_frame_rate; AVDictionary *metadata; int64_t start_time; } AVStream;
typedef struct AVFormatContext { AVInputFormat *iformat; unsigned nb_streams; AVStream **streams; int64_t duration, start_time, output_ts_offset; int avoid_negative_ts; AVIOContext *pb; void *priv_data; } AVFormatContext;
typedef struct AVIndexEntry { int64_t timestamp; int flags; } AVIndexEntry;
static inline const void *av_guess_format(const char *s, const char *f, const char *m) { (void)s;(void)f;(void)m; return NULL; }
static inline int avformat_seek_file(AVFormatContext *s, int i, int64_t a, int64_t b, int64_t c, int f) { (void)s;(void)i;(void)a;(void)b;(void)c;(void)f; return 0; }
static inline int avformat_index_get_entries_count(const AVStream *s) { (void)s; return 0; }
static inline const AVIndexEntry *avformat_index_get_entry(const AVStream *s, int i) { (void)s;(void)i; return NULL; }
static inline int avformat_alloc_output_context2(AVFormatContext **c, void *o, const char *f, const char *n) { (void)c;(void)o;(void)f;(void)n; return -1; }
static inline AVStream *avformat_new_stream(AVFormatContext *c, const AVCodec *k) { (void)c;(void)k; return NULL; }
static inline AVIOContext *avio_alloc_context(unsigned char *b, int bs, int wf, void *op, int (*r)(void*,uint8_t*,int), int (*w)(void*,const uint8_t*,int), int64_t (*s)(void*,int64_t,int)) { (void)b;(void)bs;(void)wf;(void)op;(void)r;(void)w;(void)s; return NULL; }
static inline void avio_flush(AVIOContext *s) { (void)s; }
static inline void avio_context_free(AVIOContext **s) { (void)s; }
static inline void avformat_free_context(AVFormatContext *s) { (void)s; }
static inline int avformat_write_header(AVFormatContext *s, AVDictionary **o) { (void)s;(void)o; return 0; }
static inline int av_write_trailer(AVFormatContext *s) { (void)s; return 0; }
static inline int av_interleaved_write_frame(AVFormatContext *s, AVPacket *p) { (void)s;(void)p; return 0; }
static inline int av_write_frame(AVFormatContext *s, AVPacket *p) { (void)s;(void)p; return 0; }
static inline int av_read_frame(AVFormatContext *s, AVPacket *p) { (void)s;(void)p; return AVERROR_EOF; }
#endif
EOF

cc -O1 -g -Wall -Wextra -I"$INC" -Isrc tests/dts_ring_queue.c src/dts/dts_engine.c src/audsync.c \
  -lpthread -lm -o "$OUT"
"$OUT"
rm -rf "$TMP"
