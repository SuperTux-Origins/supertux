// SPDX-FileCopyrightText: Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HEADER_SUPERTUX_VIDEO_GL_XR_STAGE_HPP
#define HEADER_SUPERTUX_VIDEO_GL_XR_STAGE_HPP

#include <cmath>
#include <vector>

#include "math/rectf.hpp"
#include "video/layer.hpp"

namespace stage {

// Metres from the viewer. World 1 uses -170/-130/-100 for scenery,
// -1 and 0 for solid terrain, and 100 for foreground tiles.
constexpr float distance(int layer)
{
  if (layer >= LAYER_HUD) return 1.24f;
  if (layer >= LAYER_LIGHTMAP) return 1.29f;
  if (layer >= LAYER_FOREGROUNDTILES) return 1.34f;
  if (layer >= 100) return 1.40f;
  if (layer >= -10) return 1.50f;
  if (layer >= LAYER_BACKGROUNDTILES) return 1.64f;
  if (layer >= -150) return 1.78f;
  if (layer >= LAYER_BACKGROUND1) return 1.92f;
  if (layer > LAYER_BACKGROUND0) return 2.08f;
  return 2.25f;
}

constexpr int vertices_per_tile = 36;

// The front face stays on the gameplay plane. Only the walls sample
// half a texel inside the atlas, stretching the edge pixels backwards.
inline void append_tile(std::vector<float>& positions, std::vector<float>& uvs,
                        const Rectf& rect, float left, float top, float right, float bottom,
                        int texture_width, int texture_height)
{
  const float du = std::copysign(0.5f / static_cast<float>(texture_width), right - left);
  const float dv = std::copysign(0.5f / static_cast<float>(texture_height), bottom - top);
  const float back = -rect.get_width();
  auto vertex = [&](int corner, float z, bool wall) {
    const bool east = corner == 1 || corner == 2;
    const bool south = corner >= 2;
    positions.push_back(east ? rect.get_right() : rect.get_left());
    positions.push_back(south ? rect.get_bottom() : rect.get_top());
    positions.push_back(z);
    const float inset_u = wall ? du : 0;
    const float inset_v = wall ? dv : 0;
    uvs.push_back(east ? right - inset_u : left + inset_u);
    uvs.push_back(south ? bottom - inset_v : top + inset_v);
  };

  for (int j : {0, 1, 2, 0, 2, 3})
    vertex(j, back, false);
  for (int a = 0; a < 4; ++a)
  {
    const int b = (a + 1) % 4;
    vertex(a, 0, true);
    vertex(b, 0, true);
    vertex(b, back, true);
    vertex(a, 0, true);
    vertex(b, back, true);
    vertex(a, back, true);
  }
  // Stage coordinates are Y-down, so reverse the front face for GL_CCW.
  for (int j : {0, 2, 1, 0, 3, 2})
    vertex(j, 0, false);
}

} // namespace stage

#endif
