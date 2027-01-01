# Bloques

*[Versión en español](README.es.md)*

A native app (C++20, SDL2, OpenGL 3.3) for assembling brick sets piece by piece: you find each piece in the box, carry it to the white stage and snap it into place, with the manual alongside.

Included sets: Retro Radio (10334), Game Boy (72046), Ferrari 488 Pista (42235), Luffy (40799), Project Hail Mary (11389) and Mario & Yoshi (71438).

**Try it in your browser: <https://rileydev23.github.io/bloques/>**

On Windows 10/11, build it (see below) and open it with `Abrir Bloques.cmd`. You pick a set when it starts; each one keeps its own progress.

On launch, the word BLOQUES builds itself out of bricks and leads into the menu; any key or click skips it.

## Manuals

The game doesn't include the manuals. Put each set's PDF in `manuales/` or drag it onto the window: it is recognised by its name or size and by its number of pages, and the set is unlocked. It is read on your PC with the PDF reader built into Windows 10/11.

| Set | PDF | Pages |
|---|---|---|
| Retro Radio (10334) | 6521147.pdf | 200 |
| Game Boy (72046) | 6634364.pdf | 108 |
| Ferrari 488 Pista (42235) | 6661840.pdf | 200 |
| Luffy (40799) | 6592656.pdf | 44 |
| Project Hail Mary (11389) | 6635229.pdf | 140 |
| Mario & Yoshi (71438) | 6565261.pdf | 228 |

## Controls

| | |
|---|---|
| Drag a piece | pick it up, from the box or the model, and drop it where it fits; if it doesn't fit, it goes back |
| F3, or the switch in Controls (F1) | change to click to pick up, click to place |
| Shift + drag | pick up everything that is connected |
| Q E / W S / A D | turn / tip over (with Shift, in 15° steps) |
| Tab | try another nearby fit |
| X | attach underneath what you point at |
| Alt | place freely, without snapping |
| Del | return to the box |
| Ctrl Z / Ctrl Y | undo / redo |
| Right button, middle button, wheel | rotate, pan and zoom the view |
| Space | switch between box and stage |
| H | hint: highlights in the box what the step asks for |
| R | shuffle the box |
| 1 to 9 | put the piece you point at or hold in that box (Shift: all identical ones) |
| C | assembly mode: pick up everything connected and attach it to something else (Shift does it once) |
| N | add another box (up to 12) |
| Enter, arrows | turn the page (each page shows the pieces for all its steps) |
| Wheel over the manual | zoom; drag to move the page |
| M, F11, F1, F2 | manual, full screen, help, sound |

The piece in your hand is centred on the cursor: place large ones by pointing at where their centre will go.

The app checks that pieces connect and don't pass through each other, and keeps count of the ones for each step. It does **not** check that they are in the exact position shown in the manual.

## Finishing a set

The last page of the manual has the **Done** button (or press Enter). With every piece placed, the manual leaves, the boxes fly away and the model stays in the centre with the time it took you. If any are missing, it says how many and on which page.

The time is saved with your progress. It doesn't run in the menu, after 2 minutes without touching anything, or once the set is complete. For progress saved before the clock existed, only what you build from then on counts, and the app says so.

## Sound

Turn it off with the speaker button (in the intro, the menu and the game) or with F2; the choice is remembered. The effects are CC0 recordings from Freesound ([credits](data/sonidos/CREDITOS.txt)). To change one, put a `.wav` with its name in `sonidos/`: see `sonidos/LEEME.txt` (in Spanish).

## Piece library

Each shape is stored once and shared by every colour and set.

- `biblioteca/elementos.tsv`: element number → shape + colour
- `biblioteca/colores.tsv`: LDraw colours (black is slightly more neutral)
- `biblioteca/ldraw.tsv`: shape → LDraw part, orientation and offset
- `biblioteca/auto.tsv`: shapes whose connectors and collision are derived by `biblioteca/auto.py` from the LDraw geometry itself (almost everything Technic)
- `biblioteca/formas.py`: connectors, collision and prints for each shape
- `biblioteca/mallas/*.pza`: the baked result, which is what the app reads

LDraw units: 20 = 8 mm (one stud), 24 = 9.6 mm (one brick), 8 = 3.2 mm (one plate).

Shapes with no equivalent LDraw part are modelled in Blender (marked `blender` in `ldraw.tsv`): the sound brick, speaker grille, knob, 1.5×1.5 disc, the three screens, ten Ferrari pieces (panels 45, 56 and 57, seat, 5-long panel, fork, eccentric disc, piston, plate with wing and 4.5 axle) and ten from Project Hail Mary and Mario & Yoshi (15-stud ring, claw, map, axle tube, fork brick, two-bar brick, four-bar holder, wheeled and toothed plates, rubber band). Their measurements come from the manual's drawings and from related LDraw parts, so they are approximate. The prints are approximate too.

