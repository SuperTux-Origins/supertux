// SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <gtest/gtest.h>
#include <physfs.h>

#include "video/sdl_surface.hpp"

namespace {

class ScreenshotTest : public testing::Test
{
protected:
  const std::string directory = testing::TempDir();
  const std::string filename = "supertux-" + std::to_string(SDL_GetTicksNS()) + ".png";
  const bool own_physfs = !PHYSFS_isInit();

  void SetUp() override
  {
    if (own_physfs)
    {
      ASSERT_TRUE(PHYSFS_init("sdl_surface_test"));
    }
    ASSERT_TRUE(PHYSFS_setWriteDir(directory.c_str()));
    ASSERT_TRUE(PHYSFS_mount(directory.c_str(), nullptr, 0));
  }

  void TearDown() override
  {
    EXPECT_TRUE(PHYSFS_delete(filename.c_str()));
    PHYSFS_unmount(directory.c_str());
    PHYSFS_setWriteDir(nullptr);
    if (own_physfs)
      PHYSFS_deinit();
  }
};

TEST_F(ScreenshotTest, RoundTripPaddedRgbRows)
{
  auto screenshot = SDLSurface::create_rgb(3, 2);
  ASSERT_TRUE(SDL_FillSurfaceRect(screenshot.get(), nullptr, SDL_MapSurfaceRGB(screenshot.get(), 1, 2, 3)));
  ASSERT_TRUE(SDL_WriteSurfacePixel(screenshot.get(), 2, 1, 42, 87, 169, 255));
  ASSERT_TRUE(SDLSurface::save_png(*screenshot, filename));

  auto image = SDLSurface::from_file("/" + filename);
  EXPECT_EQ(SDL_PIXELFORMAT_RGBA32, image->format);
  EXPECT_EQ(3, image->w);
  EXPECT_EQ(2, image->h);
  Uint8 r, g, b, a;
  ASSERT_TRUE(SDL_ReadSurfacePixel(image.get(), 2, 1, &r, &g, &b, &a));
  EXPECT_EQ(42, r);
  EXPECT_EQ(87, g);
  EXPECT_EQ(169, b);
  EXPECT_EQ(255, a);
}

} // namespace
