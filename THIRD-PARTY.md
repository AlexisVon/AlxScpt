# Third-Party Components

`AlxScpt` itself is licensed under the MIT License (see [LICENSE](LICENSE)).

It has **zero external library dependencies** at build time and run time. The only third-party code bundled in this repository is a single-file copy of LZ4 for optional `.axp` bytecode compression:

| Component | Version | License | Location | Full Text |
| :--- | :--- | :--- | :--- | :--- |
| **LZ4** (`lz4.c` / `lz4.h`) | 1.10.0 | BSD-2-Clause | `src/lz4/` | [licenses/lz4.txt](licenses/lz4.txt) |

AES-256-GCM encryption and SHA-256 / HKDF verification for `.axp` products are implemented directly in `src/alxbase/` with optional x86-64 AES-NI / SHA-NI acceleration and scalar fallbacks, requiring neither OpenSSL nor any system crypto library (Windows links `bcrypt` for OS CSPRNG `BCryptGenRandom`).
