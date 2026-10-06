//  SuperTux
//  Copyright (C) 2016 Ingo Ruhnke <grumbel@gmail.com>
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

#include "scripting/scripted_object.hpp"

#include "ecs/registry.hpp"
#include "ecs/scripted_behaviors.hpp"
#include "object/archetype_object.hpp"
#include "sprite/sprite.hpp"
#include "supertux/physic.hpp"

namespace scripting {

void
ScriptedObject::set_action(std::string const& animation)
{
  SCRIPT_GUARD_VOID;
  object.m_sprite->set_action(animation);
}

std::string
ScriptedObject::get_action() const
{
  SCRIPT_GUARD_DEFAULT;
  return object.get_action();
}

void
ScriptedObject::move(float x, float y)
{
  SCRIPT_GUARD_VOID;
  object.m_col.m_bbox.move(Vector(x, y));
}

void
ScriptedObject::set_pos(float x, float y)
{
  SCRIPT_GUARD_VOID;
  object.set_pos(Vector(x, y));
}

float
ScriptedObject::get_pos_x() const
{
  SCRIPT_GUARD_DEFAULT;
  return object.get_pos().x;
}

float
ScriptedObject::get_pos_y() const
{
  SCRIPT_GUARD_DEFAULT;
  return object.get_pos().y;
}

void
ScriptedObject::set_velocity(float x, float y)
{
  SCRIPT_GUARD_VOID;
  scripted_object::set_velocity(object, Vector(x, y));
}

float
ScriptedObject::get_velocity_x() const
{
  SCRIPT_GUARD_DEFAULT;
  return ecs::get<Physic>(object.get_entity()).get_velocity_x();
}

float
ScriptedObject::get_velocity_y() const
{
  SCRIPT_GUARD_DEFAULT;
  return ecs::get<Physic>(object.get_entity()).get_velocity_y();
}

void
ScriptedObject::enable_gravity(bool f)
{
  SCRIPT_GUARD_VOID;
  ecs::get<Physic>(object.get_entity()).enable_gravity(f);
}

bool
ScriptedObject::gravity_enabled() const
{
  SCRIPT_GUARD_DEFAULT;
  return ecs::get<Physic>(object.get_entity()).gravity_enabled();
}

void
ScriptedObject::set_visible(bool visible)
{
  SCRIPT_GUARD_VOID;
  ecs::get<::ScriptedObject>(object.get_entity()).visible = visible;
}

bool
ScriptedObject::is_visible() const
{
  SCRIPT_GUARD_DEFAULT;
  return ecs::get<::ScriptedObject>(object.get_entity()).visible;
}

void
ScriptedObject::set_solid(bool solid)
{
  SCRIPT_GUARD_VOID;
  scripted_object::set_solid(object, solid);
}

bool
ScriptedObject::is_solid() const
{
  SCRIPT_GUARD_DEFAULT;
  return ecs::get<::ScriptedObject>(object.get_entity()).solid;
}

std::string
ScriptedObject::get_name() const
{
  SCRIPT_GUARD_DEFAULT;
  return object.get_name();
}

} // namespace scripting

/* EOF */
