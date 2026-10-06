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
#ifndef HEADER_SUPERTUX_ECS_SCRIPTED_BEHAVIORS_HPP
#define HEADER_SUPERTUX_ECS_SCRIPTED_BEHAVIORS_HPP

#include "ecs/object_behavior.hpp"
#include "ecs/scripted_components.hpp"
#include "math/easing.hpp"

template<> ObjectBehavior const& object_behavior_of<ScriptedObject>();
template<> ObjectBehavior const& object_behavior_of<Spotlight>();

class GameObjectManager;

/** System passes, see ecs::update_systems() */
namespace scripted_systems {

/** Rotate spotlights and run their script fades */
void update_spotlights(GameObjectManager const& manager, float dt_sec);

} // namespace scripted_systems

namespace scripted_object {

void set_solid(ArchetypeObject& self, bool solid);
/** applied at the next update */
void set_velocity(ArchetypeObject& self, Vector const& velocity);

} // namespace scripted_object

namespace spotlight {

void ease_angle(ArchetypeObject& self, float time, float target, EasingMode easing = EasingMode::EaseNone);
void ease_speed(ArchetypeObject& self, float time, float target, EasingMode easing = EasingMode::EaseNone);
void ease_color(ArchetypeObject& self, float time, Color const& target, EasingMode easing = EasingMode::EaseNone);

} // namespace spotlight

#endif

/* EOF */
