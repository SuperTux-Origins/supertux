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
#include "ecs/scripted_behaviors.hpp"

#include <stdexcept>

#include "ecs/registry.hpp"
#include "ecs/systems.hpp"
#include "math/random.hpp"
#include "object/archetype_object.hpp"
#include "object/player.hpp"
#include "scripting/scripted_object.hpp"
#include "scripting/spotlight.hpp"
#include "sprite/sprite.hpp"
#include "sprite/sprite_manager.hpp"
#include "squirrel/squirrel_util.hpp"
#include "supertux/physic.hpp"
#include "supertux/sector.hpp"
#include "util/fade_helper.hpp"
#include "util/log.hpp"
#include "video/drawing_context.hpp"

namespace {

// ScriptedObject -----------------------------------------------------

void scripted_construct(ArchetypeObject& self)
{
  ScriptedObject const& object = ecs::get<ScriptedObject>(self.get_entity());
  ecs::emplace<Physic>(self.get_entity());

  if (self.get_name().empty()) {
    self.set_name("unnamed" + std::to_string(graphicsRandom.rand()));
    log_warning("Scripted object must have a name specified, setting to: {}", self.get_name());
  }
  self.m_layer = object.layer;
  self.set_group(object.solid ? COLGROUP_MOVING_STATIC : COLGROUP_DISABLED);
}

void scripted_update(ArchetypeObject& self, float dt_sec)
{
  ScriptedObject& object = ecs::get<ScriptedObject>(self.get_entity());
  if (!object.physic_enabled)
    return;

  Physic& physic = ecs::get<Physic>(self.get_entity());
  if (object.new_vel_set) {
    physic.set_velocity(object.new_vel.x, object.new_vel.y);
    object.new_vel_set = false;
  }
  self.m_col.set_movement(physic.get_movement(dt_sec));
}

void scripted_draw(ArchetypeObject& self, DrawingContext& context)
{
  if (!ecs::get<ScriptedObject>(self.get_entity()).visible) return;
  self.default_draw(context);
}

void scripted_collision_solid(ArchetypeObject& self, CollisionHit const& hit)
{
  if (!ecs::get<ScriptedObject>(self.get_entity()).physic_enabled)
    return;

  Physic& physic = ecs::get<Physic>(self.get_entity());
  if (hit.bottom) {
    if (physic.get_velocity_y() > 0)
      physic.set_velocity_y(0);
  } else if (hit.top) {
    physic.set_velocity_y(.1f);
  }
  if (hit.left || hit.right) {
    physic.set_velocity_x(0);
  }
}

HitResponse scripted_collision(ArchetypeObject& self, GameObject& other, CollisionHit const& /*hit*/)
{
  ScriptedObject const& object = ecs::get<ScriptedObject>(self.get_entity());
  if (dynamic_cast<Player*>(&other) && !object.hit_script.empty()) {
    Sector::get().run_script(object.hit_script, "hit-script");
  }
  return FORCE_MOVE;
}

void scripted_expose(ArchetypeObject& self, HSQUIRRELVM vm, SQInteger table_idx)
{
  expose_object(vm, table_idx, std::make_unique<scripting::ScriptedObject>(self.get_uid()), self.get_name());
}

void scripted_unexpose(ArchetypeObject& self, HSQUIRRELVM vm, SQInteger table_idx)
{
  unexpose_object(vm, table_idx, self.get_name());
}

// Spotlight ----------------------------------------------------------

void spotlight_construct(ArchetypeObject& self)
{
  Spotlight& spot = ecs::get<Spotlight>(self.get_entity());
  // the size is fixed, the area only gives the position
  self.m_col.m_bbox.set_size(32, 32);
  self.m_layer = spot.layer;

  spot.center.value = SpriteManager::current()->create("images/objects/spotlight/spotlight_center.sprite");
  spot.base.value = SpriteManager::current()->create("images/objects/spotlight/spotlight_base.sprite");
  spot.lights.value = SpriteManager::current()->create("images/objects/spotlight/spotlight_lights.sprite");
  spot.light.value = SpriteManager::current()->create("images/objects/spotlight/light.sprite");
  spot.lightcone.value = SpriteManager::current()->create("images/objects/spotlight/lightcone.sprite");
}

void spotlight_update(ArchetypeObject& self, Spotlight& spot, float dt_sec)
{
  // run the script fades
  self.GameObject::update(dt_sec);

  switch (spot.direction)
  {
    case Spotlight::Direction::CLOCKWISE:
      spot.angle += dt_sec * spot.speed;
      break;
    case Spotlight::Direction::COUNTERCLOCKWISE:
      spot.angle -= dt_sec * spot.speed;
      break;
    case Spotlight::Direction::STOPPED:
      break;
  }
}

void spotlight_draw(ArchetypeObject& self, DrawingContext& context)
{
  Spotlight const& spot = ecs::get<Spotlight>(self.get_entity());
  Vector const pos = self.m_col.m_bbox.p1();

  spot.light.value->set_color(spot.color);
  spot.light.value->set_blend(Blend::ADD);
  spot.light.value->set_angle(spot.angle);
  spot.light.value->draw(context.light(), pos, spot.layer);

  spot.lights.value->set_angle(spot.angle);
  spot.lights.value->draw(context.color(), pos, spot.layer);

  spot.base.value->set_angle(spot.angle);
  spot.base.value->draw(context.color(), pos, spot.layer);

  spot.center.value->draw(context.color(), pos, spot.layer);

  spot.lightcone.value->set_angle(spot.angle);
  spot.lightcone.value->draw(context.color(), pos, LAYER_FOREGROUND1 + 10);
}

void spotlight_expose(ArchetypeObject& self, HSQUIRRELVM vm, SQInteger table_idx)
{
  if (self.get_name().empty())
    return;
  expose_object(vm, table_idx, std::make_unique<scripting::Spotlight>(self.get_uid()), self.get_name());
}

void spotlight_unexpose(ArchetypeObject& self, HSQUIRRELVM vm, SQInteger table_idx)
{
  if (self.get_name().empty())
    return;
  unexpose_object(vm, table_idx, self.get_name());
}

void ease(ArchetypeObject& self, float* value, float time, float target, EasingMode ease)
{
  self.m_fade_helpers.push_back(std::make_unique<FadeHelper>(value, time, target, getEasingByName(ease)));
}

} // namespace

