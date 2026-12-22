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
 * Header file for _7kaaAmbitionInterface::Tooltip.
 *
 * Attaches tooltips to the 7kaa interface.  Each function takes the area of
 * the screen, in the same x1, y1, x2, y2 form as Mouse::in_area(), and must be
 * called every frame from the code that draws that area.
 */

#pragma once

class Firm;
class Nation;
class Spy;
class Town;
class Unit;
struct Worker;


namespace _7kaaAmbitionInterface::Tooltip {

/** Call at the start of drawing each frame, before anything attaches. */
void beginFrame(
);

/** Whether an Ambition tooltip is attached under the mouse cursor this frame. */
bool hasAttached(
);

void cash(
  const int x1,
  const int y1,
  const int x2,
  const int y2,
  Nation* _7kaaNation
);

void food(
  const int x1,
  const int y1,
  const int x2,
  const int y2,
  Nation* _7kaaNation
);

void spyLoyalty(
  const int x1,
  const int y1,
  const int x2,
  const int y2,
  const Spy* _7kaaSpy
);

/**
 * @param _7kaaRaceId The race of the Town's residents to explain.
 */
void townLoyalty(
  const int x1,
  const int y1,
  const int x2,
  const int y2,
  Town* _7kaaTown,
  const int _7kaaRaceId
);

/**
 * For the resistance of an independent Town's residents towards the player.
 *
 * @param _7kaaRaceId The race of the Town's residents to explain.
 */
void townResistance(
  const int x1,
  const int y1,
  const int x2,
  const int y2,
  Town* _7kaaTown,
  const int _7kaaRaceId
);

/** For a General or Soldier, such as a mobile one or the overseer of a Fort. */
void unitLoyalty(
  const int x1,
  const int y1,
  const int x2,
  const int y2,
  ::Unit* _7kaaUnit
);

/** For a worker in a building, whether living there or in a Town. */
void workerLoyalty(
  const int x1,
  const int y1,
  const int x2,
  const int y2,
  Firm* _7kaaFirm,
  const Worker* _7kaaWorker
);

} // namespace _7kaaAmbitionInterface::Tooltip

#ifndef _AMBITION_IMPLEMENTATION
/** Allow 7kaa to call using Ambition::*. */
namespace Ambition = _7kaaAmbitionInterface;
#endif
