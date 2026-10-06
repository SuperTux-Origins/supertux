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
#include "ecs/systems.hpp"

#include "ecs/area_behaviors.hpp"
#include "ecs/scripted_behaviors.hpp"

namespace ecs {

void update_systems(GameObjectManager& manager, float dt_sec)
{
  // Only behaviors that do not depend on the update order of other
  // objects run here; the rest still run per object, in manager order.
  area_systems::update_doors(manager, dt_sec);
  area_systems::update_switches(manager, dt_sec);
  area_systems::update_winds(manager, dt_sec);
  scripted_systems::update_spotlights(manager, dt_sec);
}

} // namespace ecs

/* EOF */
