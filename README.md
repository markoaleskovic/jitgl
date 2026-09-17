# JITGL

A JIT-compiled OpenGL/GLSL live-coding environment. You write C++ scene code and GLSL shaders inside the app, it recompiles your C++ on every save using Clang's `clang::Interpreter`, and hot-swaps the new code into the running render loop. No restart, no losing your GPU context.

This started as my bachelor's thesis project ("Development of a minimal environment for OpenGL and shader programming").

## What it does

- Edit `scene.cpp` and your shaders live, see changes without restarting the app
- Five optional entry points per workspace: `init`, `update`, `dispatchCompute`, `renderFrame`, `shutdown`
- State survives hot-swaps: GPU object handles, ints, floats, and a scratch buffer stay put across reloads
- An ABI hash check catches when you change the shape of your persistent state and clears it instead of letting you read garbage
- GLSL uniforms get UI controls automatically from comment annotations, e.g. `// @range(0, 10) @color @group("Camera")`
- Multiple workspaces can be chained into a render pipeline, passing textures between passes
- Basic LAN sharing so you can send a workspace to someone else on the network

## How it works, roughly

Compilation happens on a separate thread. Editing a file triggers a debounce, then the compile thread builds a fresh `clang::Interpreter`, parses and executes your code, and looks up the five entry point symbols. There's a syntax preflight first (a forked `clang++ -fsyntax-only` with rlimits), so a crash in your code doesn't take down the live interpreter. Once compilation succeeds, the main thread swaps the old program out for the new one.

## Stack

- C++20, CMake
- Clang/LLVM (`clang::Interpreter`, ORC JIT) for the JIT itself
- OpenGL 3.3 core via GLAD 2
- GLFW 3.4 for windowing/input
- Dear ImGui

Linux and Windows. No macOS support (a few low-level bits, like the console redirect, are Linux-only).

## Building
Project not yet refined for easy installation and building, soon.
