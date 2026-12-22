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
 * Header file for setting the best route of a caravan, and for the caravans
 * that have nothing to trade, in Ambition::Trade.
 *
 * The route is set once, when the player presses the button, with the same
 * orders as when setting the stops by hand. So it works in multiplayer games
 * and replays without the other computers needing to know about it.
 */

#pragma once

#include <vector>

class UnitCaravan;


namespace Ambition::Trade {

/** Forget what is noted about an earlier caravan with this record number. */
void caravanHired(
  const UnitCaravan* _7kaaCaravan
);

/** Note whether a caravan left a stop with other goods than it came with. */
void caravanVisitedStop(
  const UnitCaravan* _7kaaCaravan,
  const bool traded
);

/** Start counting anew how often a caravan has not traded. */
void caravanRouteChanged(
  const UnitCaravan* _7kaaCaravan
);

void drawBestRouteButton(
  UnitCaravan* _7kaaCaravan,
  const int refreshFlag
);

bool detectBestRouteButton(
  UnitCaravan* _7kaaCaravan
);

/** Whether it is the player's, and has been travelling without trading. */
bool isCaravanEmpty(
  const UnitCaravan* _7kaaCaravan
);

/** How many of the player's caravans have been travelling without trading. */
int emptyCaravanCount(
);

/** Select the next of these caravans, starting from the selected one. */
void selectNextEmptyCaravan(
);

} // namespace Ambition::Trade
