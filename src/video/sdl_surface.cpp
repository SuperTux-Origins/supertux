//  SuperTux
//  Copyright (C) 2016 Ingo Ruhnke <grumbel@gmail.com>
//
//  This program is free software: you can redistribute it and/or modify
//  it under the terms of the GNU General Public License as published by
//  the Free Software Foundation, either version 3 of the License, or
//  (at your option) any later version.
//
//  This program is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.
//
//  You should have received a copy of the GNU General Public License
//  along with this program.  If not, see <http://www.gnu.org/licenses/>.

#include "video/sdl_surface.hpp"

#include <sstream>

#include <climits>
#include <memory>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STBI_NO_STDIO
#include "video/stb_image.h"

#include "physfs/physfs_sdl.hpp"
#include "util/log.hpp"

SDLSurfacePtr
SDLSurface::create_rgba(int width, int height)
{
  SDLSurfacePtr surface(SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA32));
  if (!surface) {
    std::ostringstream out;
    out << "failed to create SDL_Surface: " << SDL_GetError();
    throw std::runtime_error(out.str());
  }

  return surface;
}

SDLSurfacePtr
SDLSurface::create_rgb(int width, int height)
{
  SDLSurfacePtr surface(SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGB24));
  if (!surface) {
    std::ostringstream out;
    out << "failed to create SDL_Surface: " << SDL_GetError();
    throw std::runtime_error(out.str());
  }

  return surface;
}

SDLSurfacePtr
SDLSurface::from_file(std::string const& filename)
{
  log_debug("loading image: {}", filename);
  size_t size = 0;
  std::unique_ptr<void, decltype(&SDL_free)> bytes(
    SDL_LoadFile_IO(get_physfs_stream(filename), &size, true), SDL_free);
  if (!bytes || size > INT_MAX)
    throw std::runtime_error("Cannot read image: " + filename);

  int width, height;
  std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
    stbi_load_from_memory(static_cast<stbi_uc*>(bytes.get()), static_cast<int>(size),
                          &width, &height, nullptr, STBI_rgb_alpha), stbi_image_free);
  if (!pixels)
    throw std::runtime_error("Cannot decode image: " + filename);

  auto surface = create_rgba(width, height);
  for (int y = 0; y < height; ++y)
    SDL_memcpy(static_cast<Uint8*>(surface->pixels) + y * surface->pitch,
               pixels.get() + y * width * 4, width * 4);
  return surface;
}

bool
SDLSurface::save_png(SDL_Surface const& surface, std::string const& filename)
{
  SDL_IOStream* ops;
  try {
    ops = get_writable_physfs_stream(filename);
  } catch (std::exception& e) {
    log_warning("Could not get stream for {}: {}", filename, e.what());
    return false;
  }
  if (!SDL_SavePNG_IO(const_cast<SDL_Surface*>(&surface), ops, true))
  {
    log_warning("Saving {} failed: {}", filename, SDL_GetError());
    return false;
  }
  return true;
}

/* EOF */
