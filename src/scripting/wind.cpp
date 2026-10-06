//  SuperTux
//  Copyright (C) 2006 Matthias Braun <matze@braunis.de>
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

#include "scripting/wind.hpp"

#include "ecs/area_behaviors.hpp"
#include "object/archetype_object.hpp"

namespace scripting {

void Wind::start()
{
  SCRIPT_GUARD_VOID;
  wind::start(object);
}

void Wind::stop()
{
  SCRIPT_GUARD_VOID;
  wind::stop(object);
}

} // namespace scripting

/* EOF */
