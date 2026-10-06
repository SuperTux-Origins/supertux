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
#include "ecs/area_behaviors.hpp"

#include <algorithm>
#include <sstream>

#include "audio/sound_manager.hpp"
#include "badguy/badguy.hpp"
#include "control/controller.hpp"
#include "ecs/object_behaviors.hpp"
#include "ecs/registry.hpp"
#include "ecs/systems.hpp"
#include "math/random.hpp"
#include "object/archetype_object.hpp"
#include "object/particles.hpp"
#include "object/player.hpp"
#include "object/sprite_particle.hpp"
#include "object/tilemap.hpp"
#include "scripting/wind.hpp"
#include "sprite/sprite.hpp"
#include "squirrel/squirrel_util.hpp"
#include "supertux/colorscheme.hpp"
#include "supertux/debug.hpp"
#include "supertux/fadetoblack.hpp"
#include "supertux/game_object_manager.hpp"
#include "supertux/game_session.hpp"
#include "supertux/level.hpp"
#include "supertux/resources.hpp"
#include "supertux/screen_manager.hpp"
#include "supertux/sector.hpp"
#include "util/gettext.hpp"
#include "util/log.hpp"
#include "video/drawing_context.hpp"
#include "video/video_system.hpp"
#include "video/viewport.hpp"

