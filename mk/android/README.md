# SuperTux Origins on Android

```sh
nix build .#supertux-origins-android-arm64-v8a
nix build .#supertux-origins-android
```

The first command builds a single ABI. The second includes armeabi-v7a,
arm64-v8a and x86_64. The shared `supertux-origins-android-sdl-libs`
output builds libSDL3.so with ndk-build and compiles SDLActivity from
the same SDL release. The game exports SDL_main via SDL_main.h.

The APK build stages SDL3_ttf sources in jni/src/ttf alongside the game
and builds FreeType as a static module. The game loads images through
stb_image and writes screenshots through SDL3. Audio uses OpenAL.
