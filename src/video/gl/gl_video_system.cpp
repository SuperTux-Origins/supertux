//  SuperTux
//  Copyright (C) 2014 Ingo Ruhnke <grumbel@gmail.com>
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

#include "video/gl/gl_video_system.hpp"

#include "supertux/gameconfig.hpp"
#include "supertux/globals.hpp"
#include "util/log.hpp"
#include "video/gl/gl33core_context.hpp"
#include "video/gl/gl_screen_renderer.hpp"
#include "video/gl/gl_texture.hpp"
#include "video/gl/gl_texture_renderer.hpp"
#include "video/glutil.hpp"
#include "video/sdl_surface.hpp"
#include "video/texture_manager.hpp"
#ifdef HAVE_OPENXR
#include "video/gl/gl_program.hpp"
#include "video/gl/xr/stage.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#endif
#include <cstring>
#include <sstream>

GLVideoSystem::GLVideoSystem() :
  m_texture_manager(),
  m_renderer(),
  m_lightmap(),
  m_back_renderer(),
  m_context(),
  m_glcontext(),
  m_viewport()
{
#ifdef HAVE_OPENXR
  if (g_config->vr && !g_config->vr_simulate)
    vr_preload();
#endif
  create_gl_window();

  assert_gl();

  m_context.reset(new GL33CoreContext(*this));

  assert_gl();

  m_texture_manager.reset(new TextureManager);

  assert_gl();

  m_renderer.reset(new GLScreenRenderer(*this));

  assert_gl();

  apply_config();
#ifdef HAVE_OPENXR
  if (g_config->vr)
  {
    m_vr.reset(vr_open("SuperTux", g_config->vr_simulate));
    if (!m_vr)
      throw std::runtime_error("OpenXR initialization failed. Try --vr-simulate without a headset.");
    log_info("VR: {}", vr_description(m_vr.get()));
    vr_recenter(m_vr.get());
    if (!g_config->vr_simulate)
      set_vsync(0);
  }
#endif
}

GLVideoSystem::~GLVideoSystem()
{
#ifdef HAVE_OPENXR
  m_vr.reset();
#endif
  SDL_GL_DeleteContext(m_glcontext);
}

std::string
GLVideoSystem::get_name() const
{
  assert_gl();

  std::ostringstream out;
  out << m_context->get_name() << " - ";

  char const* version = reinterpret_cast<char const*>(glGetString(GL_VERSION));
  if (version) {
    out << version;
  } else {
    out << "(unknown)";
  }

  assert_gl();

  return out.str();
}

void
GLVideoSystem::create_gl_window()
{
#if defined(USE_OPENGLES2)
  // GLES stacks (Android, R36S, WebGL): prefer driver defaults for color/
  // depth/stencil. Hand-tuned sizes have caused "Could not create EGL window
  // surface" on ArkOS (see PORTING.md). Only request ES 2.0 profile.
  log_info("Requesting OpenGLES2 context (default pixel format)");
  // Help SDL pick the EGL/GLES path on Mali (ArkOS / R36S).
  SDL_SetHint(SDL_HINT_OPENGL_ES_DRIVER, "1");
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
#else
  log_info("Requesting OpenGL 3.3 Core context");
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  // Desktop: request a modest color buffer (historical SuperTux defaults).
  SDL_GL_SetAttribute(SDL_GL_RED_SIZE,   5);
  SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 5);
  SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE,  5);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
#endif

  create_sdl_window(SDL_WINDOW_OPENGL);
  create_gl_context();
}

void
GLVideoSystem::create_gl_context()
{
  m_glcontext = SDL_GL_CreateContext(m_sdl_window.get());
  if (!m_glcontext)
  {
    // Calling glGetError() without a context aborts on some Mali/ArkOS stacks
    // (Pingus PORTING: failed GLES context → assert/abort). Throw cleanly.
    throw std::runtime_error(
      std::string("SDL_GL_CreateContext failed: ") + SDL_GetError());
  }

#if !defined(USE_OPENGLES2)
  // GLAD leaves all gl* pointers NULL until loaded. assert_gl() / any GL call
  // before this is a null deref (signal 11). GLEW still had real libGL symbols
  // for some core entry points when linked; GLAD does not.
  if (!gladLoadGL(reinterpret_cast<GLADloadfunc>(SDL_GL_GetProcAddress)))
  {
    throw std::runtime_error("GLVideoSystem: gladLoadGL failed (no GL context or loader?)");
  }
  log_info("OpenGL: {}", reinterpret_cast<char const*>(glGetString(GL_VERSION)));
  log_info("GLAD: OpenGL 3.3 core loader ready");
#endif

  assert_gl();

  if (g_config->try_vsync) {
    // we want vsync for smooth scrolling
#ifdef __EMSCRIPTEN__
    // Adaptive (-1) is unsupported in WebGL and leaves a sticky SDL error;
    // requestAnimationFrame already provides pacing — interval 1 is enough.
    if (SDL_GL_SetSwapInterval(1) != 0)
      log_info("no support for vsync: {}", SDL_GetError());
#else
    if (SDL_GL_SetSwapInterval(-1) != 0)
    {
      log_info("no support for late swap tearing vsync: {}", SDL_GetError());
      if (SDL_GL_SetSwapInterval(1))
      {
        log_info("no support for vsync: {}", SDL_GetError());
      }
    }
#endif
  }

  assert_gl();
}

