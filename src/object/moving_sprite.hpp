//  SuperTux - MovingSprite Base Class
//  Copyright (C) 2006 Christoph Sommer <christoph.sommer@2006.expires.deltadevelopment.de>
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

#ifndef HEADER_SUPERTUX_OBJECT_MOVING_SPRITE_HPP
#define HEADER_SUPERTUX_OBJECT_MOVING_SPRITE_HPP

#include "math/anchor_point.hpp"
#include "sprite/sprite.hpp"
#include "sprite/sprite_ptr.hpp"
#include "supertux/moving_object.hpp"
#include "video/drawing_context.hpp"
#include "video/flip.hpp"

/** Abstract base class for MovingObjects that are represented by a Sprite */
class MovingSprite : public MovingObject
{
public:
  MovingSprite(Vector const& pos,
               std::string const& sprite_name,
               int layer = LAYER_OBJECTS,
               CollisionGroup collision_group = COLGROUP_MOVING);
  MovingSprite(ReaderMapping const& reader,
               Vector const& pos,
               int layer = LAYER_OBJECTS,
               CollisionGroup collision_group = COLGROUP_MOVING);
  /** An empty sprite_name makes a sprite-less area (trigger, wind,
      invisible wall) covering the level object's x, y, width and
      height, 32x32 by default. Only draw() and get_action() handle the
      missing sprite; the rest of the sprite API must not be used. */
  MovingSprite(ReaderMapping const& reader,
               std::string const& sprite_name,
               int layer = LAYER_OBJECTS,
               CollisionGroup collision_group = COLGROUP_MOVING);
  MovingSprite(ReaderMapping const& reader,
               int layer = LAYER_OBJECTS,
               CollisionGroup collision_group = COLGROUP_MOVING);

  void draw(DrawingContext& context) override;
  void update(float dt_sec) override;
  virtual std::string get_default_sprite_name() const { return m_default_sprite_name; }

  int get_layer() const override { return m_layer; }

  std::string get_sprite_name() const;

  /** False for sprite-less areas */
  bool has_sprite() const { return static_cast<bool>(m_sprite); }

  /** The current action of the sprite, empty for sprite-less areas */
  std::string const& get_action() const;
  bool change_sprite(std::string const& new_sprite_name);
  void spawn_explosion_sprites(int count, std::string const& sprite_path);

protected:
  /** set new action for sprite and resize bounding box.  use with
      care as you can easily get stuck when resizing the bounding box. */
  void set_action(std::string const& action, int loops);

  /** set new action for sprite and re-center bounding box.  use with
      care as you can easily get stuck when resizing the bounding
      box. */
  void set_action_centered(std::string const& action, int loops);

  /** set new action for sprite and align bounding boxes at
      anchorPoint.  use with care as you can easily get stuck when
      resizing the bounding box. */
  void set_action(std::string const& action, int loops, AnchorPoint anchorPoint);

protected:
  std::string m_sprite_name;

  /** The default sprite for this MovingObject */
  std::string m_default_sprite_name;
  SpritePtr m_sprite;
  int m_layer; /**< Sprite's z-position. Refer to video/drawing_context.hpp for sensible values. */

  Flip m_flip;

private:
  MovingSprite(MovingSprite const&) = delete;
  MovingSprite& operator=(MovingSprite const&) = delete;
};

#endif

/* EOF */
