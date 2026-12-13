//  SuperTux
//  Copyright (C) 2018 Ingo Ruhnke <grumbel@gmail.com>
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

#include "video/sdlbase_video_system.hpp"
#include <sstream>

#include "supertux/gameconfig.hpp"
#include "supertux/globals.hpp"
#include "util/log.hpp"

#ifdef __EMSCRIPTEN__
#  include <emscripten.h>
#endif

SDLBaseVideoSystem::SDLBaseVideoSystem() :
  m_sdl_window(nullptr, &SDL_DestroyWindow),
  m_desktop_size()
{
  const auto* mode = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
  if (!mode)
  {
    log_warning("Couldn't get desktop display mode: {}", SDL_GetError());
  }
  else
  {
    m_desktop_size = Size(mode->w, mode->h);
  }
}

SDLBaseVideoSystem::~SDLBaseVideoSystem()
{
}

void
SDLBaseVideoSystem::set_title(std::string const& title)
{
  SDL_SetWindowTitle(m_sdl_window.get(), title.c_str());
}

void
SDLBaseVideoSystem::set_icon(SDL_Surface const& icon)
{
  SDL_SetWindowIcon(m_sdl_window.get(), const_cast<SDL_Surface*>(&icon));
}

Size
SDLBaseVideoSystem::get_window_size() const
{
  Size size;
  SDL_GetWindowSize(m_sdl_window.get(), &size.width, &size.height);
  return size;
}

void
SDLBaseVideoSystem::on_resize(int w, int h)
{
  g_config->window_size = Size(w, h);
  apply_config();
}

void
SDLBaseVideoSystem::create_sdl_window(Uint32 flags)
{
  if (g_config->window_resizable)
    flags |= SDL_WINDOW_RESIZABLE;

  Size size;
  if (g_config->use_fullscreen)
  {
    if (g_config->fullscreen_size == Size(0, 0))
    {
      flags |= SDL_WINDOW_FULLSCREEN;
      size = m_desktop_size;
    }
    else
    {
      flags |= SDL_WINDOW_FULLSCREEN;
      size.width  = g_config->fullscreen_size.width;
      size.height = g_config->fullscreen_size.height;
    }
  }
  else
  {
    size = g_config->window_size;
  }

  SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
  SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");

  m_sdl_window.reset(SDL_CreateWindow("SuperTux",
                                      size.width, size.height,
                                      flags));
  if (!m_sdl_window)
  {
    std::ostringstream msg;
    msg << "Couldn't set video mode " << size.width << "x" << size.height << ": " << SDL_GetError();
    throw std::runtime_error(msg.str());
  }

#ifndef __ANDROID__
  SDL_StartTextInput(m_sdl_window.get());
#endif

#ifdef __EMSCRIPTEN__
  // Forcibly set autofit to true
  // TODO: Remove the autofit parameter entirely - it should always be true
  g_config->fit_window = true;

  if (g_config->fit_window)
  {
    EM_ASM({
      if (window.supertux_setAutofit)
        window.supertux_setAutofit(true);
    }, 0); // EM_ASM is a variadic macro and Clang requires at least 1 value for the variadic argument
  }
#endif
}

void
SDLBaseVideoSystem::apply_video_mode()
{
  if (!g_config->use_fullscreen)
  {
    SDL_SetWindowFullscreen(m_sdl_window.get(), false);

    Size window_size;
    SDL_GetWindowSize(m_sdl_window.get(), &window_size.width, &window_size.height);
    if (g_config->window_size.width != window_size.width ||
        g_config->window_size.height != window_size.height)
    {
      SDL_SetWindowSize(m_sdl_window.get(), g_config->window_size.width, g_config->window_size.height);
    }

    SDL_SetWindowResizable(m_sdl_window.get(), g_config->window_resizable);
  }
  else
  {
    SDL_DisplayMode mode{};
    const auto& size = g_config->fullscreen_size;
    const bool desktop = size == Size(0, 0);
    if (!desktop && !SDL_GetClosestFullscreenDisplayMode(SDL_GetDisplayForWindow(m_sdl_window.get()),
                                                         size.width, size.height,
                                                         g_config->fullscreen_refresh_rate, false, &mode))
    {
      log_warning("Cannot find fullscreen mode: {}", SDL_GetError());
      return;
    }
    if (!SDL_SetWindowFullscreenMode(m_sdl_window.get(), desktop ? nullptr : &mode) ||
        !SDL_SetWindowFullscreen(m_sdl_window.get(), true))
      log_warning("Cannot enter fullscreen: {}", SDL_GetError());
  }
}