namespace {

/** The player of an entity, nullptr once the player is gone */
Player* player_of(entt::entity entity)
{
  return static_cast<Player*>(GameObjectManager::get_object_by_entity(entity));
}

void draw_debug_area(ArchetypeObject& self, DrawingContext& context, Color const& color)
{
  if (g_debug.show_collision_rects) {
    context.color().draw_filled_rect(self.m_col.m_bbox, color, 0.0f, LAYER_OBJECTS);
  }
}

// Trigger ------------------------------------------------------------

void trigger_update(ArchetypeObject& self, float /*dt_sec*/)
{
  Trigger& trigger = ecs::get<Trigger>(self.get_entity());

  for (size_t i = 0; i < trigger.touching.size(); ++i)
  {
    entt::entity const entity = trigger.touching[i];
    if (std::find(trigger.hit.begin(), trigger.hit.end(), entity) != trigger.hit.end())
      continue;

    // a player that is gone gets no event
    if (Player* player = player_of(entity)) {
      self.trigger_event(*player, TriggerEvent::LOSETOUCH);
    }
    // the handlers may not add players, but re-fetch to be safe
    Trigger& current = ecs::get<Trigger>(self.get_entity());
    current.touching.erase(current.touching.begin() + static_cast<std::ptrdiff_t>(i));
    i -= 1;
  }

  ecs::get<Trigger>(self.get_entity()).hit.clear();
}

HitResponse trigger_collision(ArchetypeObject& self, GameObject& other, CollisionHit const& /*hit*/)
{
  return trigger::collision(self, other);
}

// Door ---------------------------------------------------------------

std::string const DOOR_SOUND = "sounds/door.wav";

void door_construct(ArchetypeObject& self)
{
  self.set_action("closed", -1);
  SoundManager::current()->preload(DOOR_SOUND);
}

void door_update(ArchetypeObject& self, Door& door)
{
  switch (door.state) {
    case Door::State::CLOSED:
      break;
    case Door::State::OPENING:
      // if door has finished opening, start timer and keep door open
      if (self.m_sprite->animation_done()) {
        door.state = Door::State::OPEN;
        self.m_sprite->set_action("open");
        door.stay_open_timer.start(1.0);
      }
      break;
    case Door::State::OPEN:
      // if door was open long enough, start closing it
      if (door.stay_open_timer.check()) {
        door.state = Door::State::CLOSING;
        self.m_sprite->set_action("closing", 1);
      }
      break;
    case Door::State::CLOSING:
      // if door has finished closing, keep it shut
      if (self.m_sprite->animation_done()) {
        door.state = Door::State::CLOSED;
        self.m_sprite->set_action("closed");
      }
      break;
  }
}

void door_trigger(ArchetypeObject& self, Player& /*player*/, TriggerEvent event)
{
  Door& door = ecs::get<Door>(self.get_entity());
  // if door was activated, start opening it
  if (door.state == Door::State::CLOSED && event == TriggerEvent::ACTIVATE) {
    door.state = Door::State::OPENING;
    SoundManager::current()->play(DOOR_SOUND, self.get_pos());
    self.m_sprite->set_action("opening", 1);
    ScreenManager::current()->set_screen_fade(std::make_unique<FadeToBlack>(FadeToBlack::FADEOUT, 1.0f));
  }
}

HitResponse door_collision(ArchetypeObject& self, GameObject& other, CollisionHit const& /*hit*/)
{
  Door& door = ecs::get<Door>(self.get_entity());
  // if door is open and was touched by a player, teleport the player
  if (door.state == Door::State::OPEN && dynamic_cast<Player*>(&other)) {
    door.state = Door::State::CLOSING;
    self.m_sprite->set_action("closing", 1);
    if (!door.script.empty()) {
      Sector::get().run_script(door.script, "Door");
    }

    if (!door.sector.empty()) {
      GameSession::current()->respawn(door.sector, door.spawnpoint, true);
      ScreenManager::current()->set_screen_fade(std::make_unique<FadeToBlack>(FadeToBlack::FADEIN, 1.0f));
    }
  }

  return trigger::collision(self, other);
}

// Switch -------------------------------------------------------------

std::string const SWITCH_SOUND = "sounds/switch.ogg";

void switch_construct(ArchetypeObject& /*self*/)
{
  SoundManager::current()->preload(SWITCH_SOUND);
}

void switch_run_script(ArchetypeObject& self, std::string const& script)
{
  std::ostringstream location;
  location << "switch" << self.m_col.m_bbox.p1();
  Sector::get().run_script(script, location.str());
}

void switch_update(ArchetypeObject& self, Switch& sw)
{
  switch (sw.state) {
    case Switch::State::OFF:
      break;
    case Switch::State::TURN_ON:
      if (self.m_sprite->animation_done()) {
        switch_run_script(self, sw.script);
        self.m_sprite->set_action("on", 1);
        sw.state = Switch::State::ON;
      }
      break;
    case Switch::State::ON:
      if (self.m_sprite->animation_done() && !sw.bistable) {
        self.m_sprite->set_action("turnoff", 1);
        sw.state = Switch::State::TURN_OFF;
      }
      break;
    case Switch::State::TURN_OFF:
      if (self.m_sprite->animation_done()) {
        if (sw.bistable) {
          switch_run_script(self, sw.off_script);
        }
        self.m_sprite->set_action("off");
        sw.state = Switch::State::OFF;
      }
      break;
  }
}

void switch_trigger(ArchetypeObject& self, Player& /*player*/, TriggerEvent event)
{
  if (event != TriggerEvent::ACTIVATE) return;

  Switch& sw = ecs::get<Switch>(self.get_entity());
  switch (sw.state) {
    case Switch::State::OFF:
      self.m_sprite->set_action("turnon", 1);
      SoundManager::current()->play(SWITCH_SOUND, self.get_pos());
      sw.state = Switch::State::TURN_ON;
      break;
    case Switch::State::ON:
      if (sw.bistable) {
        self.m_sprite->set_action("turnoff", 1);
        SoundManager::current()->play(SWITCH_SOUND, self.get_pos());
        sw.state = Switch::State::TURN_OFF;
      }
      break;
    default:
      break;
  }
}

// Climbable ----------------------------------------------------------

float const GRACE_DX = 8; // how far off may the player's bounding-box be x-wise
float const GRACE_DY = 8; // how far off may the player's bounding-box be y-wise
float const ACTIVATE_TRY_FOR = 1; // how long to try correcting mis-alignment of player and climbable before giving up
float const POSITION_FIX_AX = 30; // x-wise acceleration applied to player when trying to align player and Climbable
float const POSITION_FIX_AY = 50; // y-wise acceleration applied to player when trying to align player and Climbable

/** whether the player is within bounds of the climbable */
bool may_climb(ArchetypeObject const& self, Player& player)
{
  Rectf const& area = self.get_bbox();
  Rectf const& bbox = player.get_bbox();
  if (bbox.get_left() < area.get_left() - GRACE_DX) return false;
  if (bbox.get_right() > area.get_right() + GRACE_DX) return false;
  if (bbox.get_top() < area.get_top() - GRACE_DY) return false;
  if (bbox.get_bottom() > area.get_bottom() + GRACE_DY) return false;
  return true;
}

void climbable_destroy(ArchetypeObject& self)
{
  Climbable& climbable = ecs::get<Climbable>(self.get_entity());
  for (entt::entity entity : climbable.climbed_by) {
    if (Player* player = player_of(entity)) {
      player->stop_climbing();
    }
  }
  climbable.climbed_by.clear();
  climbable.trying_to_climb.clear();
}

void climbable_update(ArchetypeObject& self, float /*dt_sec*/)
{
  Climbable& climbable = ecs::get<Climbable>(self.get_entity());

  auto it = climbable.climbed_by.begin();
  while (it != climbable.climbed_by.end())
  {
    Player* player = player_of(*it);
    if (!player) {
      it = climbable.climbed_by.erase(it);
      continue;
    }
    if (!may_climb(self, *player))
    {
      player->stop_climbing();
      it = climbable.climbed_by.erase(it);
      continue;
    }
    ++it;
  }

  Rectf const& area = self.m_col.m_bbox;
  auto it2 = climbable.trying_to_climb.begin();
  while (it2 != climbable.trying_to_climb.end())
  {
    Player* player = player_of(it2->player);
    if (!player) {
      it2 = climbable.trying_to_climb.erase(it2);
      continue;
    }
    if (it2->timer.started())
    {
      // the "-20" to y velocity prevents Tux from walking in place on the ground for horizonal adjustments
      Rectf const& bbox = player->get_bbox();
      if (bbox.get_left() < area.get_left() - GRACE_DX) player->add_velocity(Vector(POSITION_FIX_AX,-20));
      if (bbox.get_right() > area.get_right() + GRACE_DX) player->add_velocity(Vector(-POSITION_FIX_AX,-20));
      if (bbox.get_top() < area.get_top() - GRACE_DY) player->add_velocity(Vector(0,POSITION_FIX_AY));
      if (bbox.get_bottom() > area.get_bottom() + GRACE_DY) player->add_velocity(Vector(0,-POSITION_FIX_AY));
    }
    if (may_climb(self, *player))
    {
      climbable.climbed_by.push_back(it2->player);
      player->start_climbing(self);
      it2 = climbable.trying_to_climb.erase(it2);
      continue;
    }
    ++it2;
  }
}

void climbable_draw(ArchetypeObject& self, DrawingContext& context)
{
  Climbable const& climbable = ecs::get<Climbable>(self.get_entity());
  if (!climbable.climbed_by.empty() && !climbable.message.empty()) {
    context.push_transform();
    context.set_translation(Vector(0, 0));
    context.transform().scale = 1.f;
    Vector pos = Vector(0, static_cast<float>(SCREEN_HEIGHT) / 2.0f - Resources::normal_font->get_height() / 2.0f);
    context.color().draw_center_text(Resources::normal_font, _(climbable.message), pos, LAYER_HUD,
                                     ColorScheme::Text::message_color);
    context.pop_transform();
  }
  draw_debug_area(self, context, Color(1.0f, 1.0f, 0.0f, 0.6f));
}

void climbable_trigger(ArchetypeObject& self, Player& player, TriggerEvent event)
{
  Climbable& climbable = ecs::get<Climbable>(self.get_entity());
  entt::entity const entity = player.get_entity();

  if (event == TriggerEvent::ACTIVATE && player.get_grabbed_object() == nullptr) {
    auto it = std::find_if(climbable.trying_to_climb.begin(), climbable.trying_to_climb.end(),
                           [entity](Climbable::Attempt const& attempt) {
                             return attempt.player == entity;
                           });
    if (it == climbable.trying_to_climb.end()) {
      climbable.trying_to_climb.push_back(Climbable::Attempt{entity, Timer()});
      it = climbable.trying_to_climb.end() - 1;
    }
    if (!may_climb(self, player))
      it->timer.start(ACTIVATE_TRY_FOR);
  }

  if (event == TriggerEvent::LOSETOUCH) {
    player.stop_climbing();
    std::erase(climbable.climbed_by, entity);
    std::erase_if(climbable.trying_to_climb, [entity](Climbable::Attempt const& attempt) {
      return attempt.player == entity;
    });
  }
}

// ScriptTrigger ------------------------------------------------------

void script_trigger_construct(ArchetypeObject& self)
{
  if (ecs::get<ScriptTrigger>(self.get_entity()).script.empty()) {
    log_warning("No script set in script trigger");
  }
}

void script_trigger_trigger(ArchetypeObject& self, Player& /*player*/, TriggerEvent event)
{
  ScriptTrigger& trigger = ecs::get<ScriptTrigger>(self.get_entity());
  if (event != (trigger.button ? TriggerEvent::ACTIVATE : TriggerEvent::TOUCH))
    return;

  if (trigger.oneshot && trigger.runcount >= 1)
    return;

  Sector::get().run_script(trigger.script, "ScriptTrigger");
  ecs::get<ScriptTrigger>(self.get_entity()).runcount += 1;
}

void script_trigger_draw(ArchetypeObject& self, DrawingContext& context)
{
  draw_debug_area(self, context, Color(1.0f, 0.0f, 1.0f, 0.6f));
}

// SecretArea ---------------------------------------------------------

float const MESSAGE_TIME = 3.5f;

void secret_area_construct(ArchetypeObject& self)
{
  SecretArea& area = ecs::get<SecretArea>(self.get_entity());
  if (area.message.empty()) {
    area.message = _("You found a secret area!");
  }
}

void secret_area_draw(ArchetypeObject& self, DrawingContext& context)
{
  SecretArea& area = ecs::get<SecretArea>(self.get_entity());
  if (area.message_timer.started()) {
    context.push_transform();
    context.set_translation(Vector(0, 0));
    context.transform().scale = 1.f;
    Vector pos = Vector(static_cast<float>(context.get_width()) / 2.0f,
                        static_cast<float>(context.get_height()) / 2.0f - Resources::normal_font->get_height() / 2.0f);
    context.color().draw_text(Resources::normal_font, area.message, pos, FontAlignment::ALIGN_CENTER, LAYER_HUD,
                              ColorScheme::Text::message_color);
    context.pop_transform();
  }
  if (area.message_timer.check()) {
    self.remove_me();
  }
}

void secret_area_trigger(ArchetypeObject& self, Player& /*player*/, TriggerEvent event)
{
  SecretArea& area = ecs::get<SecretArea>(self.get_entity());
  if (event != TriggerEvent::TOUCH || area.message_displayed)
    return;

  area.message_timer.start(MESSAGE_TIME);
  area.message_displayed = true;
  Sector::get().get_level().m_stats.increment_secrets();
  SoundManager::current()->play("sounds/welldone.ogg");

  if (!area.fade_tilemap.empty()) {
    // fade away tilemaps
    for (auto& tm : Sector::get().get_objects_by_type<TileMap>()) {
      if (tm.get_name() == area.fade_tilemap) {
        tm.fade(0.0, 1.0);
      }
    }
  }

  if (!area.script.empty()) {
    Sector::get().run_script(area.script, "SecretAreaScript");
  }
}

// SequenceTrigger ----------------------------------------------------

void sequence_trigger_trigger(ArchetypeObject& self, Player& player, TriggerEvent event)
{
  if (event != TriggerEvent::TOUCH)
    return;

  SequenceTrigger const& trigger = ecs::get<SequenceTrigger>(self.get_entity());
  TilemapFadeType fade = trigger.fade;
  auto data = SequenceData(trigger.new_spawnpoint, trigger.fade_tilemap, fade);
  player.trigger_sequence(trigger.sequence, &data);
}

void sequence_trigger_draw(ArchetypeObject& self, DrawingContext& context)
{
  draw_debug_area(self, context, Color(1.0f, 0.0f, 0.0f, 0.6f));
}

// Wind ---------------------------------------------------------------

void wind_update(ArchetypeObject& self, Wind& wind, float dt_sec)
{
  wind.dt_sec = dt_sec;

  if (!wind.blowing) return;

  Rectf const& bbox = self.m_col.m_bbox;
  if (bbox.get_width() <= 16 || bbox.get_height() <= 16) return;

  Vector ppos = Vector(graphicsRandom.randf(bbox.get_left()+8, bbox.get_right()-8),
                       graphicsRandom.randf(bbox.get_top()+8, bbox.get_bottom()-8));
  Vector pspeed = Vector(graphicsRandom.randf(wind.speed.x-20, wind.speed.x+20),
                         graphicsRandom.randf(wind.speed.y-20, wind.speed.y+20));

  // TODO: Rotate sprite rather than just use 2 different actions
  // Approx. 1 particle per tile
  if (graphicsRandom.randf(0.f, 100.f) < (bbox.get_width() / 32.f) * (bbox.get_height() / 32.f))
  {
    // emit a particle
    if (wind.fancy_wind)
    {
      Sector::get().add<SpriteParticle>("images/particles/wind.sprite",
                                        (std::abs(wind.speed.x) > std::abs(wind.speed.y)) ? "default" : "flip",
                                        ppos, ANCHOR_MIDDLE, pspeed, Vector(0, 0), LAYER_BACKGROUNDTILES + 1);
    }
    else
    {
      Sector::get().add<Particles>(ppos, 44, 46, pspeed, Vector(0, 0), 1, Color(.4f, .4f, .4f), 3, .1f,
                                   LAYER_BACKGROUNDTILES + 1);
    }
  }
}

HitResponse wind_collision(ArchetypeObject& self, GameObject& other, CollisionHit const& /*hit*/)
{
  Wind const& wind = ecs::get<Wind>(self.get_entity());
  if (!wind.blowing) return ABORT_MOVE;

  Vector const& speed = wind.speed;
  float const acceleration = wind.acceleration;
  float const dt_sec = wind.dt_sec;

  auto player = dynamic_cast<Player*>(&other);
  if (player && wind.affects_player)
  {
    player->override_velocity();
    if (!player->on_ground())
    {
      player->add_velocity(speed * acceleration * dt_sec, speed);
    }
    else
    {
      if (player->get_controller().hold(Control::RIGHT) || player->get_controller().hold(Control::LEFT))
      {
        player->add_velocity(Vector(speed.x, 0) * acceleration * dt_sec, speed);
      }
      else
      {
        //When on ground, get blown slightly differently, but the max speed is less than it would be otherwise seen as we take "friction" into account
        player->add_velocity((Vector(speed.x, 0) * 0.1f) * (acceleration+1), (Vector(speed.x, speed.y) * 0.5f));
      }
    }
  }

  auto badguy = dynamic_cast<BadGuy*>(&other);
  if (badguy && wind.affects_badguys && badguy->can_be_affected_by_wind())
  {
    badguy->add_wind_velocity(speed * acceleration * dt_sec, speed);
  }

  auto object = dynamic_cast<ArchetypeObject*>(&other);
  if (object && ecs::try_get<Rock>(object->get_entity()) && wind.affects_objects)
  {
    rock::add_wind_velocity(*object, speed * acceleration * dt_sec, speed);
  }

  return ABORT_MOVE;
}

void wind_expose(ArchetypeObject& self, HSQUIRRELVM vm, SQInteger table_idx)
{
  if (self.get_name().empty())
    return;
  expose_object(vm, table_idx, std::make_unique<scripting::Wind>(self.get_uid()), self.get_name());
}

void wind_unexpose(ArchetypeObject& self, HSQUIRRELVM vm, SQInteger table_idx)
{
  if (self.get_name().empty())
    return;
  unexpose_object(vm, table_idx, self.get_name());
}

} // namespace

