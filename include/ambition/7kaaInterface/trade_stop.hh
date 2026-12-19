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
 * The stops and cargo of Caravans and trade ships in the info pane, for 7kaa.
 */

#pragma once

class UnitCaravan;
class UnitMarine;


namespace _7kaaAmbitionInterface::TradeStops {

/** Draw the stops and the cargo of a Caravan, for UnitCaravan::disp_info(). */
void drawCaravanPanel(
  UnitCaravan* _7kaaCaravan,
  const int refreshFlag
);

/**
 * Detect clicks on the stops of a Caravan, for UnitCaravan::detect_info().
 * Returns whether a click was handled.
 */
bool detectCaravanPanel(
  UnitCaravan* _7kaaCaravan
);

/**
 * Draw the stops and the cargo of a trade ship from top down, for the goods
 * menu of UnitMarine::disp_info().
 */
void drawShipPanel(
  UnitMarine* _7kaaShip,
  const int top,
  const int refreshFlag
);

/**
 * Detect clicks on the stops of a trade ship, for the goods menu of
 * UnitMarine::detect_info(). Returns whether a click was handled.
 */
bool detectShipPanel(
  UnitMarine* _7kaaShip
);

} // namespace _7kaaAmbitionInterface::TradeStops

#ifndef _AMBITION_IMPLEMENTATION
/** Allow 7kaa to call using Ambition::*. */
namespace Ambition = _7kaaAmbitionInterface;
#endif
