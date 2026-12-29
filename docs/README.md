# Documentation index

This folder contains readable analysis and architecture notes. Function-level
matching maps, compiler notes, and the active work queue are under
[`analysis/`](../analysis/README.md).

## Start here

- [Architecture and scope](architecture/overview.md): what the decomp covers
  and how the matching workflow fits together.
- [Main loop and timing](behaviour/main-loop.md): startup, frame and simulation step.
- [Shipped documentation inventory](analysis/shipped-docs.md): manuals and
  text files found with the game.
- [String inventory](analysis/strings.md): strings grouped by subsystem.
- [File formats](formats/README.md): every format the game reads or writes, from the source, proved by readers on all real files.
- [How the game behaves](behaviour/README.md): timing, floating point, physics, computer drivers, renderer and Windows interfaces, bugs of the original.

## Subsystem analysis

- [Input initialization](analysis/input-initializers.md),
  [keyboard deque](analysis/keyboard-deque.md), and
  [mouse position](analysis/mouse-position.md).
- [Scene objects](analysis/scene-object.md),
  [bounding spheres](analysis/bounding-sphere.md),
  [view objects](analysis/view-object.md), and
  [HUD geometry](analysis/hud-geometry.md) and
  [trail queue drawing](analysis/trailqueue-draw.md).
- [Parallel shadow rendering](analysis/parallel-shadow-render.md).
- [Effects of a car](analysis/car-effects.md): particles, rain, lamp glow, dirt, cockpit view;
  [skid-mark rendering](analysis/skid-render.md),
  [skid-mark construction](analysis/skid-mark-constructor.md), and
  [wheel-spray rendering](analysis/wheel-spray-render.md).
- [Menu drawing](analysis/menu-row-drawing.md),
  [menu toggles](analysis/menu-toggle.md),
  [menu volume](analysis/menu-volume.md),
  [sound-menu layout](analysis/sound-menu-layout.md),
  [track-menu layout](analysis/track-menu-layout.md),
  [main-menu layout](analysis/main-menu-layout.md),
  [race-options layout](analysis/race-options-layout.md),
  [graphics-menu layout](analysis/graphics-menu-layout.md),
  [game-mode layout](analysis/game-mode-layout.md),
  [network-options setup](analysis/network-options-setup.md),
  [network-options rectangles](analysis/network-options-rects.md),
  [lobby hit boxes](analysis/lobby-hit-boxes.md),
  [lobby panels](analysis/lobby-panels.md),
  [tire configuration loader](analysis/tire-config-loader.md),
  [sound-menu frame](analysis/sound-menu-frame.md),
  [modal confirmation](analysis/modal-confirmation.md),
  [modal result loop](analysis/modal-result-loop.md),
  [player-name menu setup](analysis/player-name-setup.md),
  [player-name plate drawing](analysis/player-name-plate.md),
  [player-name hit rectangles](analysis/player-name-build-rects.md),
  [track-book quad drawing](analysis/trackbook-draw.md),
  [service-menu geometry](analysis/service-menu-pages.md), and
  [menu setup lifetimes](analysis/menu-setup-lifetimes.md).
- [Scene-entry destructor thunk](analysis/scene-entry-destructor-thunk.md).
- [Texture upload helper](analysis/model-texture-upload.md).
- [Image lookup-table initializer](analysis/model-image-lut.md).
- [Mesh-colour helper](analysis/model-mesh-colour.md).
- [Networking session](analysis/networking-session.md),
  [language parsing](analysis/language-parser.md), and
  [WinMain startup](analysis/winmain-startup.md).

## Function maps

The complete set of function maps is in `analysis/range-*.md`.
