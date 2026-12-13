if(SDL3_ROOT)
  add_library(SDL3::SDL3 UNKNOWN IMPORTED)
  if(EMSCRIPTEN)
    set(_sdl_lib libSDL3.a)
  else()
    set(_sdl_lib libSDL3.so)
  endif()
  set_target_properties(SDL3::SDL3 PROPERTIES
    IMPORTED_LOCATION "${SDL3_ROOT}/lib/${_sdl_lib}"
    INTERFACE_INCLUDE_DIRECTORIES "${SDL3_ROOT}/include")
else()
  find_package(SDL3 3.4 CONFIG REQUIRED)
endif()

if(NOT SDL3_TTF_SOURCE_DIR)
  find_package(SDL3_ttf CONFIG REQUIRED)
  return()
endif()

# Offline targets use SDL_ttf from the same nixpkgs revision as SDL.
file(GLOB _ttf_sources "${SDL3_TTF_SOURCE_DIR}/src/*.c")
add_library(supertux_ttf STATIC ${_ttf_sources})
add_library(SDL3_ttf::SDL3_ttf ALIAS supertux_ttf)
target_include_directories(supertux_ttf PUBLIC "${SDL3_TTF_SOURCE_DIR}/include")
target_link_libraries(supertux_ttf PUBLIC SDL3::SDL3)
if(FREETYPE_LIBRARY AND FREETYPE_INCLUDE_DIRS)
  target_include_directories(supertux_ttf PRIVATE ${FREETYPE_INCLUDE_DIRS})
  target_link_libraries(supertux_ttf PRIVATE ${FREETYPE_LIBRARY})
elseif(FREETYPE_SOURCE_DIR)
  # TTF/OTF only — pair with mk/cmake/SuperTux/ftmodule_min.h so ftinit does
  # not reference Type1/CID/PCF/BDF/SDF/SVG drivers we do not compile.
  set(_ft_srcs
    ${FREETYPE_SOURCE_DIR}/src/autofit/autofit.c
    ${FREETYPE_SOURCE_DIR}/src/base/ftbase.c
    ${FREETYPE_SOURCE_DIR}/src/base/ftbbox.c
    ${FREETYPE_SOURCE_DIR}/src/base/ftbitmap.c
    ${FREETYPE_SOURCE_DIR}/src/base/ftdebug.c
    ${FREETYPE_SOURCE_DIR}/src/base/ftglyph.c
    ${FREETYPE_SOURCE_DIR}/src/base/ftinit.c
    ${FREETYPE_SOURCE_DIR}/src/base/ftstroke.c
    ${FREETYPE_SOURCE_DIR}/src/base/ftsystem.c
    ${FREETYPE_SOURCE_DIR}/src/base/ftfstype.c
    ${FREETYPE_SOURCE_DIR}/src/base/ftgasp.c
    ${FREETYPE_SOURCE_DIR}/src/base/ftmm.c
    ${FREETYPE_SOURCE_DIR}/src/base/fttype1.c
    ${FREETYPE_SOURCE_DIR}/src/cff/cff.c
    ${FREETYPE_SOURCE_DIR}/src/gzip/ftgzip.c
    ${FREETYPE_SOURCE_DIR}/src/pshinter/pshinter.c
    ${FREETYPE_SOURCE_DIR}/src/psnames/psnames.c
    ${FREETYPE_SOURCE_DIR}/src/psaux/psaux.c
    ${FREETYPE_SOURCE_DIR}/src/raster/raster.c
    ${FREETYPE_SOURCE_DIR}/src/sfnt/sfnt.c
    ${FREETYPE_SOURCE_DIR}/src/smooth/smooth.c
    ${FREETYPE_SOURCE_DIR}/src/truetype/truetype.c
  )
  set(_ft_module_h "${CMAKE_SOURCE_DIR}/mk/cmake/SuperTux/ftmodule_min.h")
  add_library(supertux_freetype_static STATIC ${_ft_srcs})
  target_include_directories(supertux_freetype_static PUBLIC
    "${FREETYPE_SOURCE_DIR}/include")
  # FT_CONFIG_OPTION_USE_* are #ifdef'd — defining them to 0 still enables
  # the feature (e.g. ft-hb.h → <hb.h>). Force-undef instead.
  target_compile_definitions(supertux_freetype_static PRIVATE
    FT2_BUILD_LIBRARY
    "FT_CONFIG_MODULES_H=\"${_ft_module_h}\"")
  target_compile_options(supertux_freetype_static PRIVATE
    -UFT_CONFIG_OPTION_USE_HARFBUZZ
    -UFT_CONFIG_OPTION_USE_PNG
    -UFT_CONFIG_OPTION_USE_BROTLI)
  target_link_libraries(supertux_ttf PRIVATE supertux_freetype_static)
else()
  find_package(Freetype REQUIRED)
  target_link_libraries(supertux_ttf PRIVATE Freetype::Freetype)
endif()
