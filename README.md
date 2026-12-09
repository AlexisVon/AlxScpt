# AlxScpt

A standalone, zero-external-dependency, 64-bit C++11+ register-bytecode script engine extracted from [AlxLib](https://github.com/AlexisVon/AlxLib).

- **Pure state machine by default**: without host-registered extensions (`set_extend`), a script has no file I/O, no network, no subprocesses, and not even `sqrt` — every capability enters explicitly through the host.
- **Zero external dependencies**: C++11+ standard library and OS primitives only (`pthread` on Linux/Unix, `bcrypt` for OS CSPRNG on 64-bit Windows). Single-file `lz4.c`/`lz4.h` is bundled directly in `src/lz4/`.
- **Flat public surface**: 11 headers in `include/`, single entry `#include <ascript.h>`, multi-file `src/` layout to avoid single-TU template OOM and MSVC `C1128`.
- **64-bit SBO value model**: `variant` with 8-byte small-buffer optimization, COW `bytes`, ordered B-tree `varmap`, and `anyptr` host handles.
- **Encrypted bytecode products (`.axp`)**: built-in LZ4 compression + self-contained AES-256-GCM (HKDF-SHA256, per-section random nonces, header AAD) with pre-decode `hook_event::verify`.

---

## Quick Start

### 1. Build (CMake >= 3.16, 64-bit only)

Two build modes share one `CMakeLists.txt`:

| Mode | CMake Flags | Output | `link` Plugins (`dlopen` / `LoadLibrary`) |
| :--- | :--- | :--- | :--- |
| **Mode A (default)** | `-DALXSCPT_SHARED=OFF` | Single static archive `libalxscpt.a` (`alxscpt.lib`) | **Disabled** (`ALEXISLIB_STATIC=1` compiles out `dlopen` and `-ldl`; prevents split type registries across static hosts and `.so`/`.dll` plugins) |
| **Mode B (shared)** | `-DALXSCPT_SHARED=ON` | Split `libalxbase.so` + `libalxscpt.so` (`.dll` on Windows) | **Enabled** (host and plugins share one `alxbase` type registry and heap) |

```bash
# Mode A: single static library (C++11 default on GCC/Clang, C++14 default on MSVC)
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j7
./build/bin/alxscpt_minimal

# Mode B: split shared libraries (for hosts loading external `link` plugins)
cmake -B build-shared -DALXSCPT_SHARED=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-shared -j7
./build-shared/bin/alxscpt_minimal
```

Windows (64-bit MSVC):
```powershell
cmake -B build
cmake --build build --config Release
.\build\bin\Release\alxscpt_minimal.exe
```

### 2. Minimal Embedding Example

See [example/minimal.cpp](example/minimal.cpp) (only `#include <ascript.h>`):

```cpp
#include <ascript.h>
#include <cstdio>

int main() {
    alx::script::engine* eng = alx::script::engine::create();
    eng->set_extend("add", [](alx::script::fwrap& _fw) {
        _fw.freturn(alx::variant(_fw[0].to<alx::int_64>() + _fw[1].to<alx::int_64>()));
    });

    const alx::bytes src("var s = 0; for (var i = 1; i <= 10; i += 1) { s = $add(s, i); } return s;");
    alx::script::result r = eng->exec(alx::bytes_view(src), "");
    std::printf("result = %lld\n", static_cast<long long>(r.value.to<alx::int_64>()));
    delete eng;
}
```

### 3. CMake Integration

```cmake
add_subdirectory(AlxScpt)
target_link_libraries(your_app PRIVATE alxscpt)
```

Only `include/` is added to your target's include path.

---

## Documentation

- [Language Specification](doc/lang.md) — syntax, types, scoping, closures, error model, `.axp` modules
- [C++ Host API](doc/api.md) — `engine`, `fwrap`, `compile_options`, `hook_event`, `yield`
- [Architecture & VM Design](doc/design.md) — register bytecode VM, compiler passes, memory model
- [Benchmarks](doc/bench.md) · [Notes & Caveats](doc/notice.md)
- Core value container docs (`variant`, `bytes`, `varmap`, `anyptr`) live upstream in [AlxLib/doc/base](https://github.com/AlexisVon/AlxLib/tree/main/doc/base).

---

## Verification

Backed by the upstream `AlxLib v2.1.3` verification matrix:

- **C++11–C++23 compilation**: 48/48 translation units pass under `-std=c++11`, `-std=c++14`, `-std=c++17`, `-std=c++20`.
- **GTest matrix (24/24 PASS on Linux + Windows MSVC)**:
  - Clang 18.1 (`-O0`..`-O3` × `C++17`/`20`/`23`), GCC 13.3 (`-O0`/`-O1` × `C++17`/`20`/`23`), GCC 16.2 (`-O2`/`-O3` × `C++17`/`20`/`23`), and MSVC `19.52.37029` x64 (VS 2026 / Windows SDK `10.0.26100.0`).
  - Covers `alxscpt_test` (1,255 cases) and `alxbase_test` (562 cases), including exception unwinding across VM frames and `variant`/`anyptr` lifetimes.
- **Coverage-guided Fuzzing (ASan + UBSan)**: 13.94M+ executions across source and `.axp` bytecode decode/exec targets with 0 crashes.
- **3-way Differential Replay**: 10,236 corpus units (`corpus-scpt` + `corpus-product` + `seeds`) replayed across `v2.1.1 C++17 -O3`, `v2.1.2 C++17 -O3`, and `v2.1.2 C++11 -O3` — 0 crashes, 0 diffs.
- **Static vs. shared differential (`v2.1.3`)**: the same 10,236 units replayed against shared and static `AlxLib v2.1.3` engine builds — 3 units differed, all `link` statements refused with `disabled in static build`; 0 other behavioral differences.

---

## The stack

Four repositories, one engine:

| Repository | Role |
|---|---|
| **[AlxLib](https://github.com/AlexisVon/AlxLib)** | Foundation library — base types, crypto, compression, networking, SQLite; the upstream source everything else is built from. |
| **[AlxScpt](https://github.com/AlexisVon/AlxScpt)** | Standalone zero-external-dependency C++11+ engine extracted from AlxLib: one `ascript.h`, embedded LZ4, `.axp` bytecode with AES-256-GCM. |
| **[AlxRun](https://github.com/AlexisVon/AlxRun)** | Compile-time closed MCP sandbox for AI agents, built on AlxScpt — no shell, no network, no subprocesses. |
| **[AScript](https://github.com/AlexisVon/AScript)** | Qt6 IDE and debugger for the same language — machine vision (OpenCV) and industrial PLC (CIP/EtherNet-IP). |

AlxScpt is synced unidirectionally from AlxLib; the engine and value containers are fixed upstream.

## License

MIT License — see [LICENSE](LICENSE) and [THIRD-PARTY.md](THIRD-PARTY.md).
