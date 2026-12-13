{ self
, stdenv
, lib

, cmake
, pkg-config
, makeWrapper ? null
, libGL ? null

, sdl3
, sdl3-ttf

, glm
, mcfgthreads ? null
, physfs
, logmich
, sexpcpp
, squirrel ? null
, tinycmmc
, strutcpp
, miniswig
, wstsound
, priocpp
, xdgcpp
, gtest

, openxr-loader ? null
, libuuid ? null
, libglvnd ? null
, vulkan-loader ? null
, useGLES2 ? false
, versionFull ? null
}:

let vr = stdenv.hostPlatform.isLinux && !useGLES2; in
stdenv.mkDerivation rec {
  pname = "supertux-origins";
  # Prefer flake-supplied version (VERSION + revCount + hash). Fallback reads
  # VERSION at build time via CMake if null.
  version =
    if versionFull != null then versionFull
    else lib.strings.removeSuffix "\n" (builtins.readFile ./VERSION);

  src = lib.cleanSource ./.;

  patchPhase = ''
    substituteInPlace config.h.cmake \
       --replace "#define _SQ64" ""
  '';

  strictDeps = true;

  # Unit tests (tests/, gtest) only run on native builds.
  doCheck = stdenv.buildPlatform.canExecute stdenv.hostPlatform;

  cmakeFlags = [
    "-DINSTALL_SUBDIR_BIN=bin"
    "-DSUPERTUX_BUILD_TESTS=${if doCheck then "ON" else "OFF"}"
    "-DPROJECT_VERSION_FULL=${version}"
  ] ++
  lib.optional vr "-DENABLE_OPENXR=ON" ++
  lib.optional useGLES2 "-DENABLE_OPENGLES2=ON";

  # Transitive runtime DLLs (ogg, vorbis, opus, zlib, …) live under dependency
  # store paths, not only the top-level package bin/. Scan the buildInputs
  # closure so Wine/flat packages get a complete set.
  # Only runtime (target) deps — never nativeBuildInputs. Closing over cmake /
  # pkg-config / miniswig under hostPlatform=x86_64-windows tries to evaluate
  # Linux bash for the Windows host and fails flake check.
  windowsDllRoots = lib.optionals stdenv.hostPlatform.isWindows (
    lib.closePropagation (
      buildInputs
      ++ lib.optional (mcfgthreads != null) mcfgthreads
      ++ [ stdenv.cc.cc ]
    )
  );

  postFixup =
    lib.optionalString vr ''
      patchelf --add-rpath ${lib.makeLibraryPath [ libuuid libglvnd vulkan-loader ]} "$out/bin/supertux-origins"
    '' +
    (lib.optionalString stdenv.hostPlatform.isWindows ''
       # nixpkgs splits SDL3.dll (out) from the import library (lib).
       install -Dm755 ${sdl3.out}/bin/SDL3.dll "$out/bin/SDL3.dll"
       # Materialize runtime DLLs into $out/bin for Wine / redistribution.
       # Transitive audio deps (libogg → ogg.dll) live under dependency store
       # paths; scan the buildInputs closure and add MinGW import-name aliases.
       mkdir -p $out/bin
       materialize_dll() {
         local src="$1"
         [ -f "$src" ] || return 0
         local base dest tmp
         base=$(basename "$src")
         dest="$out/bin/$base"
         tmp="$dest.tmp.$$"
         cp -L "$src" "$tmp"
         mv -f "$tmp" "$dest"
       }
       alias_dll() {
         # PE imports often use undecorated names (ogg.dll) while MinGW
         # packages install libogg-0.dll — provide both.
         local from="$1" to="$2"
         if [ -f "$out/bin/$from" ] && [ ! -e "$out/bin/$to" ]; then
           cp -L "$out/bin/$from" "$out/bin/$to"
         fi
       }
       for f in "$out/bin"/*.dll; do
         [ -e "$f" ] || continue
         if [ -L "$f" ]; then
           materialize_dll "$f"
         fi
       done
       for root in ${lib.escapeShellArgs (map toString windowsDllRoots)}; do
         [ -d "$root" ] || continue
         find "$root" \( -path '*/bin/*' -o -path '*/lib/*' -o -path '*/bin' -o -path '*/lib' \) \
           -type f -iname '*.dll' 2>/dev/null | while read -r src; do
           materialize_dll "$src"
         done
         # Also a shallow full-tree pass for packages that install DLLs oddly.
         find "$root" -maxdepth 3 -type f -iname '*.dll' 2>/dev/null | while read -r src; do
           materialize_dll "$src"
         done
       done
       alias_dll libogg-0.dll ogg.dll
       alias_dll libogg.dll ogg.dll
       alias_dll libvorbis-0.dll vorbis.dll
       alias_dll libvorbisfile-3.dll vorbisfile.dll
       alias_dll libopus-0.dll opus.dll
       alias_dll libopusfile-0.dll opusfile.dll
       alias_dll libmodplug-1.dll modplug.dll
       alias_dll libmpg123-0.dll mpg123.dll
     '');

  nativeBuildInputs = [
    cmake
    pkg-config
    miniswig
    # CMake modules only; must be native so cross builds find them via
    # CMAKE_PREFIX_PATH (not the MinGW target prefix).
    tinycmmc
  ]
  ++ (lib.optional stdenv.hostPlatform.isLinux makeWrapper);

  buildInputs = [
    sdl3
    glm
    physfs
    logmich
    sexpcpp
    strutcpp
    wstsound
    priocpp
    # checkInputs
    gtest
  ]
  ++ lib.optional (!stdenv.hostPlatform.isWindows) sdl3-ttf
  ++ lib.optional vr openxr-loader
  ++ lib.optional (libGL != null) libGL
  ++ lib.optional (squirrel != null) squirrel
  ++ (lib.optional (!stdenv.hostPlatform.isWindows) xdgcpp);

  meta = with lib; {
    description = "SuperTux (Origins) — 2D platform game";
    homepage = "https://github.com/SuperTux-Origins/supertux";
    license = licenses.gpl3Plus;
    platforms = if stdenv.hostPlatform.isWindows
                then [ "x86_64-windows" ]
                else platforms.linux;
    mainProgram = "supertux-origins";
  };
}
