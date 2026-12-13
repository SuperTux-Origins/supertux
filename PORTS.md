# PORTS.md — SuperTux multi-platform packaging

High-level packaging map. Platform quirks live in [PORTING.md](PORTING.md).
Process and standards live in [AGENTS.md](AGENTS.md). Tasks in [TODO.md](TODO.md).

Recipes adapted from [Pingus](https://github.com/Pingus/pingus) and
[Windstille](https://github.com/WindstilleTeam/windstille).

## Graphics targets

| Platform       | API            | Notes                          |
|----------------|----------------|--------------------------------|
| Desktop Linux  | OpenGL 3.3     | GLAD via `ProvideOpenGL.cmake` |
| Windows MinGW  | OpenGL         | grumnix prebuilts              |
| WebAssembly    | WebGL (ES2)    | `ENABLE_OPENGLES2=ON`          |
| Android        | GLES2          | NDK, SDLActivity               |
| R36S / ArkOS   | GLES2          | Hybrid toolchain + sysroot     |

## Flake outputs (planned / current)

| Output | Status | Path |
|--------|--------|------|
| `supertux-origins` | Working (desktop) | `supertux-origins.nix` |
| `supertux-origins-win32` / `-zip` | Working (packaging) | `flake.nix` |
| `supertux-origins-wasm` | Static SDL3 | `nix/wasm.nix` |
| `supertux-origins-android` / APK | Bundled SDL3 | `nix/android.nix` + `mk/android/` |
| `supertux-origins-arkos-sysroot` | Eoan arm64 packages | `nix/r36s.nix` |
| `supertux-origins-r36s` / PortMaster | Bundled SDL3 | `nix/r36s.nix` + `mk/r36s/` |

## Directory map

```
mk/
  cmake/SuperTux/     # Provide* modules, version, install
  emscripten/         # template.html.in, icons, patches
  wasm/               # build-app.sh, offline SDL scripts, serve.sh
  android/            # ndk-build scripts
  r36s/               # toolchain cmake, sysroot helpers, cxxabi shim
nix/
  wasm.nix            # emscriptenStdenv package
  android.nix         # reusable mkApk / SDL lib builders
  r36s.nix            # hybrid aarch64 + ArkOS sysroot
```

## SDL dependencies

All targets use SDL 3.4 or newer, SDL3_ttf, and the bundled stb_image decoder.
Linux uses the nixpkgs SDL3 and SDL3_ttf packages. MinGW, Android, WebAssembly
and R36S compile SDL3_ttf from the same pinned source with FreeType.

WebAssembly links static SDL3. Android packages libSDL3.so and SDLActivity.
Windows ships SDL3.dll. The R36S port ships libSDL3.so.0 built against
the Eoan sysroot. See [R36S packaging](mk/r36s/CROSSCOMPILE.md).

## Build examples

```bash
nix build .#supertux-origins
nix build .#supertux-origins-win32-zip
nix build .#supertux-origins-wasm
nix build .#supertux-origins-android
nix build .#supertux-origins-r36s-portmaster-zip
```