void
GLVideoSystem::apply_config()
{
  apply_video_mode();

  Size target_size = g_config->use_fullscreen ?
    ((g_config->fullscreen_size == Size(0, 0)) ? m_desktop_size : g_config->fullscreen_size) :
    g_config->window_size;

  m_viewport = Viewport::from_size(target_size, m_desktop_size);

#ifdef __ANDROID__
  // SDL2 on Android reports display resolution size including the camera cutout,
  // however it will not draw inside the cutout, so we must use the window size here
  // instead of the display resolution, or the video will be rendered partly outside of the screen.
  m_viewport = Viewport::from_size(g_config->window_size, g_config->window_size);
#endif

  m_lightmap.reset(new GLTextureRenderer(*this, m_viewport.get_screen_size(), 5));
  m_back_renderer.reset(new GLTextureRenderer(*this, m_viewport.get_screen_size(), 1));
}

Renderer&
GLVideoSystem::get_renderer() const
{
  return *m_renderer;
}

Renderer&
GLVideoSystem::get_lightmap() const
{
  return *m_lightmap;
}

Renderer*
GLVideoSystem::get_back_renderer() const
{
  return m_back_renderer.get();
}

TexturePtr
GLVideoSystem::new_texture(SDL_Surface const& image, Sampler const& sampler)
{
  return TexturePtr(new GLTexture(image, sampler));
}

#ifdef HAVE_OPENXR
int
GLVideoSystem::begin_views()
{
  if (!m_vr)
    return 1;

  m_eye = 0;
  m_stereo = vr_begin_frame(m_vr.get(), m_eyes) == VR_RENDER;
  if (vr_exit_requested(m_vr.get()))
  {
    SDL_Event event{};
    event.type = SDL_QUIT;
    SDL_PushEvent(&event);
  }
  return m_stereo ? 2 : 1;
}

void
GLVideoSystem::bind_eye()
{
  const auto& eye = m_eyes[m_eye];
  vr_bind_eye(m_vr.get(), m_eye++);
  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LEQUAL);
  glClearColor(0.018f, 0.014f, 0.03f, 1);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  constexpr float near_z = 0.05f;
  const auto projection = glm::frustum(near_z * eye.tan_left, near_z * eye.tan_right,
                                       near_z * eye.tan_down, near_z * eye.tan_up, near_z, 20.f);
  // Row-major eye orientation read as column-major is the inverse rotation.
  const glm::mat4 rotation(glm::make_mat3(eye.rot));
  const auto vp = projection * glm::translate(rotation, -glm::make_vec3(eye.pos));
  const auto& program = static_cast<GL33CoreContext&>(*m_context).get_program();
  glUniform3fv(program.get_uniform_location("eye_position"), 1, eye.pos);
  glUniform1f(program.get_uniform_location("frame_distance"), stage::distance(LAYER_HUD));
  glUniformMatrix4fv(program.get_uniform_location("eye_vp"), 1, GL_FALSE, glm::value_ptr(vp));
  glUniform2f(program.get_uniform_location("stage_size"),
              static_cast<float>(m_viewport.get_screen_width()),
              static_cast<float>(m_viewport.get_screen_height()));
}
#endif

void
GLVideoSystem::flip()
{
  assert_gl();
#ifdef HAVE_OPENXR
  if (m_stereo)
  {
    const auto& program = static_cast<GL33CoreContext&>(*m_context).get_program();
    glUniform2f(program.get_uniform_location("stage_size"), 0, 0);
    glDisable(GL_DEPTH_TEST);
    vr_end_frame(m_vr.get());
    int w, h;
    SDL_GL_GetDrawableSize(m_sdl_window.get(), &w, &h);
    vr_mirror(m_vr.get(), w, h);
    m_stereo = false;
  }
#endif
  SDL_GL_SwapWindow(m_sdl_window.get());
}

void
GLVideoSystem::set_vsync(int mode)
{
  if (SDL_GL_SetSwapInterval(mode) < 0)
  {
    log_warning("Setting vsync mode failed: {}", SDL_GetError());
  }
  else
  {
    log_info("Setting vsync mode to {}", mode);
  }
}

int
GLVideoSystem::get_vsync() const
{
  return SDL_GL_GetSwapInterval();
}

SDLSurfacePtr
GLVideoSystem::make_screenshot()
{
  assert_gl();

  GLint viewport[4];
  glGetIntegerv(GL_VIEWPORT, viewport);

  int const& viewport_x = viewport[0];
  int const& viewport_y = viewport[1];
  int const& viewport_width = viewport[2];
  int const& viewport_height = viewport[3];

  SDLSurfacePtr surface = SDLSurface::create_rgb(viewport_width, viewport_height);

  std::vector<char> pixels(3 * viewport_width * viewport_height);

  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(viewport_x, viewport_y, viewport_width, viewport_height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

  SDL_LockSurface(surface.get());
  for (int i = 0; i < viewport_height; i++)
  {
    char* src = &pixels[3 * viewport_width * (viewport_height - i - 1)];
    char* dst = (static_cast<char*>(surface->pixels)) + i * surface->pitch;
    memcpy(dst, src, 3 * viewport_width);
  }
  SDL_UnlockSurface(surface.get());

  assert_gl();

  return surface;
}

/* EOF */
