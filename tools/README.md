# Building DOOMDANA.WAD

DANA-doom needs an IWAD preprocessed for the Dana: big-endian, 4 grays packed
4 pixels per byte (0 = white, 3 = black, leftmost pixel in the top bits) and
raw 8-bit sound effects. The WAD is **never** committed or released: build it
from your own `doom1.wad` (shareware) and copy it to the root of the SD card
as `DOOMDANA.WAD`.

The converter is [jWadUtil](https://github.com/FrenkelS/jWadUtil) by Frenkel
Smeijers (tested at commit `61bd510`), which has no Dana output yet. Until
there is one, add it locally:

1. Clone jWadUtil and copy `tools/jwadutil/WadProcessor4ColorsDana.java`
   to `src/main/java/com/sfprod/jwadutil/dana/`.
2. In `Game.java`, add the entry
   `DOOM8088_DANA_4_COLOR("Doom8088: Dana Edition", ByteOrder.BIG_ENDIAN, "DOOMDANA.WAD")`.
3. In `WadProcessorFactory.java`, map `DOOM8088_DANA_4_COLOR` to
   `new com.sfprod.jwadutil.dana.WadProcessor4ColorsDana(game.getTitle(), game.getByteOrder(), wadFile)`.
4. jWadUtil rebuilds the nodes with ZenNode, which it runs only on Windows.
   On Linux, `WadFile.preprocessWad` can run `zdbsp -o OUTPUT INPUT`
   instead (Debian/Ubuntu package `zdbsp`); the result plays the same.
5. Put `doom1.wad` in `src/main/resources/`, build with `mvn -DskipTests package`
   and run only the Dana output, e.g. after changing `JWadUtil.main` to call
   `createWad(Game.DOOM8088_DANA_4_COLOR)`:
   `mkdir -p target && java -cp target/classes com.sfprod.jwadutil.JWadUtil`.
   The result is `target/DOOMDANA.WAD` (about 1.9 MB).

Only Episode 1 of the shareware WAD is supported, as in Doom8088.

# Testing in dana-diag

`tools/diag/run-dana-doom-diag.sh` boots Palm OS UK1.5 in `dana-diag`
(DANA-emu), taps DanaRun and runs `tools/diag/dana_doom.lua`, which starts a
game from the menu, walks, fires and saves screenshots. Build the card first
with `make sd DANA_EMU=../DANA-emu WAD=path/to/DOOMDANA.WAD`.
`make TIMEDEMO=1` builds a binary that runs `-timedemo demo3` at start; the
result (`timed N gametics in M realtics`) goes to UART1 (`danarun.txt`).
