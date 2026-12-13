//  SuperTux
//  Copyright (C) 2006 Matthias Braun <matze@braunis.de>
//	Updated by GiBy 2013 for SDL2 <giby_the_kid@yahoo.fr>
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

#include "video/gl/gl_screen_renderer.hpp"

#include "video/drawing_request.hpp"
#include "video/layer.hpp"
#include "video/gl/gl_context.hpp"
#include "video/gl/gl_video_system.hpp"
#include "video/glutil.hpp"

GLScreenRenderer::GLScreenRenderer(GLVideoSystem& video_system) :
  GLRenderer(video_system)
{
}

GLScreenRenderer::~GLScreenRenderer()
{
}

void
GLScreenRenderer::start_draw()
{
  assert_gl();

  GLContext& context = m_video_system.get_context();
  context.bind(m_video_system.get_gamma());

  context.blend_func(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

#ifdef HAVE_OPENXR
  if (m_video_system.stereo())
  {
    m_video_system.bind_eye();

    // A narrow wooden surround gives the stage a visible edge in dark levels.
    const auto size = get_logical_size();
    const float w = static_cast<float>(size.width);
    const float h = static_cast<float>(size.height);
    m_painter.set_clip_rect(Rect(-24, -24, size.width + 24, size.height + 24));
    m_painter.set_layer(LAYER_HUD);
    FillRectRequest rail;
    rail.color = Color(0.32f, 0.14f, 0.09f);
    for (const auto& rect : {Rectf(-12, -12, w + 12, 0), Rectf(-12, 0, 0, h),
                             Rectf(w, 0, w + 12, h), Rectf(-20, h, w + 20, h + 18)})
    {
      rail.rect = rect;
      m_painter.draw_filled_rect(rail);
    }
    return;
  }
#endif

  Viewport const& viewport = m_video_system.get_viewport();
  Rect const& rect = viewport.get_rect();

  glViewport(rect.left, rect.top, rect.get_width(), rect.get_height());

  context.ortho(static_cast<float>(viewport.get_screen_width()),
                static_cast<float>(viewport.get_screen_height()),
                true);

  // clear the screen to get rid of lightmap remains
  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);

  assert_gl();
}

void
GLScreenRenderer::end_draw()
{
}

Rect
GLScreenRenderer::get_rect() const
{
  Viewport const& viewport = m_video_system.get_viewport();
  return viewport.get_rect();
}

Size
GLScreenRenderer::get_logical_size() const
{
  Viewport const& viewport = m_video_system.get_viewport();
  return Size(viewport.get_screen_width(),
              viewport.get_screen_height());
}

/* EOF */
