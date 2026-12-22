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
 * Header file for Ambition::Trade: the list of Caravans or ships in the Trade
 * report in 1080p.
 */

#pragma once

class Unit;


namespace Ambition::Trade {

void printReportHeadings(
  const bool ofShips,
  const int top
);

/** @param _7kaaTrader A Caravan, or a ship that carries goods. */
void printReportRow(
  ::Unit* _7kaaTrader,
  const bool idle,
  const int top
);

/** Beside the totals of all Caravans and of the idle ones. */
void printReportEmptyCaravanTotal(
  const int top
);

} // namespace Ambition::Trade
