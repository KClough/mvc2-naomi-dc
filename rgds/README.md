# Marvel vs. Capcom 2 on the RG DS Plus

A build of [gibletto's Marvel vs. Capcom 2 port](https://github.com/gibletto/mvc2-naomi-dc) for the Anbernic RG DS Plus running
[BananaOS](https://github.com/Bananalinux/BananaLinux), as a Ports entry on the top screen. The decompilation and the port
are gibletto's work; this adds a build for the handheld, the changes below and a launcher. Tested on the RG DS Plus only.
Its source is the `rgds` branch of [KClough/mvc2-naomi-dc](https://github.com/KClough/mvc2-naomi-dc/tree/rgds/rgds). gibletto
doesn't support this build: please don't take problems that only it has to the original project.
**Report problems with this build [here](https://github.com/KClough/mvc2-naomi-dc/issues).**

**No disc, ROM or save is included.** You need your own copy of the game.

## Install

1. Download `mvc2-rgds-v...zip` from [Releases](https://github.com/KClough/mvc2-naomi-dc/releases).
2. Unzip it into the top folder of the SD card that holds BananaOS, the one with the `roms` folder in it. If your computer
   asks about the `roms` folder, choose to merge, not to replace: replacing it would delete the games in it.
3. Add your game, one of these:

   - the arcade set in `roms/ports/mvc2-rgds/roms/mvsc2/`: MAME's `mvsc2.zip`;
   - or your USA Dreamcast disc in `roms/ports/mvc2-rgds/disc/`: CHD, GDI or CUE with its tracks.

4. Put the card back and start **Ports > Marvel vs. Capcom 2 (RG DS Plus)**. If it isn't there, restart the handheld. Without a game in place, it
   says on the screen what goes where.

The first start unpacks a CHD or `mvsc2.zip` once (about 200 MB more on the card). The screen stays black while it does, for some minutes with a
disc, so leave the handheld on and charged.

The game has also been offered to the BananaOS Store. Until it's accepted there, install it by hand as above.

**Update:** close the game and unzip the new version the same way, merging the folders. Your saves, `mvc2.cfg` and game
files stay, since the zip has none of them.

**Remove:** delete the folder `roms/ports/mvc2-rgds` and `roms/ports/Marvel vs. Capcom 2 (RG DS Plus).sh`. Your saves and game files are in that folder, so
copy what you want to keep first.

## Controls

Select = coin (arcade), Start = start, Back = the port's menu. To quit: Back, then EXIT THE GAME.

## What changed from gibletto's 1.1.3

- The handheld's Back button opens and closes the port's menu, in place of Select + R1 and L3 + R3 (`ports/port/sdl/input_sdl.c`).
- Pictures are drawn by a second thread (`ports/port/render/rd_gl1_rec.h`, `ports/port/sdl/gl_sdl.c`), up to one picture later
  on the screen; one core alone was too slow on some screens. `threads = no` in the .cfg turns it off.
- That thread tells the driver which vertices each draw uses (`glDrawRangeElements`), and the launcher turns off the driver's
  texture compression (`PAN_MESA_DEBUG=noafbc`). Each small sprite tile was slow without that, and a new pose has dozens.
- CRT LOOK, in the menu's DISPLAY page: scanlines and a light mask over the picture, off, light or strong. It starts off
  (`crt_look` in the .cfg; `ports/port/sdl/crt_gl.c`).
- SDL 3.4.22 is built with `sdl-alsa.patch`: the speaker accepts 44100 Hz but plays it at 48000, which made the sound 9 %
  fast and full of gaps. The launcher asks for 48000 (`SDL_ALSA_RATE`).
- The game is a 32-bit program and BananaOS has no 32-bit libraries, so `rt/` carries them (Debian 13's glibc, Mesa and
  ALSA). Only Mesa is changed: `mesa-tiler-patch.py` gives this GPU finer tiler bins, as newer Mesa does. `rt/SOURCES.txt` lists the packages and their sources, `rt/licenses/` their licences.

It draws at 640x480, scaled to 1024x768. Measured with the arcade version: character select, versus screens and
fights at about 59.9 pictures a second of 59.94, with no late picture in a 53-second fight.

## Build

You need Docker. Run `rgds/build.sh`; it writes the release zip in `rgds/out/`. The program only runs from
`/roms/ports/mvc2-rgds`, because the path of its libraries is part of it.

### With the move list on the lower screen

During a match the lower screen can show the commands of the fighter on point, with both partners and their assists. Touch turns its pages, and
Back > DISPLAY > MOVE LIST turns it off. The release zip doesn't have it, because its pictures come from the game: you make them
from your own arcade set, on a Mac with Google Chrome and ImageMagick.

1. Run `rgds/movelist/make.sh path/to/mvsc2.bin`. That is the file the game unpacks from `mvsc2.zip` at its first start, in `roms/mvsc2/`.
2. Run `rgds/build.sh` and install the zip as above.
3. Copy `rgds/out/movelist/movelist.bin` to `roms/ports/mvc2-rgds/` on the card, beside the program `mvc2`.

Keep `movelist.bin` to yourself: it holds the game's portraits. The commands are read from the
game's own tables in `src/`; the words for the assist types follow John Malone's FAQ of 2001/02.

## Licence

GNU AGPL-3.0 (`LICENSE`), as gibletto's project; it covers the contributors' own work only, see `NOTICE.md`. The names and
characters belong to Capcom and Marvel, who have nothing to do with this.
