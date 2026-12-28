# 3D Viewer

A 3D model viewer for Wavefront OBJ files written in C++17 using Qt 6 and OpenGL 3.3 Core. It supports geometry loading, model normalization, multiple display modes, lighting configuration, and persistent settings between sessions.
![Wireframe mode](docs/screenshots/wireframe.png)

## Features

- Load OBJ models: vertices `v`, normals `vn`, faces `f`.
- Support negative indices and comments in OBJ files.
- Triangulate polygons with an arbitrary number of vertices.
- Reconstruct missing normals from adjacent triangles.
- Normalize the model: center and scale into the `[-1, 1]` range.
- Display modes: `Wireframe`, `Flat`, `Smooth`.
- Central and parallel projections.
- Configure background color, line color, line width, and line style.
- Configure vertex style, size, and color.
- Configure light position and color.
- Save a screenshot of the current frame.
- Persist settings via `QSettings`.

## Architecture

The core does not depend on Qt and is split into layers:

- `geometry` — `Scene`, `Figure`, `Vertex`, `Edge`, `Triangle`.
- `io` — `FileReader`, OBJ parsing.
- `math` — `TransformMatrix`, `TransformMatrixBuilder`.
- `normalization` — figure normalization.
- `facade` — `Facade`, a single interface for scene operations.
- `scene_drawer.h` — abstract drawing interface.

Qt layer:

- `MainWindow` — controls and settings.
- `Controller` — connects UI signals to `Facade` calls.
- `GLWidget` — OpenGL widget, shaders, VAO/VBO.
- `QTSceneDrawer` — converts `Scene` into `float` arrays for lines, points, and triangles.

Main classes and their roles:

| Class | Role |
|---|---|
| `Facade` | Load scene, apply transformations, trigger drawing, return operation result |
| `SceneDrawerBase` | Abstract scene drawing interface |
| `QTSceneDrawer` | Prepare data for `GLWidget` |
| `Controller` | Handle user actions and pass them to `Facade` |
| `GLWidget` | Manage OpenGL resources and rendering |
| `TransformMatrix` | Matrix transformations for points and normals |

## Technology Stack

- C++17
- Qt 6: `Widgets`, `OpenGL`, `OpenGLWidgets`
- OpenGL 3.3 Core Profile
- GLSL `#version 330 core`
- Make

## Project Structure

```text
3DViewer/
├── 3DViewer/
│   ├── main.cc
│   ├── geometry/
│   │   ├── scene.h
│   │   └── scene.cc
│   ├── io/
│   │   ├── file_reader.h
│   │   └── file_reader.cc
│   ├── math/
│   │   ├── trasform_matrix.h
│   │   └── trasform_matrix.cc
│   ├── normalization.h
│   ├── normalization.cc
│   ├── facade/
│   │   ├── facade.h
│   │   └── facade.cc
│   └── scene_drawer.h
├── controller/
│   ├── controller.h
│   └── controller.cc
├── ui/
│   ├── QT_main_window.h
│   ├── QT_main_window.cc
│   ├── QT_OpenGLWidget.h
│   ├── QT_OpenGLWidget.cc
│   ├── QT_scene_drawer.h
│   ├── QT_scene_drawer.cc
│   └── GPU_resources.cc
└── CMakeLists.txt 
```

## Build and Run

Requirements:

    Compiler with C++17 support.

    Qt 6 with Widgets, OpenGL, OpenGLWidgets modules.

    OpenGL 3.3 Core.

Linux / macOS:
```text
make
./build/3DViewer
```
## Controls
Action	UI element
Load model	Load file
Move scene	Move group, X/Y/Z fields, Apply
Rotate scene	Rotate group, X/Y/Z fields, Apply
Scale scene	Transform group, X/Y/Z fields, Apply
Select projection	Projection
Configure background	Background
Configure lines	Line color, Line style, Line width
Configure vertices	Vertex style, Vertex color, Vertex size
Switch display mode	Wireframe, Flat, Smooth
Configure light	Light position, Light RGB
Save screenshot	Save screenshot

After pressing Apply, move and rotate fields are reset to 0, and scale fields are reset to 1