/*
 * Seven Kingdoms: Ambition
 *
 * Copyright 2025 Tim Sviridov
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
 * Header file for _7kaaAmbitionInterface::Polity.
 */

#pragma once

class Nation;
class NationBase;
class UnitCaravan;


namespace _7kaaAmbitionInterface::Polity {

/** A new caravan has been hired. */
void caravanHired(
  const UnitCaravan* _7kaaCaravan
);

/** The player has changed the route of a caravan. */
void caravanRouteChanged(
  const UnitCaravan* _7kaaCaravan
);

/**
 * A caravan has unloaded and loaded at a stop.
 *
 * @param traded Whether this changed what it carries.
 */
void caravanVisitedStop(
  const UnitCaravan* _7kaaCaravan,
  const bool traded
);

void checkCaravanForReplacement(
  UnitCaravan* _7kaaCaravan
);

void dissolve(
  const NationBase* _7kaaNation
);

void processIdleCaravan(
  UnitCaravan* _7kaaCaravan
);

void setResearchTarget(
  const Nation* _7kaaNation,
  const int technologyId
);

} // namespace _7kaaAmbitionInterface::Polity

#ifndef _AMBITION_IMPLEMENTATION
/** Allow 7kaa to call using Ambition::*. */
namespace Ambition = _7kaaAmbitionInterface;
#endif