namespace scripted_object {

void set_solid(ArchetypeObject& self, bool solid)
{
  ecs::get<ScriptedObject>(self.get_entity()).solid = solid;
  self.set_group(solid ? COLGROUP_MOVING_STATIC : COLGROUP_DISABLED);
}

void set_velocity(ArchetypeObject& self, Vector const& velocity)
{
  ScriptedObject& object = ecs::get<ScriptedObject>(self.get_entity());
  object.new_vel = velocity;
  object.new_vel_set = true;
}

} // namespace scripted_object

namespace scripted_systems {

void update_spotlights(GameObjectManager const& manager, float dt_sec)
{
  ecs::each<Spotlight>(manager, [dt_sec](GameObject& object, Spotlight& spot) {
    spotlight_update(static_cast<ArchetypeObject&>(object), spot, dt_sec);
  });
}

} // namespace scripted_systems

namespace spotlight {

Spotlight::Direction direction_from_string(std::string const& text)
{
  if (text == "clockwise") {
    return Spotlight::Direction::CLOCKWISE;
  } else if (text == "counter-clockwise") {
    return Spotlight::Direction::COUNTERCLOCKWISE;
  } else if (text == "stopped") {
    return Spotlight::Direction::STOPPED;
  }
  throw std::runtime_error("Invalid spotlight direction from string '" + text + "'");
}

void ease_angle(ArchetypeObject& self, float time, float target, EasingMode easing)
{
  ease(self, &ecs::get<Spotlight>(self.get_entity()).angle, time, target, easing);
}

void ease_speed(ArchetypeObject& self, float time, float target, EasingMode easing)
{
  ease(self, &ecs::get<Spotlight>(self.get_entity()).speed, time, target, easing);
}

void ease_color(ArchetypeObject& self, float time, Color const& target, EasingMode easing)
{
  Color& color = ecs::get<Spotlight>(self.get_entity()).color;
  ease(self, &color.red, time, target.red, easing);
  ease(self, &color.green, time, target.green, easing);
  ease(self, &color.blue, time, target.blue, easing);
  ease(self, &color.alpha, time, target.alpha, easing);
}

} // namespace spotlight

template<>
ObjectBehavior const& object_behavior_of<ScriptedObject>()
{
  static ObjectBehavior const behavior = {
    .construct = &scripted_construct,
    .expose = &scripted_expose,
    .unexpose = &scripted_unexpose,
    .update = &scripted_update,
    .draw = &scripted_draw,
    .collision = &scripted_collision,
    .collision_solid = &scripted_collision_solid,
  };
  return behavior;
}

template<>
ObjectBehavior const& object_behavior_of<Spotlight>()
{
  static ObjectBehavior const behavior = {
    .construct = &spotlight_construct,
    .expose = &spotlight_expose,
    .unexpose = &spotlight_unexpose,
    .draw = &spotlight_draw,
  };
  return behavior;
}

/* EOF */