namespace trigger {

HitResponse collision(ArchetypeObject& self, GameObject& other)
{
  auto player = dynamic_cast<Player*>(&other);
  if (player) {
    Trigger& trigger = ecs::get<Trigger>(self.get_entity());
    entt::entity const entity = player->get_entity();
    trigger.hit.push_back(entity);
    if (std::find(trigger.touching.begin(), trigger.touching.end(), entity) == trigger.touching.end()) {
      trigger.touching.push_back(entity);
      self.trigger_event(*player, TriggerEvent::TOUCH);
    }
  }

  return ABORT_MOVE;
}

void activate(GameObject& object, Player& player)
{
  // only ArchetypeObjects carry a Trigger
  if (ecs::try_get<Trigger>(object.get_entity())) {
    static_cast<ArchetypeObject&>(object).trigger_event(player, TriggerEvent::ACTIVATE);
  }
}

} // namespace trigger

namespace area_systems {

void update_doors(GameObjectManager const& manager, float /*dt_sec*/)
{
  ecs::each<Door>(manager, [](GameObject& object, Door& door) {
    door_update(static_cast<ArchetypeObject&>(object), door);
  });
}

void update_switches(GameObjectManager const& manager, float /*dt_sec*/)
{
  ecs::each<Switch>(manager, [](GameObject& object, Switch& sw) {
    switch_update(static_cast<ArchetypeObject&>(object), sw);
  });
}

void update_winds(GameObjectManager const& manager, float dt_sec)
{
  ecs::each<Wind>(manager, [dt_sec](GameObject& object, Wind& wind) {
    wind_update(static_cast<ArchetypeObject&>(object), wind, dt_sec);
  });
}

} // namespace area_systems

