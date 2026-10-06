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
#ifndef HEADER_SUPERTUX_ECS_SYSTEMS_HPP
#define HEADER_SUPERTUX_ECS_SYSTEMS_HPP

#include "ecs/object_ref.hpp"
#include "ecs/registry.hpp"
#include "supertux/game_object.hpp"

class GameObjectManager;

namespace ecs {

/** Marks the entity of an object that is in a GameObjectManager. The
    registry is global and inactive sectors keep their entities, so
    systems only process the entities of the manager they run for. */
struct InManager
{
  GameObjectManager const* manager;
};

/** Call f(object, components...) for each object of manager that has
    the components and is not scheduled for removal. The order is the
    registry's, not the manager's: systems must not depend on it. */
template<typename... T, typename F>
void each(GameObjectManager const& manager, F&& f)
{
  registry().view<InManager, ObjectRef, T...>().each(
    [&manager, &f](InManager const& scope, ObjectRef const& ref, T&... components) {
      if (scope.manager == &manager && ref.object->is_valid()) {
        f(*ref.object, components...);
      }
    });
}

/** Run the system passes over the objects of manager, after the
    objects' own update() */
void update_systems(GameObjectManager& manager, float dt_sec);

} // namespace ecs

#endif

/* EOF */
