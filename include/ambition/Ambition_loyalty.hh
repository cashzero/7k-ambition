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
 * Header file for Ambition::Loyalty.
 *
 * Explains where loyalty is heading and why, by repeating the 7kaa target
 * loyalty calculations one factor at a time.  These must be kept in step with:
 *
 * - Unit::update_loyalty() and Unit::commander_power() for Generals and
 *   Soldiers outside buildings,
 * - Worker::target_loyalty() for Soldiers in Forts,
 * - Town::update_target_loyalty() for Town residents,
 * - Town::update_target_resistance() and Town::camp_influence() for the
 *   resistance of independent Town residents, and
 * - Spy::update_loyalty() for Spies.
 *
 * Also foresees rebellions, by repeating what Town::next_day() does to loyalty.
 * This must be kept in step with it, Town::update_loyalty(), and
 * Town::think_rebel().
 *
 * Nothing here changes any game state, so it is safe to call from the
 * interface, including in multiplayer.
 */

#pragma once

#include <optional>
#include <string>
#include <vector>

#include "Ambition_tooltip.hh"

class Firm;
class Spy;
class Town;
class Unit;
struct Worker;


namespace Ambition::Loyalty {

/** One thing that raises or lowers a target loyalty. */
struct Factor {
  std::string description;
  int amount;
  /** Whether this is the total being held within its limits. */
  bool limit = false;
};

/** What a loyalty is heading towards, and why. */
struct Breakdown {
  /** Adds up to the target, in the order the game applies them. */
  std::vector<Factor> factors;
  /** Factors that currently have no effect, and why. */
  std::vector<std::string> remarks;
  /** If set, the target does not come from factors, and this says why. */
  std::string fixedReason;
  int target = 0;
};


Breakdown ofCampWorker(
  Firm* _7kaaFirm,
  const Worker* _7kaaWorker
);

Breakdown ofSpy(
  const Spy* _7kaaSpy
);

/**
 * @param returningLeader If set, what the target would be with this General or
 * King back in command of their home Fort, unless it has another commander.
 */
Breakdown ofTownRace(
  Town* _7kaaTown,
  const int _7kaaRaceId,
  ::Unit* returningLeader = nullptr
);

/**
 * The target resistance of an independent Town's residents towards a Kingdom.
 * Lower is better for that Kingdom.
 */
Breakdown ofTownRaceResistance(
  Town* _7kaaTown,
  const int _7kaaRaceId,
  const int _7kaaNationRecordNumber
);

/**
 * The target loyalty of a General or Soldier in the 7kaa sense: one that is
 * not in a Fort as a soldier.  Generals overseeing a building are included.
 */
Breakdown ofUnit(
  ::Unit* _7kaaUnit
);


/** What becomes of the Towns that a General or King has left behind. */
struct Absence {
  enum class Outcome {
    /** The Town will not rebel, however long the leader stays away. */
    Stable,
    /** The Town will rebel unless the leader returns in time. */
    MustReturn,
    /** The Town will rebel even if the leader returns right away. */
    Rebellion,
  };

  struct TownOutcome {
    short _7kaaTownRecordNumber;
    Outcome outcome;
    /**
     * For MustReturn, how many days there are left to be back in the Fort.  For
     * Rebellion, how many days until it happens.  Otherwise 0.
     */
    int days;
  };

  /** The Towns linked to the home Fort, the most urgent first.  Never empty. */
  std::vector<TownOutcome> towns;

  const TownOutcome& mostUrgent(
  ) const {
    return towns.front();
  }
};

/**
 * How long a General or King who is outside can stay away from their home Fort,
 * which is the one that they last left.
 *
 * @return Nothing if there is no such Fort, or if it has no open links to Towns
 * of the same nation.
 */
std::optional<Absence> ofAbsence(
  ::Unit* _7kaaUnit
);

/** What the leader has to do about a Town, in a few words. */
std::string describe(
  const Absence::TownOutcome& town
);

/**
 * In how many days a Town will rebel if nothing changes.
 *
 * @return Nothing if it will not.
 */
std::optional<int> daysUntilRebellion(
  Town* _7kaaTown
);

/** A Town that will rebel if nothing changes. */
struct Rebellion {
  short _7kaaTownRecordNumber;
  /** In how many days it happens. */
  int days;
};

/**
 * The Towns of a nation that will rebel soon if nothing changes, the first to
 * rebel first.
 *
 * @param withinDays How far to look ahead.
 */
std::vector<Rebellion> imminentRebellions(
  const int _7kaaNationRecordNumber,
  const int withinDays
);


UserInterface::Tooltip::Content absenceTooltip(
  ::Unit* _7kaaUnit
);

UserInterface::Tooltip::Content campWorkerTooltip(
  Firm* _7kaaFirm,
  const Worker* _7kaaWorker
);

UserInterface::Tooltip::Content spyTooltip(
  const Spy* _7kaaSpy
);

UserInterface::Tooltip::Content townRaceTooltip(
  Town* _7kaaTown,
  const int _7kaaRaceId
);

/** For the resistance of an independent Town's residents towards a Kingdom. */
UserInterface::Tooltip::Content townRaceResistanceTooltip(
  Town* _7kaaTown,
  const int _7kaaRaceId,
  const int _7kaaNationRecordNumber
);

/**
 * For a worker who lives in a Town, whose loyalty is that of the Town's
 * residents of the same race.
 */
UserInterface::Tooltip::Content townWorkerTooltip(
  const Worker* _7kaaWorker
);

UserInterface::Tooltip::Content unitTooltip(
  ::Unit* _7kaaUnit
);

} // namespace Ambition::Loyalty
