#!/bin/sh
# in the container: SDL, the game, the message program, then rt/ (every 32-bit library they need, from Debian's packages)
set -eu
D=/src/rgds/out/stage/roms/ports/mvc2-rgds; RT=/roms/ports/mvc2-rgds/rt; A=/usr/lib/arm-linux-gnueabihf; T=/src/rgds/armhf.cmake
mkdir -p "$D"
W=/src/rgds/out/sdl
if [ ! -e $W/ok ]; then
  T0=/src/rgds/out/dl/sdl3.tar.gz
  [ -s $T0 ] || wget -q -O $T0 https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz
  echo "60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427  $T0" | sha256sum -c
  rm -rf $W /tmp/s; mkdir -p $W /tmp/s; tar xzf $T0 -C /tmp/s --strip-components=1
  patch -d /tmp/s -p1 < /src/rgds/sdl-alsa.patch
  export PKG_CONFIG_LIBDIR=$A/pkgconfig:/usr/share/pkgconfig
  cmake -S /tmp/s -B /tmp/b -G Ninja -DCMAKE_TOOLCHAIN_FILE=$T -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=$W \
    -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DSDL_UNIX_CONSOLE_BUILD=ON -DSDL_KMSDRM=ON \
    -DSDL_ALSA=ON -DSDL_X11=OFF -DSDL_WAYLAND=OFF -DSDL_PULSEAUDIO=OFF -DSDL_PIPEWIRE=OFF -DSDL_LIBUDEV=OFF > $W/cmake.txt
  ninja -C /tmp/b install > $W/ninja.txt; cp /tmp/s/LICENSE.txt /src/rgds/SDL-LICENSE.txt; touch $W/ok
fi
unset PKG_CONFIG_LIBDIR || true
cd /src/ports
# the move list, when rgds/movelist/make.sh has made its parts
L=; [ ! -s /src/rgds/out/movelist/movelist_gfx.inc ] || L=/src/rgds/out/movelist
cmake -S . -B build-store -G Ninja -DCMAKE_TOOLCHAIN_FILE=$T -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=$W \
  -DCMAKE_FIND_ROOT_PATH=$W -DMVC2_DECOMP=/src -DMVC2_VERSION=1.1.3 -DMVC2_MOVELIST=$L -DCMAKE_C_FLAGS="-D_FILE_OFFSET_BITS=64 -DPORT_RGDS" \
  -DCMAKE_CXX_FLAGS="-D_FILE_OFFSET_BITS=64" > /src/rgds/out/cmake.txt
ninja -C build-store mvc2 | tail -1
cp build-store/mvc2 "$D/"
arm-linux-gnueabihf-gcc -O2 -I$W/include -o "$D/rgds-say" /src/rgds/setup/say.c -L$W/lib -lSDL3 -lm
arm-linux-gnueabihf-strip "$D/mvc2" "$D/rgds-say"
R="$D/rt"; mkdir -p $R/lib $R/dri $R/gbm $R/licenses; : > /tmp/from
need() { arm-linux-gnueabihf-readelf -d "$1" 2>/dev/null | sed -n 's/.*NEEDED.*\[\(.*\)\]/\1/p'; }
take() { cp -L "$1" "$2"; echo "$1" >> /tmp/from; }
add() { for l in $(need "$1"); do [ -e $R/lib/$l ] && continue
  if [ -e $W/lib/$l ]; then cp -L $W/lib/$l $R/lib/$l; add $W/lib/$l; continue; fi
  [ -e $A/$l ] || { echo "MISSING $l ($1)"; exit 1; }; take $A/$l $R/lib/$l; add $A/$l; done; }
add "$D/mvc2"; add "$D/rgds-say"
for l in libGL.so.1 libEGL.so.1 libEGL_mesa.so.0 libGLX_mesa.so.0 libGLESv2.so.2 libgbm.so.1 libdrm.so.2 libasound.so.2; do
  [ -e $R/lib/$l ] || take $A/$l $R/lib/$l; add $A/$l; done
for d in panfrost rockchip; do take $A/dri/${d}_dri.so $R/dri/; add $A/dri/${d}_dri.so; done
take $A/gbm/dri_gbm.so $R/gbm/; add $A/gbm/dri_gbm.so
take $A/ld-linux-armhf.so.3 $R/
# Mesa 25.0.7 gives this GPU only the two coarsest tiler bins (newer Mesa doesn't): 20 bytes changed, twice. It stops at another Mesa build
G=$(basename $(ls $R/lib/libgallium-*.so)); python3 /src/rgds/mesa-tiler-patch.py $A/$G $R/lib/$G 4
printf '{"file_format_version":"1.0.0","ICD":{"library_path":"%s/lib/libEGL_mesa.so.0"}}\n' $RT > $R/50_mesa.json
for f in "$D/mvc2" "$D/rgds-say"; do patchelf --force-rpath --set-interpreter $RT/ld-linux-armhf.so.3 --set-rpath $RT/lib "$f"; done
# which Debian package each library is from, its licence text and where its source is
: > /tmp/pk; for f in $(sort -u /tmp/from); do r=$(readlink -f $f); { dpkg -S $f || dpkg -S $r || dpkg -S ${r#/usr}; } 2>/dev/null | head -1 | sed 's/: .*//' >> /tmp/pk; done
{ echo "The 32-bit libraries in lib/, dri/ and gbm/ come from these Debian 13 packages, unmodified but for libgallium (Mesa),"
  echo "in which mesa-tiler-patch.py from this build's source changes the choice of tiler bins. licences/ has each"
  echo "one's copyright file. Their sources: https://snapshot.debian.org/package/<source>/<source version>/"
  echo "libSDL3.so.0 is SDL 3.4.22 (zlib licence) with sdl-alsa.patch from this build's source."; echo
  for p in $(sort -u /tmp/pk); do dpkg-query -W -f '${Package} ${Version} source ${source:Package} ${source:Version}\n' $p; cp /usr/share/doc/${p%:*}/copyright $R/licenses/${p%:*}.txt; done; } | sed 's/licences\//licenses\//' > $R/SOURCES.txt
echo "$(sort -u /tmp/from | wc -l) library files from $(sort -u /tmp/pk | wc -l) packages"
