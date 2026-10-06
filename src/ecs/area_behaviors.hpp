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
#ifndef HEADER_SUPERTUX_ECS_AREA_BEHAVIORS_HPP
#define HEADER_SUPERTUX_ECS_AREA_BEHAVIORS_HPP

#include "ecs/area_components.hpp"
#include "ecs/object_behavior.hpp"

template<> ObjectBehavior const& object_behavior_of<Trigger>();
template<> ObjectBehavior const& object_behavior_of<Door>();
template<> ObjectBehavior const& object_behavior_of<Switch>();
template<> ObjectBehavior const& object_behavior_of<Climbable>();
template<> ObjectBehavior const& object_behavior_of<ScriptTrigger>();
template<> ObjectBehavior const& object_behavior_of<SecretArea>();
template<> ObjectBehavior const& object_behavior_of<SequenceTrigger>();
template<> ObjectBehavior const& object_behavior_of<Wind>();

namespace trigger {

/** Track contact with other if it is a player, for behaviors that
    replace the Trigger collision handler */
HitResponse collision(ArchetypeObject& self, GameObject& other);

/** Send ACTIVATE to object if it has a Trigger */
void activate(GameObject& object, Player& player);

} // namespace trigger

class GameObjectManager;

/** System passes, see ecs::update_systems() */
namespace area_systems {

/** Open and close doors */
void update_doors(GameObjectManager const& manager, float dt_sec);
/** Animate switches and run their scripts */
void update_switches(GameObjectManager const& manager, float dt_sec);
/** Emit wind particles */
void update_winds(GameObjectManager const& manager, float dt_sec);

} // namespace area_systems

namespace wind {

void start(ArchetypeObject& self);
void stop(ArchetypeObject& self);

} // namespace wind

#endif

/* EOF */
