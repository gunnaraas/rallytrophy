# Documentation index

What the game does and how it is built, read from the source in [`src/`](../src) and [`include/`](../include).
Compiler notes, function maps and the state of the matching work are in [`analysis/`](../analysis/README.md).

- [Architecture](architecture/overview.md): what the project covers and how the program is put together.
- [How the game behaves](behaviour/README.md): timing, floating point, physics, computer drivers, races, menus, sound, network, renderer, bugs of the original.
- [File formats](formats/README.md): every format the game reads or writes, proved by readers on all real files.

## Single subjects

- [Scene nodes](analysis/scene-object.md): tree, world matrices, bounds, lights of a node, culling.
- [Bounding spheres](analysis/bounding-sphere.md): a small sphere around the points of a model.
- [Effects of a car](analysis/car-effects.md): particles, rain, lamp glow, dirt, cockpit view.
