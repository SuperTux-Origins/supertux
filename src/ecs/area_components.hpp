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
#ifndef HEADER_SUPERTUX_ECS_AREA_COMPONENTS_HPP
#define HEADER_SUPERTUX_ECS_AREA_COMPONENTS_HPP

#include <string>
#include <vector>

#include <entt/entity/entity.hpp>

#include "math/vector.hpp"
#include "supertux/sequence.hpp"
#include "supertux/timer.hpp"
#include "util/reader_mapping.hpp"

/** Components of areas (sprite-less ArchetypeObjects, see
    MovingSprite) and of the objects players interact with by touching
    them or pressing up. */

/** Sends TOUCH and LOSETOUCH events when players enter and leave the
    object, and ACTIVATE when a player in contact presses up, to the
    trigger handlers of the object's behaviors. Its collision handler
    tracks the contact; behaviors with their own collision handler call
    trigger::collision(). */
struct Trigger
{
  // state, players referenced by entity
  std::vector<entt::entity> hit = {};      /**< players in contact this frame */
  std::vector<entt::entity> touching = {}; /**< players that get a LOSETOUCH when contact ends */
};

inline void read_component(ReaderMapping const& /*mapping*/, Trigger& /*trigger*/)
{
}

/** A door that opens when a player presses up in front of it and
    teleports the player to another sector's spawnpoint (door). */
struct Door
{
  std::string sector;
  std::string spawnpoint;
  std::string script;

  enum class State { CLOSED, OPENING, OPEN, CLOSING };

  // state
  State state = State::CLOSED;
  Timer stay_open_timer = {};
};

inline void read_component(ReaderMapping const& mapping, Door& door)
{
  mapping.read("sector", door.sector);
  mapping.read("spawnpoint", door.spawnpoint);
  mapping.read("script", door.script);
}

/** A switch a player flips by pressing up; runs script when turned on
    and, if off-script is set, stays on until flipped again and then
    runs off-script (switch). */
struct Switch
{
  std::string script;
  std::string off_script;
  bool bistable = false; /**< off-script is set, even if empty */

  enum class State { OFF, TURN_ON, ON, TURN_OFF };

  // state
  State state = State::OFF;
};

inline void read_component(ReaderMapping const& mapping, Switch& sw)
{
  mapping.read("script", sw.script);
  if (mapping.read("off-script", sw.off_script)) {
    sw.bistable = true;
  }
}

/** An area a player climbs after pressing up in it, e.g. a ladder or a
    vine (climbable). Shows message while climbed. */
struct Climbable
{
  std::string message;

  struct Attempt
  {
    entt::entity player;
    Timer timer; /**< runs while the player is pushed into alignment */
  };

  // state
  std::vector<entt::entity> climbed_by = {};
  std::vector<Attempt> trying_to_climb = {};
};

inline void read_component(ReaderMapping const& mapping, Climbable& climbable)
{
  mapping.read("message", climbable.message);
}

/** Runs a script when a player touches the area, or presses up in it
    if button is set (scripttrigger). */
struct ScriptTrigger
{
  std::string script;
  bool button = false;
  bool oneshot = false;

  // state
  int runcount = 0;
};

inline void read_component(ReaderMapping const& mapping, ScriptTrigger& trigger)
{
  mapping.read("script", trigger.script);
  mapping.read("button", trigger.button);
  mapping.read("oneshot", trigger.oneshot);
}

/** Counts as a level secret: the first touch shows message, plays a
    sound, fades out the tilemap fade-tilemap and runs script; the area
    removes itself once the message is gone (secretarea). */
struct SecretArea
{
  std::string message; /**< empty: "You found a secret area!" */
  std::string fade_tilemap;
  std::string script;

  // state
  Timer message_timer = {};
  bool message_displayed = false;
};

inline void read_component(ReaderMapping const& mapping, SecretArea& area)
{
  mapping.read("message", area.message);
  mapping.read("fade-tilemap", area.fade_tilemap);
  mapping.read("script", area.script);
}

/** Starts a sequence (end of level, stop Tux, fireworks) when a player
    touches the area (sequencetrigger). */
struct SequenceTrigger
{
  Sequence sequence = SEQ_ENDSEQUENCE;
  std::string new_spawnpoint;
  std::string fade_tilemap;
  TilemapFadeType fade = FADE_IN;
};

inline void read_component(ReaderMapping const& mapping, SequenceTrigger& trigger)
{
  std::string sequence;
  if (mapping.read("sequence", sequence)) {
    trigger.sequence = string_to_sequence(sequence);
  }
  mapping.read("new_spawnpoint", trigger.new_spawnpoint);
  mapping.read("fade_tilemap", trigger.fade_tilemap);
  int fade;
  if (mapping.read("fade", fade)) {
    trigger.fade = static_cast<TilemapFadeType>(fade);
  }
}

/** Pushes players (and optionally badguys and rocks) in the area
    towards speed, and emits wind particles (wind). Scriptable as a
    Wind. */
struct Wind
{
  bool blowing = true;
  Vector speed = Vector(0.0f, 0.0f);
  float acceleration = 100.0f;
  bool affects_badguys = false;
  bool affects_objects = false;
  bool affects_player = true; /**< false for cinematic wind */
  bool fancy_wind = false;

  // state
  float dt_sec = 0.0f; /**< of the last update, for collisions */
};

inline void read_component(ReaderMapping const& mapping, Wind& wind)
{
  mapping.read("blowing", wind.blowing);
  mapping.read("speed-x", wind.speed.x);
  mapping.read("speed-y", wind.speed.y);
  mapping.read("acceleration", wind.acceleration);
  mapping.read("affects-badguys", wind.affects_badguys);
  mapping.read("affects-objects", wind.affects_objects);
  mapping.read("affects-player", wind.affects_player);
  mapping.read("fancy-wind", wind.fancy_wind);
}

#endif

/* EOF */
