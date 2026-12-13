//  SuperTux
//  Copyright (C) 2018 Ingo Ruhnke <grumbel@gmail.com>,
//                     Tobias Markus <tobbi.bugs@googlemail.com>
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

#include "video/ttf_font.hpp"
#include <sstream>

#include <numeric>

#include "physfs/physfs_sdl.hpp"

#include <physfs.h>
#include "util/line_iterator.hpp"
#include "util/log.hpp"
#include "video/canvas.hpp"
#include "video/ttf_surface_manager.hpp"

TTFFont::TTFFont(std::string const& filename, int font_size, float line_spacing, int shadow_size, int border) :
  m_font_blob(),
  m_font(),
  m_filename(filename),
  m_font_size(font_size),
  m_line_spacing(line_spacing),
  m_shadow_size(shadow_size),
  m_border(border)
{
  // FreeType seeks the font file heavily. Streaming through PhysFS over a
  // nested zip (Android: APK → assets/data.zip) makes each seek touch the
  // outer archive again — multi-minute stalls on eMMC. Load once into RAM.
  std::string path = m_filename;
  while (!path.empty() && path[0] == '/')
    path.erase(path.begin());

  PHYSFS_file* file = PHYSFS_openRead(path.c_str());
  if (!file) {
    std::ostringstream msg;
    msg << "Couldn't open TTFFont '" << m_filename << "': "
        << PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode());
    throw std::runtime_error(msg.str());
  }

  PHYSFS_sint64 len = PHYSFS_fileLength(file);
  if (len <= 0) {
    PHYSFS_close(file);
    throw std::runtime_error("TTFFont '" + m_filename + "': empty or unreadable");
  }

  m_font_blob.resize(static_cast<size_t>(len));
  PHYSFS_sint64 got = PHYSFS_readBytes(file, m_font_blob.data(), static_cast<PHYSFS_uint64>(len));
  PHYSFS_close(file);
  if (got != len) {
    throw std::runtime_error("TTFFont '" + m_filename + "': short read");
  }

  SDL_IOStream* rw = SDL_IOFromConstMem(m_font_blob.data(), m_font_blob.size());
  if (!rw) {
    throw std::runtime_error(std::string("TTFFont SDL_IOFromConstMem: ") + SDL_GetError());
  }

  m_font = TTF_OpenFontIO(rw, true, static_cast<float>(font_size)); // frees rw
  if (!m_font)
  {
    std::ostringstream msg;
    msg << "Couldn't load TTFFont: " << m_filename << ": " << SDL_GetError();
    throw std::runtime_error(msg.str());
  }
  log_info("TTFFont: loaded '{}' ({} bytes) into memory", m_filename, m_font_blob.size());
}

TTFFont::~TTFFont()
{
  TTF_CloseFont(m_font);
}

float
TTFFont::get_text_width(std::string const& text) const
{
  if (text.empty())
    return 0.0f;

  float max_width = 0.0f;

  LineIterator iter(text);
  while (iter.next())
  {
    std::string const& line = iter.get();

    // Since get_cached_surface_width() takes a surface from the cache
    // instead of generating it from scratch,
    // it should be faster than doing a whole layout.
    int line_width = TTFSurfaceManager::current()->get_cached_surface_width(*this, line);
    if (line_width < 0) {
      // Not in cache
      int w = 0;
      int h = 0;
      if (!TTF_GetStringSize(m_font, line.c_str(), line.size(), &w, &h)) {
        log_error("TTFFont::get_text_width(): {}", SDL_GetError());
      }
      int const grow = std::max(get_border() * 2, get_shadow_size() * 2);
      line_width = w + grow;
    }
    max_width = std::max(max_width, static_cast<float>(line_width));
  }

  return max_width;
}

float
TTFFont::get_text_height(std::string const& text) const
{
  if (text.empty())
    return 0.0f;

  // since UTF8 multibyte characters are decoded with values
  // outside the ASCII range there is no risk of overlapping and
  // thus we don't need to decode the utf-8 string
  return std::accumulate(text.begin(), text.end(), get_height(), [this] (float accumulator, const char c) {
    return accumulator += (c == '\n' ? get_height() : 0.0f);
  });
}

void
TTFFont::draw_text(Canvas& canvas, std::string const& text,
                   Vector const& pos, FontAlignment alignment, int layer, Color const& color)

{
  float last_y = pos.y - (static_cast<float>(TTF_GetFontHeight(m_font)) - get_height()) / 2.0f;

  LineIterator iter(text);
  while (iter.next())
  {
    std::string const& line = iter.get();

    if (!line.empty())
    {
      TTFSurfacePtr ttf_surface = TTFSurfaceManager::current()->create_surface(*this, line);

      Vector new_pos(pos.x, last_y);

      if (alignment == ALIGN_CENTER)
      {
        new_pos.x -= static_cast<float>(ttf_surface->get_width()) / 2.0f;
      }
      else if (alignment == ALIGN_RIGHT)
      {
        new_pos.x -= static_cast<float>(ttf_surface->get_width());
      }

      // draw text
      canvas.draw_surface(ttf_surface->get_surface(), glm::floor(new_pos), 0.0f, color, Blend(), layer);
    }

    last_y += get_height();
  }
}

std::string
TTFFont::wrap_to_width(std::string const& text, float width, std::string* overflow)
{
  std::string s = text;

  // if text is already smaller, return full text
  if (get_text_width(s) <= width) {
    if (overflow) *overflow = "";
    return s;
  }

  // if we can find a whitespace character to break at, return text up to this character
  for (int i = static_cast<int>(s.length()) - 1; i >= 0; i--) {
    std::string s2 = s.substr(0,i);
    if (s[i] != ' ') continue;
    if (get_text_width(s2) <= width) {
      if (overflow) *overflow = s.substr(i+1);
      return s.substr(0, i);
    }
  }

  // hard-wrap at width, taking care of multibyte characters
  unsigned int char_bytes = 1;
  for (int i = 0; i < static_cast<int>(s.length()); i += char_bytes) {

    // calculate the number of bytes in the character
    char_bytes = 1;
    auto iter = s.begin() + i + 1; // iter points to next byte
    while ( iter != s.end() && (*iter & 128) && !(*iter & 64) ) {
      // this is a "continuation" byte in the form 10xxxxxx
      ++iter;
      ++char_bytes;
    }

    // check whether text now goes over allowed width, and if so
    // return everything up to the character and put the rest in the overflow
    std::string s2 = s.substr(0,i+char_bytes);
    if (get_text_width(s2) > width) {
      if (i == 0) i += char_bytes; // edge case when even one char is too wide
      if (overflow) *overflow = s.substr(i);
      return s.substr(0, i);
    }
  }

  // should in theory never reach here
  if (overflow) *overflow = "";
  return s;
}

/* EOF */
