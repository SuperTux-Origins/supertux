// SPDX-FileCopyrightText: Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <gtest/gtest.h>

#include "video/gl/xr/stage.hpp"

TEST(StageTest, world_one_layers)
{
  EXPECT_GT(stage::distance(-170), stage::distance(-130));
  EXPECT_GT(stage::distance(-130), stage::distance(-100));
  EXPECT_GT(stage::distance(-100), stage::distance(-1));
  EXPECT_EQ(stage::distance(-1), stage::distance(LAYER_TILES));
  EXPECT_EQ(stage::distance(LAYER_TILES), stage::distance(LAYER_OBJECTS));
  EXPECT_GT(stage::distance(LAYER_OBJECTS), stage::distance(100));
  EXPECT_GT(stage::distance(100), stage::distance(LAYER_LIGHTMAP));
  EXPECT_GT(stage::distance(LAYER_LIGHTMAP), stage::distance(LAYER_HUD));
}

TEST(StageTest, extruded_flipped_tile)
{
  std::vector<float> xyz;
  std::vector<float> uv;
  stage::append_tile(xyz, uv, Rectf(4, 8, 36, 40), 0.75f, 0.25f, 0.5f, 0.5f, 128, 128);
  ASSERT_EQ(36u * 3, xyz.size());
  ASSERT_EQ(36u * 2, uv.size());

  for (int face = 0; face < 6; ++face)
  {
    const auto first = static_cast<size_t>(face) * 6;
    for (size_t i = first; i < first + 6; ++i)
    {
      const auto z = xyz[3*i + 2];
      if (face == 0) EXPECT_EQ(-32, z);
      else if (face == 5) EXPECT_EQ(0, z);
      else
      {
        EXPECT_TRUE(z == 0 || z == -32);
        EXPECT_GT(uv[2*i], 0.5f);
        EXPECT_LT(uv[2*i], 0.75f);
        EXPECT_GT(uv[2*i + 1], 0.25f);
        EXPECT_LT(uv[2*i + 1], 0.5f);
      }
    }
  }
  EXPECT_EQ(0.75f, uv[60]);
  EXPECT_EQ(0.5f, uv[62]);
}
