# Contributing to `Surv engine`

Thank you for your interest in contributing to `Surv engine`! This document outlines the development rules, code style, and workflow for submitting changes to the project.

# 0. Requirements

To work with this repository properly, you'll need:

1. `CMake`
   
   **Arch-based**:
   ```bash
   sudo pacman -S cmake
   ```
   **debian-based**:
   ```bash
   sudo apt-get install cmake
   ```
2. `Build Essential`:
   
   **Arch-based**:
   ```bash
   sudo pacman -S base-devel
   ```
    
   **Debian-based**:
   ```bash
   sudo apt-get install build-essential
   ```
3. `GLFW dependencies` (X11/Wayland headers for Linux):

   **Arch-based**
   ```bash
   sudo pacman -S libx11 libxrandr libxinerama libxcursor libxi
   ```

   **Debian-based**
   ```bash
   sudo apt-get install xorg-dev
   ```

# 1. Environment setup and build

This repository uses Git Submodules for third-party libraries (glfw, glad, cglm). Make sure to initialize them when cloning:

```bash
git clone --recursive https://github.com/stalker57241/survengine survengine
cd survengine
```

If you have already cloned the repository without the `--recursive` flag, run following command in the project folder:

```bash
git submodule update --init --recursive
```

## Compilation using CMake

```bash
mkdir build/ && cd build/
cmake ..
cmake --build .
```

# 2. Git workflow

Fork the repository and create a new branch from the up-to-date default branch (`root`).
Use descriptive prefixes for your branches:
- `feat/<name>` new feature. (e.g., `feat/ssbo`)
- `fix/<name>` bug fix. (e.g., `fix/remove-extra-memory-allocation`)
- `docs/<name>` documentation updates.
- `refactor/<name>` code refactoring without changing behavior.
- `chore/<name>` maintenance tasks, such as CI/CD setup.

# 3. C code style

Please adhere to the consistent coding style used across the codebase:

- **Language standard**:
  - `C11`. (_no compiler-specific extensions unless properly isolated_)
  - `C++11`. (for [`VMA`](https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator) compilation)
- **Naming conventions**:
  - **Public functions**:
      - `core`: prefix `surv` + `PascalCaseFunction` name. (e.g., `survLoadScene`)
      - `render`: prefix `survR` + `PascalCaseFunction` name. (e.g., `survRCreateBuffer`)
  - **Types and structs**: 
    - `PascalCase` for structs. (e.g., `Scene`)
  - **Variables and struct fields**: `snake_case`.
  - **Macros and constants**: `UPPER_SNAKE_CASE`.
- **Memory management**:
  - Every resource allocation/creation function (`survCreate...`, `survSpawn...`) must have a matching cleanup function (`survDestroy...`, `survDrop...`).
  - Before submitting a PR, ensure your code has no memory leaks (verify using Valgrind or AddressSanitizer).

# 4. Pull request checklist

- [ ] The code compiles without new compiler warnings. (`-Wall -Wextra`)
- [ ] Existing examples in the `examples/` directory build and run properly.
- [ ] If new public API was added, header comments (`include/surv/`) and documentation are updated.
- [ ] No temporary build artifacts or local IDE configuration files are committed.

# 5. Reporting Bugs and Feature Requests

If you found a bug or want to propose a new feature:

1. Check the open [Issues](https://github.com/stalker57241/survengine/issues) to see if the topic is already being discussed.
2. Create a [new Issue](https://github.com/stalker57241/survengine/issues/new/choose) using the appropriate template and provide detailed steps to reproduce or explain your idea.
