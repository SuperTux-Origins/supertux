//  SuperTux
//  Copyright (C) 2026 Ingo Ruhnke <grumbel@gmail.com>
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
#ifndef HEADER_SUPERTUX_ECS_SCRIPTED_COMPONENTS_HPP
#define HEADER_SUPERTUX_ECS_SCRIPTED_COMPONENTS_HPP

#include <string>
#include <vector>

#include "ecs/runtime_state.hpp"
#include "math/vector.hpp"
#include "sprite/sprite_ptr.hpp"
#include "util/reader.hpp"
#include "util/reader_mapping.hpp"
#include "video/color.hpp"
#include "video/layer.hpp"

/** Components of scenery that level scripts drive. */

/** A sprite object that level scripts move, show, hide and make solid
    through the ScriptedObject API; runs hit-script when a player
    touches it (scriptedobject). Always scriptable: it gets a name if
    the level gives none. */
struct ScriptedObject
{
  bool solid = true;
  bool physic_enabled = true;
  bool visible = true;
  std::string hit_script;
  int layer = LAYER_OBJECTS;

  // state
  bool new_vel_set = false; /**< apply new_vel at the next update */
  Vector new_vel = Vector(0.0f, 0.0f);
};

inline void read_component(ReaderMapping const& mapping, ScriptedObject& object)
{
  mapping.read("solid", object.solid);
  mapping.read("physic-enabled", object.physic_enabled);
  mapping.read("visible", object.visible);
  mapping.read("hit-script", object.hit_script);
  object.layer = reader_get_layer(mapping, object.layer);
}

/** A rotating spotlight that lights up the lightmap (spotlight).
    Levels set angle, speed, r-direction, color and layer. Scriptable
    as a Spotlight. */
struct Spotlight
{
  /** script fade helpers point at angle, speed and color */
  static constexpr auto in_place_delete = true;

  enum class Direction { CLOCKWISE, COUNTERCLOCKWISE, STOPPED };

  float angle = 0.0f;
  float speed = 50.0f; /**< degrees per second */
  Direction direction = Direction::CLOCKWISE;
  Color color = Color(1.0f, 1.0f, 1.0f);
  int layer = 0;

  // state
  RuntimeState<SpritePtr> center = {};
  RuntimeState<SpritePtr> base = {};
  RuntimeState<SpritePtr> lights = {};
  RuntimeState<SpritePtr> light = {};
  RuntimeState<SpritePtr> lightcone = {};
};

namespace spotlight {

/** "clockwise", "counter-clockwise" or "stopped"; throws otherwise */
Spotlight::Direction direction_from_string(std::string const& text);

} // namespace spotlight

inline void read_component(ReaderMapping const& mapping, Spotlight& spot)
{
  mapping.read("angle", spot.angle);
  mapping.read("speed", spot.speed);
  bool counter_clockwise;
  if (!mapping.read("r-direction", spot.direction, spotlight::direction_from_string) &&
      mapping.read("counter-clockwise", counter_clockwise)) {
    // backward compatibility
    spot.direction = counter_clockwise ? Spotlight::Direction::COUNTERCLOCKWISE : Spotlight::Direction::CLOCKWISE;
  }
  std::vector<float> color;
  if (mapping.read("color", color)) {
    spot.color = Color(color);
  }
  mapping.read("layer", spot.layer);
}

#endif

/* EOF */
