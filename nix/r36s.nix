# R36S / ArkOS. Build SDL3 and its device sysroot as in Kurvenrausch.
{ pkgs }:

let
  inherit (pkgs) lib stdenv stdenvNoCC cmake pkg-config zip glm;
  # eoan arm64 packages: glibc, the kernel headers, GCC 9's runtime and
  # libstdc++ headers, and the headers (with the libraries they name) SDL3's
  # KMS/DRM, EGL/GLES, ALSA and udev code is built against; SDL3 loads those
  # libraries from the device at run time.
  debs = [
    { file = "pool/main/g/glibc/libc6_2.30-0ubuntu2_arm64.deb"; sha256 = "4853da1e3c9eae109708b30dc5df00b7ced888c09f0e77bf6731015a97fb859a"; }
    { file = "pool/main/g/glibc/libc6-dev_2.30-0ubuntu2_arm64.deb"; sha256 = "a0b1860c16c50934a5fe3206ac386267d24b015b0ab677005d38e60ac1d27823"; }
    { file = "pool/main/l/linux/linux-libc-dev_5.3.0-18.19_arm64.deb"; sha256 = "7575a37b1abf722f950fa8202c49f24b9c887dcf8e1f97bad15b555cb8c483de"; }
    { file = "pool/main/g/gcc-9/libgcc1_9.2.1-9ubuntu2_arm64.deb"; sha256 = "81dfdee2c50f13dab98967b0062e51f1cebb967f407e3593c5a77ed2146ea008"; }
    { file = "pool/main/g/gcc-9/libstdc++6_9.2.1-9ubuntu2_arm64.deb"; sha256 = "5af692b4ecf237979411acf74b7319785e09dd3450a917a94f3ea65cd260436e"; }
    { file = "pool/main/g/gcc-9/libstdc++-9-dev_9.2.1-9ubuntu2_arm64.deb"; sha256 = "aa0efe55ba5002e2d3572271b6c0106dfb59f7a6c61be0a0c406c4836e12472b"; }
    { file = "pool/main/g/gcc-9/libgcc-9-dev_9.2.1-9ubuntu2_arm64.deb"; sha256 = "4e4a83c4d83471eff726fd819b4e5d266fd01c0fbb66f1376718b78bfd4ae116"; }
    { file = "pool/main/libd/libdrm/libdrm-dev_2.4.99-1ubuntu1_arm64.deb"; sha256 = "69071f9360391bdf3ec9a3842aef851b05aac363e9c35b89a8c31f8227d31af5"; }
    { file = "pool/main/libd/libdrm/libdrm2_2.4.99-1ubuntu1_arm64.deb"; sha256 = "570407f42d8fac13c20be388fa45a1739ae0e900b30d9a924bd6599cd5e64d45"; }
    { file = "pool/main/m/mesa/libgbm-dev_19.2.1-1ubuntu1_arm64.deb"; sha256 = "7732f9ebe793b7ea5dd45b7c7c531446ea6d9a4f366229630e70a1bd9a58252a"; }
    { file = "pool/main/m/mesa/libgbm1_19.2.1-1ubuntu1_arm64.deb"; sha256 = "c982ba0bc2e00522e82bdde0b510fee50185b89670ff77853074d7b591c1f054"; }
    { file = "pool/main/m/mesa/libegl1-mesa-dev_19.2.1-1ubuntu1_arm64.deb"; sha256 = "d9641fc40648a334773c0f6bf4bb2ec0cc2597bfc519a8b5da3923e7a37d9f66"; }
    { file = "pool/main/m/mesa/libgles2-mesa-dev_19.2.1-1ubuntu1_arm64.deb"; sha256 = "8af36ab466d0512d479e996682a288e8e7345e2f55fac411c0b16bc629652781"; }
    { file = "pool/main/m/mesa/mesa-common-dev_19.2.1-1ubuntu1_arm64.deb"; sha256 = "a7fe8a288fd9ed96e24afe4dad794efdeafe42955981f9bb556017c37100d201"; }
    { file = "pool/main/libg/libglvnd/libglvnd-dev_1.1.1-0ubuntu1_arm64.deb"; sha256 = "fa1a7337d8b05eaf78e7a6faf92a4deb36f95d7c353fef5cec532589b4970315"; }
    { file = "pool/main/libg/libglvnd/libegl1_1.1.1-0ubuntu1_arm64.deb"; sha256 = "fbfebfb52f24e45f557954c3bfa67cf09c409dbf3cb524e561bece604700bb7a"; }
    { file = "pool/main/libg/libglvnd/libgles2_1.1.1-0ubuntu1_arm64.deb"; sha256 = "3555d264b1815c5b601f6ec849a582560c6511b278cfee02d3b1f518b5b6c208"; }
    { file = "pool/main/a/alsa-lib/libasound2-dev_1.1.9-0ubuntu1_arm64.deb"; sha256 = "a13b54fda5f644cea292e7f9ec4cd7199f3ec78e77f7879a1fad1bd08df60d35"; }
    { file = "pool/main/a/alsa-lib/libasound2_1.1.9-0ubuntu1_arm64.deb"; sha256 = "67938b676ef5b4e08126fb8451ef9285348bda985124e31e801a80cde77a1063"; }
    { file = "pool/main/s/systemd/libudev-dev_242-7ubuntu3_arm64.deb"; sha256 = "2785dd52d59b7a590f5471b474fd8f09fd2ef5c79d889510b740e5ce95fc69fa"; }
    { file = "pool/main/s/systemd/libudev1_242-7ubuntu3_arm64.deb"; sha256 = "af9cb069b6900a330d6ccf82f9e346ab1d74d5d8df76f4a50b76f63602904610"; }
    { file = "pool/universe/libm/libmodplug/libmodplug-dev_0.8.9.0-2_arm64.deb"; sha256 = "a82fae80f80755b43cd3110a7a1c6766a6fff1369aea72bae7a91435579ccd64"; }
    { file = "pool/universe/libm/libmodplug/libmodplug1_0.8.9.0-2_arm64.deb"; sha256 = "f8c1225f4e9d82018f34713fe23de6355444a96fb70f7a70d8ef995b7c75a5ef"; }
    { file = "pool/universe/o/openal-soft/libopenal-dev_1.19.1-1_arm64.deb"; sha256 = "d802daa1b7282cdd9da6da98ec029ad9e1b9bb5a7f3d93c47e124955481e8276"; }
    { file = "pool/universe/o/openal-soft/libopenal1_1.19.1-1_arm64.deb"; sha256 = "8d3018e6752cecb94cf284f8ce236ae62d591f5f1ccafe967bd29020d3794619"; }
    { file = "pool/universe/s/sndio/libsndio7.0_1.5.0-3_arm64.deb"; sha256 = "19906f9fe8f30e205e7f0554cb0f7aec928eb4411cb78419866aad01e636d6f1"; }
    { file = "pool/main/libb/libbsd/libbsd0_0.10.0-1_arm64.deb"; sha256 = "0486962198502bfd808a4645d453d3d9ee0916c29c4217355b61a3d206d77f4a"; }
    { file = "pool/main/libg/libglvnd/libglvnd0_1.1.1-0ubuntu1_arm64.deb"; sha256 = "d6bd72fd688d5cb6b4c00598524948a182e9489126d26ffa51d502a02f8f05fc"; }
    { file = "pool/main/z/zlib/zlib1g_1.2.11.dfsg-1ubuntu3_arm64.deb"; sha256 = "409aa5163b49fee4ece16744cc245c281d0e97c1114a6a199a5a9d48f93b6bf0"; }
    { file = "pool/main/z/zlib/zlib1g-dev_1.2.11.dfsg-1ubuntu3_arm64.deb"; sha256 = "b719c443866abb74bbe31010de9a92a5f889f2c7b3b13b95e8637ab79e9bd919"; }
  ];
  fetchDeb = d: pkgs.fetchurl {
    url = "https://old-releases.ubuntu.com/ubuntu/${d.file}";
    inherit (d) sha256;
  };

  sysroot = pkgs.stdenvNoCC.mkDerivation {
    pname = "arkos-sysroot";
    version = "eoan-arm64";
    dontUnpack = true;
    nativeBuildInputs = [ pkgs.dpkg ];
    installPhase = ''
      mkdir -p $out
      ${lib.concatMapStrings (d: "dpkg-deb -x ${fetchDeb d} $out\n") debs}
      # Absolute symlinks point into the device's root: into the sysroot.
      find $out -type l | while read -r link; do
        target=$(readlink "$link")
        case "$target" in
          /*) ln -sfn "$out$target" "$link" ;;
        esac
      done
      # GCC 16's drivers link -lgcc_s_asneeded, a script of its own: the
      # same here, for eoan's libgcc_s.
      echo 'INPUT ( AS_NEEDED ( -lgcc_s ) )' > $out/usr/lib/gcc/${multiarch}/9/libgcc_s_asneeded.so
    '';
    # aarch64 files: the host's fixups must keep off.
    dontFixup = true;
  };

  cross = pkgs.pkgsCross.aarch64-multiplatform.stdenv.cc;
  gcc = cross.cc;
  binutils = cross.bintools.bintools;
  tp = lib.removeSuffix "-" cross.targetPrefix; # aarch64-unknown-linux-gnu
  multiarch = "aarch64-linux-gnu";
  gccLib = "${gcc}/lib/gcc/${tp}/${gcc.version}";

  # Compiler drivers that see nothing but the sysroot (and GCC's own
  # freestanding headers and builtins).
  cflags = lib.concatStringsSep " " [
    "-nostdinc"
    "--sysroot=${sysroot}"
    "-B${binutils}/${tp}/bin"
    "-isystem ${gccLib}/include"
    "-isystem ${sysroot}/usr/include/${multiarch}"
    "-isystem ${sysroot}/usr/include"
    "-march=armv8-a -mtune=cortex-a35"
    # GCC 10+ calls helpers for atomics (__aarch64_ldadd4_rel ...) that
    # GCC 9's libgcc lacks; the Cortex-A35 (ARMv8.0, no LSE) would take the
    # plain instructions anyway.
    "-mno-outline-atomics"
  ];
  cxxflags = lib.concatStringsSep " " [
    "-nostdinc -nostdinc++"
    "--sysroot=${sysroot}"
    "-B${binutils}/${tp}/bin"
    "-isystem ${sysroot}/usr/include/c++/9"
    "-isystem ${sysroot}/usr/include/${multiarch}/c++/9"
    "-isystem ${sysroot}/usr/include/c++/9/backward"
    "-isystem ${gccLib}/include"
    "-isystem ${sysroot}/usr/include/${multiarch}"
    "-isystem ${sysroot}/usr/include"
    "-march=armv8-a -mtune=cortex-a35"
    # GCC 10+ calls helpers for atomics (__aarch64_ldadd4_rel ...) that
    # GCC 9's libgcc lacks; the Cortex-A35 (ARMv8.0, no LSE) would take the
    # plain instructions anyway.
    "-mno-outline-atomics"
  ];
  ldflags = lib.concatStringsSep " " [
    "-B${sysroot}/usr/lib/${multiarch}"
    "-B${gccLib}"
    "-L${sysroot}/usr/lib/gcc/${multiarch}/9"
    "-L${sysroot}/usr/lib/${multiarch}"
    "-L${sysroot}/lib/${multiarch}"
    "-Wl,-rpath-link,${sysroot}/usr/lib/${multiarch}:${sysroot}/lib/${multiarch}"
    "-Wl,--dynamic-linker=/lib/ld-linux-aarch64.so.1"
  ];
  # Linking C++: the sysroot's libstdc++, never GCC's own (-nostdlib++).
  driver = name: compiler: flags: linkFlags: libs: pkgs.writeShellScript name ''
    for a in "$@"; do
      case "$a" in
        -c|-S|-E|-M|-MM) exec ${gcc}/bin/${tp}-${compiler} ${flags} "$@" ;;
      esac
    done
    exec ${gcc}/bin/${tp}-${compiler} ${flags} ${linkFlags} "$@" ${libs}
  '';
  cc = driver "arkos-gcc" "gcc" cflags ldflags "-lm";
  cxx = driver "arkos-g++" "g++" cxxflags "-nostdlib++ ${ldflags}" "-lstdc++ -lm";

  # SDL3, built for the device against the sysroot and shipped inside the
  # port. Only what the handheld uses: KMS/DRM video
  # with EGL/GLES, ALSA, evdev/udev input. Those libraries (libdrm, libgbm,
  # libEGL, libGLESv2, libasound, libudev) are dlopen'ed from the device.
  sdl3 = pkgs.stdenv.mkDerivation {
    pname = "sdl3-r36s";
    inherit (pkgs.sdl3) version src;
    nativeBuildInputs = [ pkgs.cmake pkgs.pkg-config ];
    env = {
      PKG_CONFIG_LIBDIR = "${sysroot}/usr/lib/${multiarch}/pkgconfig:${sysroot}/usr/share/pkgconfig";
      PKG_CONFIG_SYSROOT_DIR = "${sysroot}";
    };
    cmakeFlags = [
      "-DCMAKE_SYSTEM_NAME=Linux"
      "-DCMAKE_SYSTEM_PROCESSOR=aarch64"
      "-DCMAKE_SYSROOT=${sysroot}"
      "-DCMAKE_C_COMPILER=${cc}"
      "-DCMAKE_CXX_COMPILER=${cxx}"
      "-DCMAKE_AR=${binutils}/bin/${tp}-ar"
      "-DCMAKE_RANLIB=${binutils}/bin/${tp}-ranlib"
      "-DCMAKE_STRIP=${binutils}/bin/${tp}-strip"
      "-DCMAKE_BUILD_TYPE=Release"
      "-DCMAKE_SKIP_RPATH=ON"
      "-DSDL_SHARED=ON" "-DSDL_STATIC=OFF"
      "-DSDL_TESTS=OFF" "-DSDL_EXAMPLES=OFF" "-DSDL_INSTALL_TESTS=OFF"
      "-DSDL_X11=OFF" "-DSDL_WAYLAND=OFF" "-DSDL_VULKAN=OFF" "-DSDL_OPENGL=OFF"
      "-DSDL_PULSEAUDIO=OFF" "-DSDL_PIPEWIRE=OFF" "-DSDL_JACK=OFF" "-DSDL_SNDIO=OFF"
      "-DSDL_DBUS=OFF" "-DSDL_IBUS=OFF" "-DSDL_LIBURING=OFF" "-DSDL_CAMERA=OFF"
      # No X11/Wayland on purpose: the documented way past SDL's desktop check.
      "-DSDL_UNIX_CONSOLE_BUILD=ON"
      "-DSDL_KMSDRM=ON" "-DSDL_ALSA=ON" "-DSDL_LIBUDEV=ON" "-DSDL_OPENGLES=ON"
    ];
    dontPatchELF = true;
    dontStrip = true;
    dontFixup = true;
  };

  arkosSysroot = sysroot;

  # SuperTux uses C++20 (format, span). Use current headers and the
  # existing ABI shim, retaining the device's libstdc++ and unwinder.
  cxxInclude = "${gcc}/include/c++/${gcc.version}";
  gameFlags = lib.concatStringsSep " " [
    "-nostdinc++ -D_GLIBCXX_USE_CXX11_ABI=0 -DSEXP_NO_FLOAT_CHARCONV"
    "-isystem ${cxxInclude} -isystem ${cxxInclude}/${tp} -isystem ${cxxInclude}/backward"
    cflags
    "-pthread -fexceptions"
  ];
  gameCxx = driver "arkos-game-g++" "g++" gameFlags
    "-nostdlib++ ${ldflags}" "-lstdc++ -lm";

  mkSuperTuxR36s = {
    src
  , version
  , pname ? "supertux-r36s"
  # Requires libopenal (+ optional libmodplug) in the Eoan sysroot.
  # PortMaster ships copies under supertux/libs/ so stock images without apt work.
  , enableSound ? true
  , physfsSrc ? null
  , squirrelSrc ? null
  , sdl3TtfSrc ? null
  , freetypeSrc ? null
  }:
    stdenv.mkDerivation {
      inherit pname version src;

      nativeBuildInputs = [
        cmake
        pkg-config
        binutils
      ];

      strictDeps = true;

      # Avoid host cmakeDefaults forcing the wrong compilers after our flags.
      cmakeFlags = [
        "-DCMAKE_SYSTEM_NAME=Linux"
        "-DCMAKE_SYSTEM_PROCESSOR=aarch64"
        "-DCMAKE_SYSROOT=${arkosSysroot}"
        "-DSDL3_ROOT=${sdl3}"
        "-DCMAKE_FIND_ROOT_PATH=${arkosSysroot}"
        "-DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER"
        "-DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY"
        "-DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=ONLY"
        "-DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=ONLY"
        "-DCMAKE_C_COMPILER=${cc}"
        "-DCMAKE_CXX_COMPILER=${gameCxx}"
        "-DCMAKE_AR=${binutils}/bin/${tp}-ar"
        "-DCMAKE_RANLIB=${binutils}/bin/${tp}-ranlib"
        # Device binary must use ArkOS libs at runtime, not nix store paths.
        # Skipping RPATH rewrite also avoids cmake_install.cmake failing when
        # the linked RUNPATH does not contain the sysroot's /usr/lib/... path.
        "-DCMAKE_SKIP_RPATH=ON"
        "-DCMAKE_SKIP_INSTALL_RPATH=ON"
        "-DCMAKE_BUILD_WITH_INSTALL_RPATH=OFF"
        "-DCMAKE_INSTALL_RPATH="
        "-DCMAKE_BUILD_TYPE=Release"
        "-DBUILD_TESTS=OFF"
        "-DBUILD_EXTRA=OFF"
        "-DWARNINGS=OFF"
        "-DWERROR=OFF"
        # R36S is GLES2-only (Mali/Panfrost); desktop OpenGL is not in the sysroot.
        "-DENABLE_OPENGLES2=ON"
        "-DENABLE_OPENGL=ON"
        "-DSUPERTUX_R36S=ON"
        # GCC 15 headers vs ArkOS libstdc++: shim missing ABI symbols.
        "-DSUPERTUX_CXXABI_SHIM=${../mk/r36s/cxxabi_shim.cpp}"
        # ArkOS sysroot has neither libsigc++ nor glm cmake config.
        # FIND_ROOT_PATH_MODE_PACKAGE=ONLY hides host glmConfig; pass include
        # dir explicitly (see ProvideGlm.cmake / Pingus PINGUS_GLM_INCLUDE_DIR).
        "-DSUPERTUX_GLM_INCLUDE_DIR=${glm}/include"
        "-Dglm_DIR=${glm}/lib/cmake/glm"
        "-DGLM_ROOT_DIR=${glm}"
        # Forced cross-compiler cannot try_compile pthread; ArkOS glibc has it.
        "-DCMAKE_HAVE_LIBC_PTHREAD=1"
        "-DCMAKE_THREAD_LIBS_INIT=-pthread"
        "-DPTHREAD_LIBRARY=pthread"
        # sound via wstsound / OpenAL when available
        # Slim codec set (same as Android/wasm): WAV + modplug modules only.
        "-DWSTSOUND_WITH_MPG123=OFF"
        "-DWSTSOUND_WITH_VORBIS=OFF"
        "-DWSTSOUND_WITH_OPUS=OFF"
        "-DWSTSOUND_WITH_MODPLUG=${if enableSound then "ON" else "OFF"}"
        "-DWSTSOUND_WITH_EFX=OFF"
        # priocpp: SuperTux does not need JSON; sysroot has no jsoncpp.
        "-DPRIO_USE_JSONCPP=OFF"
        # No xdgcpp / jsoncpp in the Eoan sysroot (desktop helpers).
        "-DINSTALL_SUBDIR_BIN=bin"
        "-DINSTALL_SUBDIR_SHARE=data"
        "-DBUILD_TESTS=OFF"
        # GCC 15 headers vs ArkOS libstdc++: shim missing ABI symbols.
        # cxxabi shim linked separately if needed
        # Relative data next to the binary on device (PortMaster layout).
        "-DPROJECT_VERSION_FULL=${version}"
      ] ++ lib.optionals (physfsSrc != null) [
        "-DPHYSFS_SOURCE_DIR=${physfsSrc}"
        "-DUSE_SYSTEM_PHYSFS=OFF"
      ] ++ lib.optionals (squirrelSrc != null) [
        "-DSQUIRREL_SOURCE_DIR=${squirrelSrc}"
        "-DUSE_SYSTEM_SQUIRREL=OFF"
      ] ++ lib.optionals (sdl3TtfSrc != null) [
        "-DSDL3_TTF_SOURCE_DIR=${sdl3TtfSrc}"
      ] ++ lib.optionals (freetypeSrc != null) [
        # Prefer sysroot libfreetype when present; FREETYPE_SOURCE_DIR is the
        # offline fallback compiled by ProvideSDL3_ttf.cmake.
        "-DFREETYPE_SOURCE_DIR=${freetypeSrc}"
      ];

      # Do not let nix stdenv rewrite RUNPATH to modern glibc / gcc-15 libs,
      # or shebangs on helper scripts to /nix/store/.../bash.
      dontPatchELF = true;
      dontStrip = true;
      dontPatchShebangs = true;

      preConfigure = ''
        # Prevent stdenv from injecting -rpath to modern nixpkgs glibc/gcc.
        export NIX_DONT_SET_RPATH=1
        export NIX_NO_SELF_RPATH=1

        export PKG_CONFIG="pkg-config"
        export PKG_CONFIG_SYSROOT_DIR="${arkosSysroot}"
        export PKG_CONFIG_DIR=""
        export PKG_CONFIG_PATH=""
        export PKG_CONFIG_LIBDIR="${arkosSysroot}/usr/lib/aarch64-linux-gnu/pkgconfig:${arkosSysroot}/usr/lib/pkgconfig:${arkosSysroot}/usr/share/pkgconfig"

        ZLIB_LIB=
        for cand in \
          "${arkosSysroot}/usr/lib/aarch64-linux-gnu/libz.so" \
          "${arkosSysroot}/lib/aarch64-linux-gnu/libz.so" \
          "${arkosSysroot}/usr/lib/aarch64-linux-gnu/libz.so.1" \
          "${arkosSysroot}/lib/aarch64-linux-gnu/libz.so.1"
        do
          if [ -e "$cand" ]; then ZLIB_LIB="$cand"; break; fi
        done
        if [ -z "$ZLIB_LIB" ]; then
          echo "arkos-sysroot: no libz.so found" >&2
          exit 1
        fi
        cmakeFlagsArray+=(
          "-DZLIB_INCLUDE_DIR=${arkosSysroot}/usr/include"
          "-DZLIB_LIBRARY=$ZLIB_LIB"
        )

        # Explicit GLES/EGL from ArkOS sysroot (find_library can miss under ONLY mode).
        GLESV2_LIB=
        EGL_LIB=
        for cand in           "${arkosSysroot}/usr/lib/aarch64-linux-gnu/libGLESv2.so"           "${arkosSysroot}/lib/aarch64-linux-gnu/libGLESv2.so"           "${arkosSysroot}/usr/lib/libGLESv2.so"
        do
          if [ -e "$cand" ]; then GLESV2_LIB="$cand"; break; fi
        done
        for cand in           "${arkosSysroot}/usr/lib/aarch64-linux-gnu/libEGL.so"           "${arkosSysroot}/lib/aarch64-linux-gnu/libEGL.so"           "${arkosSysroot}/usr/lib/libEGL.so"
        do
          if [ -e "$cand" ]; then EGL_LIB="$cand"; break; fi
        done
        if [ -z "$GLESV2_LIB" ]; then
          echo "arkos-sysroot: no libGLESv2.so found" >&2
          find "${arkosSysroot}" -name 'libGLESv2*' 2>/dev/null | head -20 >&2 || true
          exit 1
        fi
        cmakeFlagsArray+=(
          
        )
        if [ -n "$EGL_LIB" ]; then
          cmakeFlagsArray+=(
            
          )
        fi

        if [ "${if enableSound then "1" else "0"}" = "1" ]; then
          OPENAL_LIB=
          OPENAL_INC=
          for cand in \
            "${arkosSysroot}/usr/lib/aarch64-linux-gnu/libopenal.so" \
            "${arkosSysroot}/usr/lib/libopenal.so" \
            "${arkosSysroot}/lib/aarch64-linux-gnu/libopenal.so" \
            "${arkosSysroot}/usr/lib/aarch64-linux-gnu/libopenal.so.1" \
            "${arkosSysroot}/usr/lib/libopenal.so.1"
          do
            if [ -e "$cand" ]; then OPENAL_LIB="$cand"; break; fi
          done
          # Non-Emscripten wstsound includes <al.h>/<alext.h> (not <AL/al.h>),
          # so OPENAL_INCLUDE_DIR must be the AL/ directory itself.
          for cand in \
            "${arkosSysroot}/usr/include/AL" \
            "${arkosSysroot}/usr/include/aarch64-linux-gnu/AL"
          do
            if [ -f "$cand/al.h" ]; then OPENAL_INC="$cand"; break; fi
          done
          if [ -z "$OPENAL_LIB" ] || [ -z "$OPENAL_INC" ]; then
            echo "arkos-sysroot: OpenAL required for enableSound but not found" >&2
            find "${arkosSysroot}" -name 'libopenal*' -o -name 'al.h' 2>/dev/null | head -30 >&2 || true
            exit 1
          fi
          cmakeFlagsArray+=(
            "-DOPENAL_LIBRARY=$OPENAL_LIB"
            "-DOPENAL_INCLUDE_DIR=$OPENAL_INC"
          )

          MODPLUG_LIB=
          MODPLUG_INC=
          for cand in \
            "${arkosSysroot}/usr/lib/aarch64-linux-gnu/libmodplug.so" \
            "${arkosSysroot}/usr/lib/libmodplug.so" \
            "${arkosSysroot}/lib/aarch64-linux-gnu/libmodplug.so" \
            "${arkosSysroot}/usr/lib/aarch64-linux-gnu/libmodplug.so.1" \
            "${arkosSysroot}/usr/lib/libmodplug.so.1"
          do
            if [ -e "$cand" ]; then MODPLUG_LIB="$cand"; break; fi
          done
          for cand in \
            "${arkosSysroot}/usr/include" \
            "${arkosSysroot}/usr/include/aarch64-linux-gnu"
          do
            if [ -f "$cand/libmodplug/modplug.h" ] || [ -f "$cand/modplug.h" ]; then
              MODPLUG_INC="$cand"; break
            fi
          done
          if [ -z "$MODPLUG_LIB" ] || [ -z "$MODPLUG_INC" ]; then
            echo "arkos-sysroot: libmodplug required for enableSound but not found" >&2
            find "${arkosSysroot}" -name 'libmodplug*' -o -name 'modplug.h' 2>/dev/null | head -30 >&2 || true
            exit 1
          fi
          cmakeFlagsArray+=(
            "-DMODPLUG_LIBRARY=$MODPLUG_LIB"
            "-DMODPLUG_INCLUDE_DIRECTORY=$MODPLUG_INC"
          )
        fi
      '';

      postInstall = ''
        mkdir -p $out/share/supertux-origins $out/lib/supertux-origins
        # CMake may have installed data/ as non-writable; ensure we can add files.
        chmod -R u+w $out/share/supertux-origins || true
        if [ -d "$src/data" ]; then
          cp -a "$src/data/." $out/share/supertux-origins/ || true
          chmod -R u+w $out/share/supertux-origins || true
        fi

        # Install real files under their SONAMEs. PortMaster can extract
        # onto FAT filesystems that cannot represent shared library symlinks.
        libs="$out/lib/supertux-origins"
        install -m755 ${sdl3}/lib/libSDL3.so.0 "$libs/"
        ${lib.optionalString enableSound ''
          # OpenAL depends on sndio, which in turn needs libbsd.
          for soname in libopenal.so.1 libmodplug.so.1 libsndio.so.7.0 libbsd.so.0; do
            install -m755 "${arkosSysroot}/usr/lib/${multiarch}/$soname" "$libs/"
          done
        ''}
        cat > $out/share/supertux-origins/README-R36S.txt << EOF_README
SuperTux — R36S / ArkOS (sysroot-linked)
====================================================

Binary: bin/supertux-origins
  Linked against the ArkOS aarch64 sysroot (SDL3 + OpenGL/GLES as available).

Deploy the binary + share/supertux-origins data to the device.

Controls (important)
--------------------
SuperTux uses SDL3 gamepad mappings from PortMaster by default.

  Preferred: nix build .#supertux-origins-r36s-portmaster
  and install under /roms/ports/ (launcher sources PortMaster control.txt).

  Manual SSH runs need no mapping for basic joystick input. See
  mk/r36s/CROSSCOMPILE.md for GLES env tips and exit-hotkey helpers..
EOF_README
        cat > $out/share/supertux-origins/supertux.sh << 'LAUNCH'
#!/bin/bash
DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$DIR"
BIN="$DIR/../../bin/supertux-origins"
if [ ! -x "$BIN" ]; then BIN="$DIR/supertux-origins"; fi
# Without PortMaster control.txt, set SDL_GAMECONTROLLERCONFIG for GO-Super
# or the pad stays joystick-only (see mk/r36s/CROSSCOMPILE.md).
if [ -d "$DIR/libs" ]; then
  export LD_LIBRARY_PATH="$DIR/libs''${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
elif [ -d "$DIR/../../lib/supertux-origins" ]; then
  export LD_LIBRARY_PATH="$DIR/../../lib/supertux-origins''${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi
exec "$BIN" --datadir "$DIR" --userdir "$DIR/conf" --fullscreen --geometry 640x480 "$@"
LAUNCH
        chmod +x $out/share/supertux-origins/supertux.sh
      '';

      meta = with lib; {
        description = "SuperTux for R36S/ArkOS (sysroot-linked aarch64)";
        license = licenses.gpl3Plus;
        platforms = platforms.linux;
        hydraPlatforms = [];
      };
    };

  # Wrap a mkSuperTuxR36s result as a PortMaster-ready tree:
  #   "SuperTux Origins.sh" + supertux-origins/ + metadata
  # Copy into /roms/ports/ or zip for PortMaster autoinstall.
  mkSuperTuxR36sPortMaster = {
    r36sPkg
  , version
  , pname ? "supertux-origins-r36s-portmaster"
  , title ? "SuperTux Origins"
  , scriptName ? "SuperTux Origins.sh"
  , portDirName ? "supertux-origins"
  , screenshotSrc ? ../data/images/engine/icons/supertux.png
  }:
    stdenvNoCC.mkDerivation {
      inherit pname version;
      dontUnpack = true;
      dontConfigure = true;
      dontBuild = true;
      # Device must run the launcher with ArkOS /bin/bash — never rewrite
      # shebangs to a nix store path (causes "bad interpreter" on R36S).
      dontPatchShebangs = true;
      dontFixup = true;

      # Binary is already cross-built; this is only packaging.
      nativeBuildInputs = [ ];

      installPhase = ''
        set -euo pipefail
        root="$out"
        gamedir="$root/${portDirName}"
        mkdir -p "$gamedir/data" "$gamedir/licenses" "$gamedir/conf"

        # Real ELF in bin/; PortMaster passes --datadir / data path.
        if [ -x "${r36sPkg}/bin/supertux-origins" ]; then
          install -m755 "${r36sPkg}/bin/supertux-origins" "$gamedir/supertux-origins"
        else
          echo "portmaster: no supertux-origins binary under ${r36sPkg}/bin" >&2
          ls -la "${r36sPkg}/bin" 2>/dev/null || true
          head -3 "${r36sPkg}/bin/supertux-origins" 2>/dev/null || true
          exit 1
        fi

        # Bundled OpenAL / modplug (from r36s package, originally sysroot).
        if [ -d "${r36sPkg}/lib/supertux-origins" ]; then
          mkdir -p "$gamedir/libs"
          cp -a "${r36sPkg}/lib/supertux-origins/." "$gamedir/libs/"
          chmod -R u+w "$gamedir/libs" || true
        fi

        # Game data (CMake DATA_PREFIX was share/supertux-origins).
        # Store paths are mode 444/555; make writable so we can drop helpers.
        if [ -d "${r36sPkg}/share/supertux-origins" ]; then
          cp -a "${r36sPkg}/share/supertux-origins/." "$gamedir/data/"
          chmod -R u+w "$gamedir/data"
          # Keep only game assets under data/; drop packaging helpers
          rm -f "$gamedir/data/supertux.sh" \
                "$gamedir/data/README-R36S.txt"
        fi

        # Placeholder / project icon as screenshot + cover (PortMaster wants
        # 4:3 gameplay ideally; icon is fine until a real capture is added).
        if [ -f "${screenshotSrc}" ]; then
          cp -f "${screenshotSrc}" "$root/screenshot.png"
          cp -f "${screenshotSrc}" "$root/cover.png"
          cp -f "${screenshotSrc}" "$gamedir/cover.png"
        else
          # Minimal valid 1x1 PNG if the asset is missing
          printf '\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR\x00\x00\x00\x01\x00\x00\x00\x01\x08\x02\x00\x00\x00\x90wS\xde\x00\x00\x00\x0cIDATx\x9cc\xf8\x0f\x00\x00\x01\x01\x00\x05\x18\xd8N\x00\x00\x00\x00IEND\xaeB`\x82' \
            > "$root/screenshot.png"
          cp -f "$root/screenshot.png" "$root/cover.png"
          cp -f "$root/screenshot.png" "$gamedir/cover.png"
        fi

        # License stubs
        if [ -d "${r36sPkg}/share/licenses" ]; then
          cp -a "${r36sPkg}/share/licenses/." "$gamedir/licenses/" || true
        fi
        cat > "$gamedir/licenses/README.txt" << 'EOF_LIC'
SuperTux Origins — see upstream GPL-3.0-or-later and LICENSES/ in the source tree.
This PortMaster package redistributes the game binary and data for ArkOS/R36S.
EOF_LIC

        # PortMaster launch script (sources control.txt → SDL_GAMECONTROLLERCONFIG)
        cat > "$root/${scriptName}" << 'EOF_LAUNCH'
#!/bin/bash
# SuperTux Origins — PortMaster launcher for R36S / ArkOS

XDG_DATA_HOME=''${XDG_DATA_HOME:-$HOME/.local/share}

if [ -d "/opt/system/Tools/PortMaster/" ]; then
  controlfolder="/opt/system/Tools/PortMaster"
elif [ -d "/opt/tools/PortMaster/" ]; then
  controlfolder="/opt/tools/PortMaster"
elif [ -d "$XDG_DATA_HOME/PortMaster/" ]; then
  controlfolder="$XDG_DATA_HOME/PortMaster"
else
  controlfolder="/roms/ports/PortMaster"
fi

source "$controlfolder/control.txt"
[ -f "''${controlfolder}/mod_''${CFW_NAME}.txt" ] && source "''${controlfolder}/mod_''${CFW_NAME}.txt"
get_controls

GAMEDIR="/$directory/ports/supertux-origins"
CONFDIR="$GAMEDIR/conf"

mkdir -p "$CONFDIR"
# SD/FAT copies can leave files non-writable for user "ark"
chmod -R u+rwX "$GAMEDIR" 2>/dev/null || true
cd "$GAMEDIR" || exit 1

if [ -w "$GAMEDIR" ]; then
  > "$GAMEDIR/log.txt" 2>/dev/null && exec > >(tee -a "$GAMEDIR/log.txt") 2>&1 || true
fi

export XDG_DATA_HOME="$CONFDIR"
export XDG_CONFIG_HOME="$CONFDIR"
export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"
# Prefer bundled OpenAL Soft / libmodplug over any system copy.
if [ -d "$GAMEDIR/libs" ]; then
  export LD_LIBRARY_PATH="$GAMEDIR/libs''${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi

# Native aarch64 SDL3 joystick input; gptokeyb optional for exit hotkey.
pm_platform_helper "$GAMEDIR/supertux-origins" 2>/dev/null || true

# Force on-device data + config dirs (do not use any baked-in install prefix).
# Origins has no software SDL renderer — VIDEO_AUTO → GLES2 under SUPERTUX_R36S.
# Software cursor: no mouse; pad via SDL joystick.
./supertux-origins \
  --datadir "$GAMEDIR/data" \
  --userdir "$CONFDIR" \
  --fullscreen \
  --geometry 640x480 \
  "$@"
pm_finish 2>/dev/null || true
EOF_LAUNCH
        chmod +x "$root/${scriptName}"

        # port.json (PortMaster catalog / autoinstall metadata)
        cat > "$root/port.json" << EOF_JSON
{
  "version": 2,
  "name": "supertux-origins.zip",
  "items": [
    "${scriptName}",
    "${portDirName}"
  ],
  "items_opt": null,
  "attr": {
    "title": "${title}",
    "desc": "SuperTux Origins (SDL3 + GLES2) for ArkOS / R36S. Jump-and-run platformer starring Tux.",
    "inst": "Ready to run. Copy "SuperTux Origins.sh" and the supertux-origins/ folder into /roms/ports/ (or install the zip via PortMaster autoinstall).",
    "genres": ["platform", "action"],
    "porter": ["SuperTux Origins"],
    "image": {},
    "rtr": true,
    "runtime": null,
    "reqs": [],
    "arch": ["aarch64"]
  }
}
EOF_JSON

        # EmulationStation metadata (cover used as list art)
        cat > "$root/gameinfo.xml" << EOF_XML
<?xml version="1.0" encoding="utf-8"?>
<gameList>
  <game>
    <path>./${scriptName}</path>
    <name>${title}</name>
    <desc>SuperTux Origins — jump-and-run platformer starring Tux. SDL3 + GLES2 build for ArkOS / R36S.</desc>
    <releasedate>20040511T000000</releasedate>
    <developer>SuperTux Team</developer>
    <publisher>SuperTux Origins</publisher>
    <genre>Platform</genre>
    <image>./${portDirName}/cover.png</image>
  </game>
</gameList>
EOF_XML

        cat > "$root/README.md" << 'EOF_README'
## SuperTux Origins (R36S / ArkOS)

Native **aarch64** build linked against the ArkOS sysroot (SDL3 + GLES2).

### Install

1. Copy `SuperTux Origins.sh` and the `supertux-origins/` directory to `/roms/ports/` on the device, **or**
2. Zip this folder and place the zip in `ports/PortMaster/autoinstall/`, then open PortMaster once.

### Controls (required)

PortMaster supplies SDL_GAMECONTROLLERCONFIG for the SDL3 gamepad API.

**This PortMaster launcher** sources `control.txt` (`get_controls`). Prefer
launching via EmulationStation **Ports** (or the `.sh` script). Select+Start
exit is handled by gptokeyb/oga_controls when the launcher starts them — not
by SuperTux Origins itself.

In-game: D-pad / left stick move; face buttons follow the device’s joystick
indices (see `mk/r36s/CROSSCOMPILE.md`).

### Credits

Thanks to the SuperTux developers and the PortMaster / ArkOS communities.
EOF_README

        '';

      meta = with lib; {
        description = "PortMaster package of SuperTux Origins for R36S/ArkOS";
        license = licenses.gpl3Plus;
        platforms = platforms.linux;
        hydraPlatforms = [];
      };
    };

  # Zip of the PortMaster tree for autoinstall (ports/PortMaster/autoinstall/).
  # Flat archive: launcher + port dir + metadata at zip root (matches port.json).
  mkSuperTuxR36sPortMasterZip = {
    portMasterPkg
  , version
  , pname ? "supertux-origins-r36s-portmaster-zip"
  , zipName ? "supertux-origins.zip"
  }:
    stdenvNoCC.mkDerivation {
      inherit pname version;
      dontUnpack = true;
      dontConfigure = true;
      dontBuild = true;
      dontFixup = true;
      dontPatchShebangs = true;

      nativeBuildInputs = [ zip ];

      installPhase = ''
        set -euo pipefail
        mkdir -p "$out"
        ( cd "${portMasterPkg}" && zip -r -9 "$out/${zipName}" . )
      '';

      meta = with lib; {
        description = "PortMaster autoinstall zip of SuperTux for R36S/ArkOS";
        license = licenses.gpl3Plus;
        platforms = platforms.linux;
        hydraPlatforms = [];
      };
    };

in
{
  inherit arkosSysroot mkSuperTuxR36s mkSuperTuxR36sPortMaster mkSuperTuxR36sPortMasterZip;
}
