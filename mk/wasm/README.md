# WebAssembly packaging (SuperTux Origins)

Origins already has:

- `if(EMSCRIPTEN)` USE_FLAGS in `CMakeLists.txt` (FULL_ES2, exceptions,
  GROWABLE_ARRAYBUFFERS=0, FORCE_FILESYSTEM, preload `@/data`)
- `mk/emscripten/template.html.in` shell

This directory adds Pingus-style helper scripts for optional offline static
SDL builds and a simple static file server.

## Primary path

```bash
nix build .#supertux-origins-wasm
```

The flake builds static SDL3 offline and links SDL3_ttf with FreeType.

## Scripts

- `scripts/build-app.sh` — emcmake orchestration (defaults: `supertux-origins`)
- `scripts/build-sdl3.sh` / `build-zlib.sh` — offline static ports
- `scripts/serve.sh` — local HTTP server for the HTML/JS/WASM output
