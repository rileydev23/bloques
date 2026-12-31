# Bloques

App nativa (C++20, SDL2, OpenGL 3.3) para armar sets de ladrillos pieza por pieza: buscas cada pieza en la caja, la llevas al escenario blanco y la encajas, con el manual al lado.

Sets incluidos: Radio retro (10334) y Game Boy (72046).

Sólo Windows 10/11. Compílala (abajo) y ábrela con `Abrir Bloques.cmd`. Al empezar eliges el set; cada uno guarda su propia partida.

Al abrirla, la palabra BLOQUES se arma con ladrillos y da paso al menú; cualquier tecla o clic la salta.

## Manuales

El juego no incluye los manuales. Deja el PDF de cada set en `manuales/` o arrástralo a la ventana: se reconoce por su nombre o tamaño y por el número de hojas, y el set se activa. Se lee en tu PC con el lector de PDF de Windows 10/11.

| Set | PDF | Hojas |
|---|---|---|
| Radio retro (10334) | 6521147.pdf | 200 |
| Game Boy (72046) | 6634364.pdf | 108 |

## Controles

| | |
|---|---|
| Clic en una pieza | tomarla, de la caja o del modelo |
| Clic otra vez, o arrastrar | ponerla donde encaje |
| Mayús + clic | tomar todo lo que esté unido |
| Q E / W S / A D | girar / volcar (con Mayús, de 15° en 15°) |
| Tab | probar otro encaje cercano |
| X | encajar por debajo de lo señalado |
| Alt | colocar libre, sin encaje |
| Supr | devolver a la caja |
| Ctrl Z / Ctrl Y | deshacer / rehacer |
| Botón derecho, central, rueda | girar, mover y acercar la vista |
| Espacio | alternar caja y escenario |
| H | pista: resalta en la caja lo que pide el paso |
| R | remover la caja |
| 1 a 9 | echar en esa caja la pieza señalada o en mano (Mayús: todas las iguales) |
| C | modo conjunto: tomar todo lo unido y acoplarlo a otro (Mayús + clic lo hace una vez) |
| N | añadir otra caja (hasta 12) |
| Enter, flechas | cambiar de hoja (cada hoja muestra las piezas de todos sus pasos) |
| Rueda sobre el manual | zoom; arrastra para mover la hoja |
| M, F11, F1, F2 | manual, pantalla completa, ayuda, sonido |

La pieza en la mano se centra en el cursor: las grandes se colocan apuntando a donde irá su centro.

La app comprueba que las piezas conecten y no se atraviesen, y lleva la cuenta de las de cada paso. **No** comprueba que estén en la posición exacta del manual.

## Sonido

Se apaga con el botón del altavoz (en la intro, el menú y el juego) o con F2, y se recuerda. Los efectos son grabaciones CC0 de Freesound ([créditos](data/sonidos/CREDITOS.txt)); para cambiar uno, deja un `.wav` en `sonidos/` con su nombre: ver `sonidos/LEEME.txt`.

## Biblioteca de piezas

Cada forma se guarda una sola vez y la comparten todos los colores y sets.

- `biblioteca/elementos.tsv`: nº de elemento → forma + color
- `biblioteca/colores.tsv`: colores de LDraw (el negro, algo más neutro)
- `biblioteca/ldraw.tsv`: forma → pieza de LDraw, orientación y desplazamiento
- `biblioteca/formas.py`: conectores, colisión e impresos de cada forma
- `biblioteca/mallas/*.pza`: resultado horneado, lo que lee la app

Unidades LDraw: 20 = 8 mm (un stud), 24 = 9,6 mm (un ladrillo), 8 = 3,2 mm (una placa).

Las formas sin pieza LDraw equivalente se modelan en Blender (marcadas `blender` en `ldraw.tsv`): ladrillo de sonido, rejilla de altavoz, botón, disco 1,5×1,5 y las tres pantallas. Los impresos son aproximados.

## Añadir un set

1. `sets/<número>/set.tsv` (`nombre<TAB>…`), `inventario.tsv` (elemento, cantidad), `pasos.tsv` (paso, página, bolsa, `elemento:cantidad …`, y opcional el número impreso si el manual reinicia la cuenta) y `piezas.tsv` (id, elemento, bolsa).
2. Formas o colores nuevos: añadirlos a `biblioteca/`.
3. En `set.tsv`, el manual que le toca: `manual<TAB>archivo.pdf`, `hojas<TAB>n` y `bytes<TAB>tamaño`. El juego muestra las hojas directamente del PDF.
4. `tools/hornear.sh <carpeta ldraw>` rehace las mallas; `tools/montones.sh <número> "0 1 2 …"` simula cómo caen las piezas en la caja (0 = todas las bolsas juntas).

Aparece solo en el menú.

## Compilar y probar

1. Instala [MSYS2](https://www.msys2.org) en `C:\msys64`.
2. En la terminal UCRT64: `pacman -S mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,SDL2}`
3. `./build.sh` compila y pasa las pruebas de consola.

`build/bloques.exe --guion tests/guiones/gameboy_1_5.txt` (o cualquier otro de la carpeta) arma pasos con ratón y teclado simulados y comprueba la posición de cada pieza. Necesita el manual del set en `manuales/`.

## Licencias y créditos

- Código: MIT ([LICENSE](LICENSE)).
- Geometría de las piezas: derivada de la [LDraw.org Parts Library](https://www.ldraw.org), CC BY 4.0. [Autores y cambios](biblioteca/AUTORES-LDRAW.md), [licencia](biblioteca/LICENCIA-CC-BY-4.0.txt).
- Texto: Baloo 2, OFL ([licencia](data/Baloo2-OFL.txt)). Iconos: Ionicons, MIT ([licencia](data/Ionicons-MIT.txt)); para cambiarlos, `tools/iconos.py <carpeta de los SVG>`.
- Sonidos: Freesound, CC0 ([autores](data/sonidos/CREDITOS.txt)).
- `third_party/`: glad y stb, con sus avisos dentro de cada archivo.

## Marcas

Proyecto de aficionados, sin relación con The LEGO Group ni con Nintendo, que no lo patrocinan ni avalan. LEGO® es una marca de The LEGO Group; Nintendo, Game Boy, Super Mario y Zelda son marcas de Nintendo. Los nombres, logotipos e imágenes impresos en algunas piezas son de sus dueños y **no** los cubren las licencias de este repositorio. Los manuales tampoco se incluyen: no los subas ni los repartas.
