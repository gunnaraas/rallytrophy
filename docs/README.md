# Documentation index

What the game does and how it is built, read from the source in [`src/`](../src) and [`include/`](../include).
Compiler notes, function maps and the state of the matching work are in [`analysis/`](../analysis/README.md).

- [How the program is built up](architecture/overview.md): the entrance, with a way through the source.
  - [Modules](architecture/modules.md): every source file by subsystem, and who calls whom.
  - [Objects](architecture/objects.md): the big objects, their lifetimes and owners, class hierarchies, globals, caches.
  - [Libraries](architecture/libraries.md): what is not game code, and how the program uses it.
- [How the game behaves](behaviour/README.md): timing, floating point, physics, computer drivers, races, effects, stage, race display, menus, sound, network, renderer, bugs of the original.
- [File formats](formats/README.md): every format the game reads or writes, proved by readers on all real files.

## Single subjects

- [Scene nodes](analysis/scene-object.md): tree, world matrices, bounds, lights of a node, culling.
- [Bounding spheres](analysis/bounding-sphere.md): a small sphere around the points of a model.
