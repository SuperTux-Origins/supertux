# SuperTux Origins on R36S

Build the PortMaster archive on Linux with the Nix flake.

```sh
nix build .#supertux-origins-r36s-portmaster-zip
```

The other outputs are `supertux-origins-arkos-sysroot` for inspecting headers
and libraries, `supertux-origins-r36s` for the installed game, and
`supertux-origins-r36s-portmaster` for the unpacked port.

The sysroot is assembled from pinned Ubuntu 19.10 arm64 packages. The
package paths and SHA-256 digests in `nix/r36s.nix` come from the Eoan
`main` and `universe` arm64 Packages indexes at old-releases.ubuntu.com.
Update the library and development packages together. Absolute symlinks
must resolve inside the extracted sysroot.

SDL3 is built for KMS/DRM, EGL/GLES, ALSA and evdev/udev. Keep the port's
`libs/` directory with the binary. The launcher adds it to
`LD_LIBRARY_PATH` and passes PortMaster's mapping to the SDL gamepad API
through `SDL_GAMECONTROLLERCONFIG`. For manual testing use a free virtual
terminal and `SDL_VIDEO_DRIVER=kmsdrm`. Check the 640×480 fullscreen mode,
D-pad, analog sticks, audio and exit on the handheld.
