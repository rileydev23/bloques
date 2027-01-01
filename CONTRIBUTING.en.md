# Contributing

*[Versión en español](CONTRIBUTING.md)*

Thanks for lending a hand. Almost anything helps: a new set, a piece that doesn't fit properly, a language, a bug fix or a feature. Issues and pull requests in English are fine.

## Before you start

- **Small change** (a bug, a translation, a piece): open the pull request directly.
- **Big change** (a new feature, another way to play): open an [issue](https://github.com/rileydev23/bloques/issues) first and describe it, so your work isn't wasted.
- **Bug you can't fix**: open an issue with the steps to reproduce it, whether it happened on Windows or on the web (and in which browser), and a screenshot.

## Opening a pull request

The `main` branch is protected: changes go in through a pull request with one approving review.

1. Fork the repository and clone your fork.
2. Create a branch: `git switch -c my-change`
3. Make the change and test it (see below).
4. Push it to your fork and open the pull request against `main`.

In the description, say what changes, why, and how you tested it. If the change is visible on screen, add a screenshot, but without any manual pages. A pull request about one thing gets reviewed much sooner than one that mixes several.

## Testing

To build on Windows 10/11:

1. Install [MSYS2](https://www.msys2.org) in `C:\msys64`.
2. In the UCRT64 terminal: `pacman -S mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,SDL2}`
3. Run `./build.sh`, which builds the app and runs the console tests.

Before opening the pull request:

- `./build.sh` must finish with `0 fallas` and `0 fallos` (both mean "0 failures").
- If you touch the controls, the box or the manual, also run the scripts in `tests/guiones/`, for example `build/bloques.exe --guion tests/guiones/cajas.txt`. Some need a set's PDF in `manuales/`; if you don't have it, say so in the pull request.
- If you touch `src/` or `web/`, check that the web version still builds with `./web/build.sh`, which needs [Emscripten](https://emscripten.org) in `~/emsdk`. If you can't install it, say so and it will be checked during review.

## Depending on what you add

- **A set:** follow [Añadir un set](README.md#añadir-un-set) in the README (in Spanish). `build/test_armado.exe <number>` must assemble it without failures.
- **An LDraw piece:** update `biblioteca/AUTORES-LDRAW.md` with `tools/autores.py`. The licence requires crediting its authors.
- **On-screen text:** write it in Spanish inside `tr("…")` and add its row to `data/idiomas.tsv`. If you don't know one of the languages, say so in the pull request.
- **A language:** add its column to `data/idiomas.tsv`. The font only covers the Latin alphabet.
- **Code:** follow the existing style (C++20, names in Spanish) and don't add dependencies without discussing it first.

## What you can't upload

- **Manuals**, whole or as pages or screenshots: they belong to The LEGO Group. The `.gitignore` already excludes PDFs.
- Other people's meshes, images, sounds or fonts without a licence that allows redistribution. Always state the source and the licence.
- Saved games, keys or personal data.

## Licence

By submitting a change you agree to release your code under the project's [MIT licence](LICENSE). Meshes derived from LDraw remain under CC BY 4.0.
