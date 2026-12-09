# Game Engine Alpha

Custom game engine and editors. Just a playground to test ideas.

## Features

* **Single Executable:** Editors and engine in the same executable.
* **Minimum External Dependencies:** xxh64 for hashes, OpenFBX to import fbx files, DX12 for rendering.
* **Assets:** Assets identified with unique ids and can be moved or renamed without loosing references.
* **Widgets:** Editors are made using a custom widgets library. Widgets are rendered using the dx12 renderer.
* **Data Reflection:** Each asset uses reflection for serialization and authoring in editors.

## Library Stack

<table>
  <tr><td colspan="3" align="center">Alpha</td></tr>
  <tr><td colspan="3" align="center">Editors</td></tr>
  <tr><td colspan="3" align="center">Widgets</td></tr>
  <tr><td>Systems</td><td>Resources</td><td>Importers</td></tr>
  <tr><td>OsWin</td><td>Rendering</td><td>Inputs</td></tr>
  <tr><td colspan="3" align="center">Core</td></tr>
</table>

* **Core:** Lowest level library containing basic structures like math, singleton, container, etc. 
* **OsWin:** Wrapper for everything Os specific like window or events.
* **Rendering:** DirectX12 renderer. (TODO : split into a dx12 low level wrapper and a rendering library)
* **Inputs:** Wrapper for every inputs : keyboard, mouse, controllers.
* **Systems:** Library for game systems like loaders, base entities and components.
* **Resources:** Resources files used throughout the project like icon, ui bitmaps, etc.
* **Widgets:** Widgets library used to render all the editors.
* **Editors:** Tools to edit the assets.
* **Alpha:** The game. Contains code specific to this game. Generic things should be moved down to Systems.

## Videos

### Demo Level Editor 1

[![Video Title](https://img.youtube.com/vi/eW_1YTGKfKI/0.jpg)](https://www.youtube.com/watch?v=eW_1YTGKfKI)

### Demo Level Editor 2 : Narshe

[![Video Title](https://img.youtube.com/vi/gf8TF8cNF2g/0.jpg)](https://www.youtube.com/watch?v=gf8TF8cNF2g)

### Demo Material Editor 1

[![Video Title](https://img.youtube.com/vi/Aku3pE6Gdn4/0.jpg)](https://www.youtube.com/watch?v=Aku3pE6Gdn4)

### Demo Material Editor 2 : Emissive

[![Video Title](https://img.youtube.com/vi/yeklRhOAYJ8/0.jpg)](https://www.youtube.com/watch?v=yeklRhOAYJ8)

### Demo Particle System

[![Video Title](https://img.youtube.com/vi/XrkEXdsYCYw/0.jpg)](https://www.youtube.com/watch?v=XrkEXdsYCYw)
