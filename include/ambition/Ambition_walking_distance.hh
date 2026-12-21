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
 * Header file for Ambition::WalkingDistance.
 *
 * How far a land unit has to walk, around water, hills, buildings, and the
 * territory of nations that it avoids. This only looks at the map, unlike the
 * path finding of 7kaa, which limits how much all units search together. So it
 * can be used for the interface of one player in a multiplayer game.
 */

#pragma once

class Firm;


namespace Ambition::WalkingDistance {

/**
 * How many steps it is from beside one firm to beside another, or infinity if
 * there is no way. Diagonal steps count, and take, as much as straight ones.
 *
 * The distances are kept for some days, as the map hardly changes.
 */
double between(
  const Firm* a,
  const Firm* b,
  const int nationRecordNumber
);

/** Look at the map again for the next distance. */
void forget(
);

} // namespace Ambition::WalkingDistance
