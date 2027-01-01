# Cómo contribuir

*[English version](CONTRIBUTING.md)*

Gracias por echar una mano. Sirve casi todo: un set nuevo, una pieza que no encaja bien, un idioma, un fallo o una función.

## Antes de empezar

- **Cambio pequeño** (un fallo, una traducción, una pieza): abre directamente el pull request.
- **Cambio grande** (función nueva, otra forma de jugar): abre primero un [issue](https://github.com/rileydev23/bloques/issues) y cuéntalo, para no trabajar en balde.
- **Fallo sin arreglo**: abre un issue con los pasos para repetirlo, si fue en Windows o en la web (y qué navegador), y una captura.

## Abrir un pull request

La rama `main` está protegida: los cambios entran por pull request y con una revisión aprobada.

1. Haz un fork y clónalo.
2. Crea una rama: `git switch -c mi-cambio`
3. Haz el cambio y pruébalo (abajo).
4. Súbela a tu fork y abre el pull request hacia `main`.

En la descripción pon qué cambia, por qué y cómo lo has probado. Si se ve en pantalla, añade una captura, pero sin páginas del manual. Un pull request por tema se revisa mucho antes que uno con varios.

## Probar

Cómo compilar está en el [README](README.es.md#compilar-y-probar). Antes de abrir el pull request:

- `./build.sh` tiene que acabar con `0 fallas` y `0 fallos`.
- Si tocas los controles, la caja o el manual, pasa también los guiones de `tests/guiones/`. Algunos necesitan el PDF de un set en `manuales/`; si no lo tienes, dilo en el pull request.
- Si tocas `src/` o `web/`, comprueba que la [versión web](README.es.md#versión-web-en-pruebas) sigue compilando. Si no puedes instalar Emscripten, dilo y se comprueba en la revisión.

## Según lo que añadas

- **Un set:** sigue [Añadir un set](README.es.md#añadir-un-set). `build/test_armado.exe <número>` debe armarlo sin fallos.
- **Una pieza de LDraw:** actualiza `biblioteca/AUTORES-LDRAW.md` con `tools/autores.py`. Su licencia obliga a citar a sus autores.
- **Un texto en pantalla:** va en español dentro de `tr("…")` y con su fila en `data/idiomas.tsv`. Si no sabes un idioma, dilo en el pull request.
- **Un idioma:** añade su columna en `data/idiomas.tsv`. La letra sólo trae alfabeto latino.
- **Código:** sigue el estilo que ya hay (C++20, nombres en español) y no añadas dependencias sin hablarlo antes.

## Lo que no se puede subir

- **Manuales**, ni enteros ni en páginas o capturas: son de The LEGO Group. El `.gitignore` ya excluye los PDF.
- Mallas, imágenes, sonidos o letras de otros sin una licencia que permita redistribuirlos. Indica siempre el origen y la licencia.
- Partidas guardadas, claves o datos personales.

## Licencia

Al enviar un cambio aceptas que tu código se publique con la licencia [MIT](LICENSE) del proyecto. Las mallas derivadas de LDraw siguen con CC BY 4.0.
