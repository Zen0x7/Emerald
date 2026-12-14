# Emerald

Librería C++ mínima de scaffolding para consumir la toolchain publicada en
`ghcr.io/zen0x7/toolchain:v1.0.0`. Expone una API básica en
`#include <emerald/version.hpp>`.

## Versión (un solo punto)

La versión vive **solo** en los tres números del inicio de `CMakeLists.txt`:

```cmake
set(EMERALD_VERSION_MAJOR 1)
set(EMERALD_VERSION_MINOR 0)
set(EMERALD_VERSION_PATCH 0)
```

Para bumpear, cambias esos números y reconfiguras. `project(VERSION ...)`,
`EMERALD_VERSION_*` y `EMERALD_VERSION` en el header se generan desde ahí.

## Uso

```cpp
#include <emerald/version.hpp>

int main() {
    auto v = emerald::version();          // {major, minor, patch, string}
    return emerald::packed() == 10000 ? 0 : 1;
}
```

Con CMake:

```cmake
find_package(Emerald CONFIG REQUIRED)
target_link_libraries(app PRIVATE emerald::emerald)
```

## CI

Tres workflows, todos corriendo dentro de las imágenes `v1.0.0` del toolchain:

| Workflow | Cuándo | Qué hace |
|---|---|---|
| `ci.yml` | push a `master`, tags `v*`, PR, manual | Matriz Alpine/Debian/Ubuntu × 7 variantes × amd64/arm64 (Alpine solo `release`/`debug`), configura con `/opt/toolchain/toolchain.cmake`, compila y corre `ctest`. |
| `stress.yml` | semanal + manual | Repite la suite 50 veces por variante con ASan/LSan/TSan/UBSan/Valgrind en Debian/Ubuntu × ambas arch. |
| `release.yml` | tags `v*` | Compila el release estático en Alpine para amd64 y arm64, corre tests, empaqueta el install tree y crea el GitHub Release con ambos artefactos. |

Los jobs con LSan/Valgrind usan `--cap-add=SYS_PTRACE` y
`--security-opt seccomp=unconfined` para que `ptrace` funcione dentro del
contenedor.

## Build local (dentro de una imagen del toolchain)

```bash
docker run --rm -v "$PWD":/src -w /src \
  ghcr.io/zen0x7/toolchain:v1.0.0-debug-debian \
  sh -c 'cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=/opt/toolchain/toolchain.cmake -DBUILD_TESTING=ON && cmake --build build -j4 && ctest --test-dir build --output-on-failure'
```
