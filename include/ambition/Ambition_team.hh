/*
 * Seven Kingdoms: Ambition
 *
 * Copyright 2026 cashzero
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */


/**
 * @file
 *
 * Header file for Ambition::Team.
 *
 * A team is a General or King and the Soldiers and war machines that he leads.
 * It is worked out from 7kaa's Unit::leader_unit_recno, so it always matches
 * who gives whom a leadership bonus.
 *
 * Nothing here changes any game state other than what the player has selected,
 * so it is safe to use in multiplayer.
 */

#pragma once

#include <optional>
#include <stdint.h>

class Unit;


namespace Ambition::Team {

/** How to tell a team apart from the others on the map. */
struct Marker {
  /** A 7kaa palette colour. */
  uint8_t colour;
  /** Distinguishes teams once every colour is in use. */
  bool striped;
};


/**
 * The record number of the General or King who leads a Unit, which is the Unit
 * itself if it is one.
 *
 * @return 0 if nobody leads the Unit.
 */
short leaderRecordNumber(
  const ::Unit* _7kaaUnit
);

/**
 * The marker for the team of a Unit, if it is in one that has any members
 * besides its leader.
 *
 * A leader keeps the same marker until the game ends or is loaded.
 */
std::optional<Marker> marker(
  const ::Unit* _7kaaUnit
);

/** Forget which leader has which marker, such as when a game ends. */
void resetMarkers(
);

/**
 * Extend the player's selection to everyone in the teams of the Units that are
 * selected.
 *
 * Units without a leader bring in those that they sortied together with.
 */
void selectWhole(
);

} // namespace Ambition::Team
