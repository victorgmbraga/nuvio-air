# Dependencias estaticas do .tpk. Roda DENTRO de nuvio-tpk-sdk (tools/tpk/Dockerfile),
# com o cache montado em /w e os fontes em /w/src (tools/tpk.sh baixa).
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -e
P=/w/prefix; mkdir -p $P
HOST=
# Autoconf must not try to execute ARM32 probes on the ARM64 build host.
[ "${NUVIO_TPK_CROSS:-0}" != 1 ] || HOST=--host=arm-linux-gnueabi
cd /w/src/SDL2-2.30.9
[ -f $P/lib/libSDL2.a ] || { ./configure $HOST -q --prefix=$P --enable-static --disable-shared --disable-audio --disable-video-x11 --disable-video-wayland --disable-video-kmsdrm --disable-video-vulkan --disable-video-opengl --disable-video-opengles --disable-joystick --disable-haptic --disable-sensor --disable-hidapi --disable-pulseaudio --disable-alsa --disable-dbus --disable-ime --disable-ibus --disable-fcitx --disable-libudev --disable-video-rpi --disable-render --disable-sndio --disable-pipewire --disable-jack --disable-esd --disable-arts --disable-nas --disable-oss && make -j6 >/dev/null && make install >/dev/null; } || exit 1
export PKG_CONFIG_PATH=$P/lib/pkgconfig PATH=$P/bin:$PATH
# libwebp ESTATICA: o Tizen nao expoe libwebp a apps, entao o dlopen do webp.c
# falha na TV e, sem WebP no SDL_image, toda arte .webp sumia (logs de 28/09).
cd /w/src/libwebp-1.4.0
[ -f $P/lib/libwebp.a ] || { ./configure $HOST -q --prefix=$P --enable-static --disable-shared --enable-libwebpdemux --disable-libwebpmux --disable-libwebpdecoder --disable-gl --disable-sdl --disable-png --disable-jpeg --disable-tiff --disable-gif --disable-wic && make -j6 >/dev/null && make install >/dev/null; } || exit 1
# libjpeg-turbo ESTATICA: a S95D (Tizen 9) tambem nao expoe a libjpeg, e sem ela toda arte
# JPEG abria pelo stb_image do SDL_image, em tamanho cheio. Compilada a mao porque a imagem
# nao tem cmake. Versao e ABI do cabecalho em src/vendor/jpeg62. THREAD_LOCAL vazio: a
# libnuvio.so do 4/5 nao pode ter TLS, e as duas variaveis so guardam "tem NEON".
J=/w/src/libjpeg-turbo-2.1.5.1
if [ ! -f $P/lib/libjpeg.a ]; then
  rm -rf $TMPDIR/jpg; mkdir -p $TMPDIR/jpg && cd $TMPDIR/jpg
  cat > jconfig.h <<H
#define JPEG_LIB_VERSION 62
#define LIBJPEG_TURBO_VERSION 2.1.5.1
#define LIBJPEG_TURBO_VERSION_NUMBER 2001005
#define C_ARITH_CODING_SUPPORTED 1
#define D_ARITH_CODING_SUPPORTED 1
#define MEM_SRCDST_SUPPORTED 1
#define BITS_IN_JSAMPLE 8
H
  cat > jconfigint.h <<H
#define BUILD "nuvio"
#define INLINE inline __attribute__((always_inline))
#define THREAD_LOCAL
#define PACKAGE_NAME "libjpeg-turbo"
#define VERSION "2.1.5.1"
#define SIZEOF_SIZE_T __SIZEOF_SIZE_T__
#define HAVE_BUILTIN_CTZL 1
#define FALLTHROUGH __attribute__((fallthrough));
H
  sed 's/@COPYRIGHT_YEAR@/1991-2023/' $J/jversion.h.in > jversion.h
  L=$(sed -n '/^set(JPEG_SOURCES/,/)/p' $J/CMakeLists.txt | grep -oE 'j[a-z0-9]+\.c')
  L="$L jaricom.c jcarith.c jdarith.c"
  if gcc $CFLAGS -dM -E - </dev/null | grep -q __ARM_NEON; then
    echo '#define WITH_SIMD 1' >> jconfig.h
    # O gcc 8 da imagem nao tem todos os intrinsics que o modo completo pede: como no
    # CMake deles, ele fica com o assembly (jsimd_neon.S) mais estes arquivos.
    grep -v cmakedefine $J/simd/arm/neon-compat.h.in > neon-compat.h
    for f in jcgray jcphuff jcsample jdmerge jdsample jfdctfst jidctred jquanti; do L="$L simd/arm/$f-neon.c"; done
    L="$L simd/arm/aarch32/jchuff-neon.c simd/arm/jdcolor-neon.c simd/arm/jfdctint-neon.c simd/arm/aarch32/jsimd_neon.S simd/arm/aarch32/jsimd.c"
  else
    L="$L jsimd_none.c"
  fi
  for f in $L; do echo $f; done | xargs -P 4 -I{} sh -c 'gcc $CFLAGS -O3 -I. -I'$J' -I'$J'/simd -I'$J'/simd/arm -c '$J'/{} -o $(echo {} | tr / _).o' || exit 1
  ar rcs $P/lib/libjpeg.a *.o