namespace wind {

void start(ArchetypeObject& self)
{
  ecs::get<Wind>(self.get_entity()).blowing = true;
}

void stop(ArchetypeObject& self)
{
  ecs::get<Wind>(self.get_entity()).blowing = false;
}

} // namespace wind

template<>
ObjectBehavior const& object_behavior_of<Trigger>()
{
  static ObjectBehavior const behavior = {
    .update = &trigger_update,
    .collision = &trigger_collision,
  };
  return behavior;
}

template<>
ObjectBehavior const& object_behavior_of<Door>()
{
  static ObjectBehavior const behavior = {
    .construct = &door_construct,
    .collision = &door_collision,
    .trigger = &door_trigger,
  };
  return behavior;
}

template<>
ObjectBehavior const& object_behavior_of<Switch>()
{
  static ObjectBehavior const behavior = {
    .construct = &switch_construct,
    .trigger = &switch_trigger,
  };
  return behavior;
}

template<>
ObjectBehavior const& object_behavior_of<Climbable>()
{
  static ObjectBehavior const behavior = {
    .destroy = &climbable_destroy,
    .update = &climbable_update,
    .draw = &climbable_draw,
    .trigger = &climbable_trigger,
  };
  return behavior;
}

template<>
ObjectBehavior const& object_behavior_of<ScriptTrigger>()
{
  static ObjectBehavior const behavior = {
    .construct = &script_trigger_construct,
    .draw = &script_trigger_draw,
    .trigger = &script_trigger_trigger,
  };
  return behavior;
}

template<>
ObjectBehavior const& object_behavior_of<SecretArea>()
{
  static ObjectBehavior const behavior = {
    .construct = &secret_area_construct,
    .draw = &secret_area_draw,
    .trigger = &secret_area_trigger,
  };
  return behavior;
}

template<>
ObjectBehavior const& object_behavior_of<SequenceTrigger>()
{
  static ObjectBehavior const behavior = {
    .draw = &sequence_trigger_draw,
    .trigger = &sequence_trigger_trigger,
  };
  return behavior;
}

template<>
ObjectBehavior const& object_behavior_of<Wind>()
{
  static ObjectBehavior const behavior = {
    .expose = &wind_expose,
    .unexpose = &wind_unexpose,
    .collision = &wind_collision,
  };
  return behavior;
}

/* EOF */
