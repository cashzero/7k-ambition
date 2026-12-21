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
 * Implementation file for Ambition::WalkingDistance.
 */

#include "Ambition_walking_distance.hh"

#include <algorithm>
#include <limits>
#include <map>
#include <tuple>
#include <vector>

#define _AMBITION_IMPLEMENTATION
#include "pragma_silence_7kaa_warnings.hh"
#include "ConfigAdv.h"
#include "OFIRM.h"
#include "OINFO.h"
#include "ONATIONA.h"
#include "OWORLD.h"
#pragma GCC diagnostic pop


namespace Ambition::WalkingDistance {

namespace {

constexpr auto DAYS_TO_KEEP = 10;
constexpr auto UNREACHED = -1;

/** The steps to each location of the map from beside one firm. */
using Steps = std::vector<int>;

/** The position of a firm, the nation, and whether territory is avoided. */
using Key = std::tuple<int, int, int, bool>;

struct {
  int date {0};
  std::map<Key, Steps> steps;
} known;

int indexOf(
  const int x,
  const int y
) {
  return y * MAX_WORLD_X_LOC + x;
}

/** Whether units of a nation can pass here when they avoid territory. */
bool isPassable(
  Location* location,
  const int nationRecordNumber
) {
  const auto power = location->power_nation_recno;
  return !power
    || nation_array[nationRecordNumber]->get_relation_passable(power);
}

/** Call visit(x, y) for each location of the map around a firm. */
template<typename Visit>
void forEachBeside(
  const Firm* firm,
  const Visit& visit
) {
  const auto top = std::max(firm->loc_y1 - 1, 0);
  const auto bottom = std::min(firm->loc_y2 + 1, MAX_WORLD_Y_LOC - 1);
  const auto left = std::max(firm->loc_x1 - 1, 0);
  const auto right = std::min(firm->loc_x2 + 1, MAX_WORLD_X_LOC - 1);
  for (auto y = top; y <= bottom; y++) {
    for (auto x = left; x <= right; x++) {
      if (x < firm->loc_x1
        || x > firm->loc_x2
        || y < firm->loc_y1
        || y > firm->loc_y2
      ) {
        visit(x, y);
      }
    }
  }
}

Steps stepsFrom(
  const Firm* firm,
  const int nationRecordNumber,
  const bool avoidsTerritory
) {
  Steps steps(MAX_WORLD_X_LOC * MAX_WORLD_Y_LOC, UNREACHED);
  std::vector<std::pair<int, int>> reached;
  reached.reserve(steps.size());

  const auto reach = [&](
    const int x,
    const int y,
    const int count
  ) {
    auto& known = steps[indexOf(x, y)];
    if (known != UNREACHED) {
      return;
    }
    const auto location = world.get_loc(x, y);
    if (!location->walkable()
      || (avoidsTerritory && !isPassable(location, nationRecordNumber))
    ) {
      return;
    }
    known = count;
    reached.emplace_back(x, y);
  };

  forEachBeside(firm, [&](const int x, const int y) {
    reach(x, y, 0);
  });
  for (auto i = 0u; i < reached.size(); i++) {
    const auto [fromX, fromY] = reached[i];
    const auto count = steps[indexOf(fromX, fromY)] + 1;
    for (auto y = std::max(fromY - 1, 0);
      y <= std::min(fromY + 1, MAX_WORLD_Y_LOC - 1);
      y++
    ) {
      for (auto x = std::max(fromX - 1, 0);
        x <= std::min(fromX + 1, MAX_WORLD_X_LOC - 1);
        x++
      ) {
        reach(x, y, count);
      }
    }
  }
  return steps;
}

double stepsBetween(
  const Firm* a,
  const Firm* b,
  const int nationRecordNumber,
  const bool avoidsTerritory
) {
  const Key key {a->loc_x1, a->loc_y1, nationRecordNumber, avoidsTerritory};
  auto found = known.steps.find(key);
  if (found == known.steps.end()) {
    found = known.steps.emplace(
      key,
      stepsFrom(a, nationRecordNumber, avoidsTerritory)
    ).first;
  }

  auto least = std::numeric_limits<double>::infinity();
  forEachBeside(b, [&](const int x, const int y) {
    const auto steps = found->second[indexOf(x, y)];
    if (steps != UNREACHED) {
      least = std::min(least, static_cast<double>(steps));
    }
  });
  return least;
}

} // namespace


double between(
  const Firm* a,
  const Firm* b,
  const int nationRecordNumber
) {
  const auto age = info.game_date - known.date;
  if (age < 0 || age >= DAYS_TO_KEEP) {
    forget();
    known.date = info.game_date;
  }

  /* The way back is as far, so do not look for it again. */
  if (b->firm_recno < a->firm_recno) {
    std::swap(a, b);
  }

  /* As in Unit::select_search_sub_mode(): units avoid the territory of nations
   * that are not friendly, unless they start or end there. */
  const auto avoidsTerritory = config_adv.unit_allow_path_power_mode
    && isPassable(world.get_loc(a->loc_x1, a->loc_y1), nationRecordNumber)
    && isPassable(world.get_loc(b->loc_x1, b->loc_y1), nationRecordNumber);
  if (avoidsTerritory) {
    const auto steps = stepsBetween(a, b, nationRecordNumber, true);
    if (steps < std::numeric_limits<double>::infinity()) {
      return steps;
    }
  }

  /* A caravan that finds no way around goes through. */
  return stepsBetween(a, b, nationRecordNumber, false);
}

void forget(
) {
  known.steps.clear();
}

} // namespace Ambition::WalkingDistance