fi
cd /w/src/SDL2_image-2.8.2
# O carimbo diz que esta copia ja tem WebP; a antiga (sem) e refeita.
[ -f $P/lib/libSDL2_image.a ] && [ -f $P/lib/.sdlimage-webp ] || { make distclean >/dev/null 2>&1; ./configure $HOST -q --prefix=$P --enable-static --disable-shared --enable-stb-image --disable-jpg-shared --disable-png-shared --enable-webp --disable-webp-shared --disable-avif --disable-jxl --disable-tif --disable-qoi && make -j6 >/dev/null && make install >/dev/null && touch $P/lib/.sdlimage-webp; } || exit 1
# FreeType UNICO (#ass-tpk): o libass e o SDL2_ttf usam a MESMA FreeType, estatica.
# Com a embutida do SDL2_ttf (--enable-freetype-builtin) a libnuvio.so teria duas
# copias dos simbolos FT_* no link e o libass chamaria uma versao diferente da que
# o resto do app usa. Sem zlib/png/bz2/brotli/harfbuzz: o app so abre TTF/OTF.
cd /w/src/freetype-2.13.3
[ -f $P/lib/libfreetype.a ] || { ./configure $HOST -q --prefix=$P --enable-static --disable-shared --without-zlib --without-bzip2 --without-png --without-brotli --without-harfbuzz && make -j6 >/dev/null && make install >/dev/null; } || exit 1
cd /w/src/SDL2_ttf-2.22.0
[ -f $P/lib/libSDL2_ttf.a ] && [ -f $P/lib/.ttf-freetype-externo ] || { make distclean >/dev/null 2>&1; touch aclocal.m4; touch configure Makefile.in; ./configure $HOST -q --prefix=$P --enable-static --disable-shared --disable-freetype-builtin --disable-harfbuzz && make -j6 >/dev/null && make install >/dev/null && touch $P/lib/.ttf-freetype-externo; } || exit 1
# libass (mesma receita do webOS, tools/build-ass-arm.sh): sem fontconfig, sem
# libunibreak, sem asm. As fontes vem do app (assrender.c: ass_set_fonts com
# arquivo), nao do sistema.
cd /w/src/fribidi-1.0.16
[ -f $P/lib/libfribidi.a ] || { ./configure $HOST -q --prefix=$P --enable-static --disable-shared --without-glib && make -j6 >/dev/null && make install >/dev/null; } || exit 1
# HarfBuzz pela unidade unica (src/harfbuzz.cc): o buster tem meson/cmake velhos
# demais para o 10.x, e assim nao ha libstdc++ dinamica (sem excecao/RTTI/guardas).
HB=/w/src/harfbuzz-10.4.0
if [ ! -f $P/lib/libharfbuzz.a ]; then
  # A unidade unica estoura a memoria do container (cc1plus Killed): cada .cc
  # citado em harfbuzz.cc vira um objeto, dois por vez.
  rm -rf ${TMPDIR:-/tmp}/hb; mkdir -p ${TMPDIR:-/tmp}/hb && cd ${TMPDIR:-/tmp}/hb
  grep -oE '#include "[A-Za-z0-9/-]+\.cc"' $HB/src/harfbuzz.cc | cut -d'"' -f2 > lista
  mkdir -p OT/Var/VARC
  cat lista | xargs -P 2 -I{} g++ $CXXFLAGS -std=c++11 -fno-exceptions -fno-rtti -fno-threadsafe-statics -fvisibility-inlines-hidden \
    -DHAVE_FREETYPE -DHAVE_PTHREAD -DHB_NO_PRAGMA_GCC_DIAGNOSTIC_ERROR -DNDEBUG -I$HB/src -I$P/include/freetype2 -c $HB/src/{} -o {}.o || exit 1
  ar rcs $P/lib/libharfbuzz.a $(find . -name '*.o')
  mkdir -p $P/include/harfbuzz && cp $HB/src/hb*.h $P/include/harfbuzz/
  rm -f $P/include/harfbuzz/*-private.hh
  cat > $P/lib/pkgconfig/harfbuzz.pc <<PC
prefix=$P
libdir=\${prefix}/lib
includedir=\${prefix}/include
Name: harfbuzz
Description: HarfBuzz text shaping library
Version: 10.4.0
Libs: -L\${libdir} -lharfbuzz
Cflags: -I\${includedir}/harfbuzz
PC
fi
cd /w/src/libass-0.17.5
if [ ! -f $P/lib/libass.a ]; then
  make distclean >/dev/null 2>&1 || true
  CPPFLAGS="-I$P/include" LDFLAGS="-L$P/lib" ./configure $HOST -q --prefix=$P --enable-static --disable-shared --disable-fontconfig --disable-require-system-font-provider --disable-enca --disable-libunibreak --disable-asm --enable-harfbuzz && make -j6 >/dev/null && make install >/dev/null || exit 1
fi
ls -la $P/lib/*.a
