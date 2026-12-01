# JITGL

A little playground for OpenGL. You write C++ and GLSL right inside the app, stop typing for a couple of seconds, and the picture updates. No rebuilding, no restarting.

I started it as my bachelor's thesis ("Development of a minimal environment for OpenGL and shader programming"), and it's still a work in progress.

## What you can do with it

- **Edit live.** Each workspace is just a `scene.cpp` and a `shader.glsl`. Change either one and it hot-swaps into the running scene.
- **Break things.** Errors get highlighted on the line they're on, and the last working version keeps running while you fix them.
- **Keep your state.** GPU handles, numbers and a small buffer survive reloads, so your animation doesn't have to start over every time.
- **Get sliders for free.** Add a comment like `// @range(0, 10)` or `// @color` to a uniform and you get a control for it.
- **Mess with time.** Pause it, slow it down, or loop a section.
- **Share stuff.** Export a workspace to a file, or send it to someone on the same network.

New to OpenGL? Open **Help -> Open OpenGL Basics Workspace**. It's a ring of spinning cubes with a bunch of small experiments to try in the code.

## How it works

1. You stop typing for two seconds, so your file gets saved and checked.
2. Your graphics driver test-compiles the shaders, and a separate `clang++` process checks the C++.
3. If that's all good, Clang's interpreter compiles the C++ in memory on a background thread.
4. The app swaps the new code in and carries on rendering.

Your scene talks to the app through four functions: `init`, `update`, `renderFrame` and `shutdown`. You only need to write the ones you use.

One heads up: your code runs inside the app itself. Compile errors are harmless, but a bad pointer can still take the whole thing down.

## Building

This branch is Linux only. You'll need CMake 3.22+, a C++20 compiler, Clang and LLVM with their dev files (I'm on 23), and the usual OpenGL, X11/Wayland and GTK 3 dev packages. CMake downloads the rest.

```bash
cmake -S . -B build
cmake --build build -j
cd build && ./jit_ide
```

Run it from the `build` folder, otherwise it won't find its assets.

## The other branches

I threw a lot of features at this and then decided to go back to basics. `main` is the simpler version I'm focusing on now. The older experiments, like render pipelines, mesh loading and video recording, are in `linux-experimental`, and there's a Windows port in `windows-experimental`.

## Built with

C++20, OpenGL 3.3, Clang/LLVM, GLFW, GLAD, Dear ImGui and ImGuiColorTextEdit.
