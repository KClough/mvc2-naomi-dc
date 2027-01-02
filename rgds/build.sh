#!/bin/sh
# Builds Marvel vs. Capcom 2 for the RG DS Plus (BananaOS): a 32-bit ARM program with its own 32-bit libraries, since BananaOS has
# none, in a container. Writes rgds/out/mvc2-rgds-v<VERSION>.zip, which holds no disc, ROM or save.
set -eu
cd "$(dirname "$0")"
V=$(cat VERSION)
docker image inspect mvc2-rgds-build >/dev/null 2>&1 || docker build -t mvc2-rgds-build .
rm -rf out/stage; mkdir -p out/dl out/stage
docker run --rm -v "$PWD/..:/src" -w /src/rgds mvc2-rgds-build sh inside.sh
S=out/stage/roms/ports; D=$S/mvc2-rgds
cp "Marvel vs. Capcom 2 (RG DS Plus).sh" $S/
cp launch.sh $D/; cp -R defaults $D/; cp gamecontrollerdb.txt $D/
cp ../LICENSE $D/LICENSE; cp ../ports/NOTICE.md $D/NOTICE.md; cp README.md $D/README.md; cp SDL-LICENSE.txt $D/rt/licenses/SDL3.txt
cp movelist/font/*-OFL.txt $D/rt/licenses/
echo "$V" > $D/VERSION
mkdir -p $D/roms/mvsc2 $D/disc
printf 'The arcade set goes here: mvsc2.zip (MAME).\n' > "$D/roms/mvsc2/PUT YOUR ARCADE SET HERE.txt"
printf 'Your USA Dreamcast disc goes here: CHD, GDI or CUE with its tracks.\n' > "$D/disc/PUT YOUR DREAMCAST DISC HERE.txt"
chmod 755 "$S/Marvel vs. Capcom 2 (RG DS Plus).sh" $D/launch.sh $D/mvc2 $D/rgds-say $D/rt/ld-linux-armhf.so.3
rm -f out/mvc2-rgds-v*.zip*
(cd out/stage && find . -name .DS_Store -delete && zip -q -9 -X -r ../mvc2-rgds-v$V.zip roms)
(cd out && shasum -a 256 mvc2-rgds-v$V.zip > mvc2-rgds-v$V.zip.sha256)
ls -l out/mvc2-rgds-v$V.zip