## Adding a set

1. `sets/<number>/set.tsv` (`nombre<TAB>…`), `inventario.tsv` (element, quantity), `pasos.tsv` (step, page, bag, `element:quantity …`, and optionally the printed number if the manual restarts its count) and `piezas.tsv` (id, element, bag).
2. New shapes or colours: add them to `biblioteca/`.
3. In `set.tsv`, the manual it uses: `manual<TAB>file.pdf`, `hojas<TAB>n` (pages) and `bytes<TAB>size`. The game shows the pages straight from the PDF.
4. `tools/hornear.sh <ldraw folder>` rebuilds the meshes (`tools/hornear_auto.sh`, only the ones in `auto.tsv`; `tools/pza.py <shape>` shows its connectors); `tools/montones.sh <number> "0 1 2 …"` simulates how the pieces fall into the box (0 = all bags together).
5. `build/test_armado.exe <number>` assembles it and reports any piece that doesn't fit.
6. If you added LDraw parts, `python -I tools/autores.py <ldraw folder> biblioteca/AUTORES-LDRAW.md` updates their authors.

It appears in the menu by itself.

## Building and testing

1. Install [MSYS2](https://www.msys2.org) in `C:\msys64`.
2. In the UCRT64 terminal: `pacman -S mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,SDL2}`
3. `./build.sh` builds the app and runs the console tests. One of them, `test_armado`, assembles each set step by step under the app's rules: all of Luffy and the delicate parts of the Ferrari and Project Hail Mary in their real positions (`tests/armado/`); the rest by finding a legal fit for each piece, which proves there are pieces and connectors for everything, not that the shape matches the manual.

`build/bloques.exe --guion tests/guiones/gameboy_1_5.txt` (or any other script in that folder) builds steps with a simulated mouse and keyboard and checks each piece's position. It needs the set's manual in `manuales/`.

## Languages

Spanish, English, Portuguese, French, German and Italian. The default is the device's or the browser's language (English if it isn't available); change it with the language button in the menu or in Controls (F1). Text in the code is in Spanish and `data/idiomas.tsv` has one column per language: to add another, add its column. In piece names, each `#` is a measurement. The font only covers the Latin alphabet.

## Web version (experimental)

`./web/build.sh` (needs [Emscripten](https://emscripten.org) in `~/emsdk`) builds the same code for the browser and leaves it in `build/web`. To see it, run `python -m http.server 8321 --bind 127.0.0.1 --directory build/web` and open `http://localhost:8321`. Progress and manuals are stored in the browser: drag the PDF onto the page (or use "Choose PDF") and it never leaves your computer; it is drawn by [PDF.js](https://mozilla.github.io/pdf.js/) (Apache 2.0, in `web/pdfjs`). It isn't designed for mobile yet. `?set=40799` opens a set and `?idioma=en` forces a language; to run a test script, copy `tests/guiones` to `build/web/g` and open `?guion=/g/cajas.txt` (the result appears in the console).

## Contributing

Want to add a set, a language or a feature? Read [CONTRIBUTING.md](CONTRIBUTING.md) and open a pull request.

## Licences and credits

- Code: MIT ([LICENSE](LICENSE)).
- Piece geometry: derived from the [LDraw.org Parts Library](https://www.ldraw.org), CC BY 4.0. [Authors and changes](biblioteca/AUTORES-LDRAW.md), [licence](biblioteca/LICENCIA-CC-BY-4.0.txt).
- Font: Baloo 2, OFL ([licence](data/Baloo2-OFL.txt)). Icons: Ionicons, MIT ([licence](data/Ionicons-MIT.txt)); to change them, `tools/iconos.py <SVG folder>`.
- Sounds: Freesound, CC0 ([authors](data/sonidos/CREDITOS.txt)).
- `web/pdfjs/`: Mozilla's PDF.js, Apache 2.0 ([licence](web/pdfjs/LICENSE)).
- `third_party/`: glad and stb, with their notices inside each file.

## Trademarks

A fan project, not affiliated with, sponsored or endorsed by The LEGO Group or the owners of the other trademarks. LEGO® is a trademark of The LEGO Group; Nintendo, Game Boy, Super Mario, Yoshi and Zelda are trademarks of Nintendo; Ferrari and 488 Pista, of Ferrari S.p.A.; Luffy, ONE PIECE and Project Hail Mary, of their respective owners. The names, logos and images printed on some pieces belong to their owners and are **not** covered by this repository's licences. The manuals aren't included either: don't upload or share them.
