# svg2paint

svg2paint turns elements of an SVG file into code that draws them, so that a program can draw
icons and other graphics without loading SVG files or linking QtSvg at runtime. It generates C++
code for QPainter or JavaScript code for an HTML5 canvas, or saves the elements as QPicture
files.

svg2paint lets QtSvg render each element on a paint device that records the drawing calls, and
writes them out as code. The generated code therefore draws what QtSvg draws, as far as the
backend supports it.

The repository is named svg2code, after the tool's earlier name.

## Building

svg2paint needs CMake 3.16 or later, Qt 6.5 or later with the Gui, Svg and Test modules, and a
C++17 compiler.

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/<platform>
cmake --build build
```

## Usage

```
svg2paint [--backend <backend>] [--output <path>] [--name <name>] svgfile elementid...
```

| Option | Meaning |
| --- | --- |
| `-b`, `--backend <backend>` | `html5canvas` (the default) or `qpainter` to generate code, `qpicture` to save QPicture files. |
| `-o`, `--output <path>` | Where to write the output, see the backends below. `-` means the standard output. |
| `-n`, `--name <name>` | The name of the generated JavaScript object, or of the C++ namespace. Defaults to the base name of the SVG file. Not used by `qpicture`. |

Each `elementid` is the `id` attribute of an element to convert, typically a `<g>` that groups the
shapes of an icon. The code draws each element relative to the top left corner of its bounds.

```sh
# animals.h and animals.cpp, with the namespace animals
svg2paint --backend qpainter --name animals --output animals test/somesvg.svg cat dog

# animals.js
svg2paint --name animals --output animals.js test/somesvg.svg cat dog

# pictures/cat.qpic and pictures/dog.qpic
svg2paint --backend qpicture --output pictures test/somesvg.svg cat dog
```

svg2paint is a Qt GUI application. Where there is no display, such as on a build server, run it
with `QT_QPA_PLATFORM=offscreen`.

The exit code says what went wrong:

| Code | Meaning |
| --- | --- |
| 0 | Success |
| 1 | Wrong command line |
| 2 | The SVG file cannot be loaded |
| 3 | An element is not in the SVG file |
| 4 | The output cannot be written |

### Copyright and license of the drawing

The generated code starts with the copyright and license of the SVG file: the lines of the
comments before its root element that start with `Copyright` or `SPDX-`, like

```xml
<!-- Copyright (C) 2026 The Artist
     SPDX-License-Identifier: CC-BY-4.0 -->
<svg ...>
```

## Backends

### qpainter

Writes a header and a source file, `<path>.h` and `<path>.cpp`, so `--output` is required. The
header declares these functions in the namespace `<name>`:

```cpp
QStringList ids();             // The ids of the icons, sorted
bool contains(QStringView id);
QSizeF size(QStringView id);   // Invalid for unknown ids

// Paints the icon in its own colors, scaled to fill target
void paint(QPainter *painter, QStringView id, const QRectF &target);
// Paints the icon tinted like a mask: black becomes color, white transparent and gray translucent
void paint(QPainter *painter, QStringView id, const QRectF &target, const QColor &color);
```

Tinting works like `Utils::Icon` in Qt Creator tints its masks. Like QtSvg, both functions fade
the icon as a whole with the opacity of the painter. For that and for tinting, they paint on an
image in device pixels first. The generated code keeps no cache; cache pixmaps where you draw an
icon often.

```cpp
#include "animals.h"

QPainter painter(this);
animals::paint(&painter, u"cat", QRectF(0, 0, 32, 32));
animals::paint(&painter, u"dog", QRectF(32, 0, 32, 32), palette().color(QPalette::WindowText));
```

The generated code draws fills and strokes in solid colors, with their line widths, caps, joins,
miter limits and dashes, fill rules, opacity and transforms. It paints gradients and patterns in a
single color. It leaves out images, which QtSvg also draws for things like filters, masks and
group opacity. svg2paint warns about the elements that use what the code cannot draw.

To generate the code at build time with CMake:

```cmake
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/icons.h ${CMAKE_CURRENT_BINARY_DIR}/icons.cpp
    COMMAND svg2paint --backend qpainter --name icons
        --output ${CMAKE_CURRENT_BINARY_DIR}/icons
        ${CMAKE_CURRENT_SOURCE_DIR}/icons.svg close search
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/icons.svg
    VERBATIM
)
```

### html5canvas

Writes one JavaScript file, or to the standard output without `--output`. It defines an object
`<name>` with the bounds and drawing function of each element, and a function that draws an
element on a canvas context at `x`, `y`, optionally scaled to `width` and `height`:

```js
animals.draw(canvas.getContext('2d'), 'cat', 0, 0, 64, 64);
```

It throws an `Error` for unknown ids. This backend draws paths with their fill and stroke colors
and opacity, but leaves out line widths, caps, joins, dashes and fill rules.

### qpicture

Saves each element as a `<elementid>.qpic` file in the directory `<path>`, which is created if
needed. Without `--output`, it writes the picture of a single element to the standard output, if
that is not a terminal. A picture draws its element where it is in the SVG file, and its bounding
rectangle is the bounds of the element, rounded outwards to whole pixels.

```cpp
QPicture picture;
picture.load("pictures/cat.qpic");
painter.drawPicture(0, 0, picture); // Draws the cat where it is in somesvg.svg
```

## Tests

```sh
ctest --test-dir build
```

The tests of each backend are in their own directory under `test/` and are named
`<backend>_<step>`:

- `qpainter_compare` compiles the generated code into a test that compares its drawing with QtSvg's,
  also tinted, translucent and at a device pixel ratio of 2.
- `qpicture_generate` and `qpicture_compare` save pictures and compare their drawing with QtSvg's.
- `html5canvas_generate_*` and `html5canvas_compare_*` check that svg2paint still generates the
  checked-in `test/html5canvas/*.js` files.
- `license` tests reading the copyright and license lines.

The tests draw the elements of `test/somesvg.svg` and of `test/features.svg`, which has one element
per drawing feature that the backends support. When drawings differ, the test saves them as
`<name>-actual.png` and `<name>-expected.png` and gives their paths.

After an intended change of the JavaScript code, regenerate the checked-in files with

```sh
cmake --build build --target update_html5canvas_test
```

and open `test/html5canvas/index.html` in a browser to look at them.

## Source code

| File | Contents |
| --- | --- |
| `main.cpp` | The command line tool |
| `codewriter.*` | `CodeWriter`, the paint device that records QtSvg's drawing for the code backends |
| `qpainterwriter.*` | The qpainter backend |
| `html5canvaswriter.*` | The html5canvas backend |
| `qpicturewriter.*` | The qpicture backend |
| `svglicense.*` | Reads the copyright and license lines of an SVG file |

## License

svg2paint is licensed under the GNU General Public License version 3, see [LICENSE](LICENSE).
