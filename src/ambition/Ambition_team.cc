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
 * Implementation file for Ambition::Team.
 */

#include "Ambition_team.hh"

#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <vector>

#define _AMBITION_IMPLEMENTATION
#include "pragma_silence_7kaa_warnings.hh"
#include "COLOR.h"
#include "OSERES.h"
#include "OUNIT.h"
#pragma GCC diagnostic pop

#include "7kaaInterface/unit.hh"


namespace Ambition::Team {

namespace {

/**
 * Chosen to be easy to tell apart.  Leaves out the cyan that outlines selected
 * Units.
 */
constexpr std::array<uint8_t, 7> COLOURS = {
  VGA_RED,
  VGA_YELLOW,
  VGA_LIGHT_BLUE,
  VGA_GRAY + 15, /* White. */
  0xED, /* Magenta. */
  0xEE, /* Bright green. */
  VGA_ORANGE,
};
/** Every colour, first plain and then striped. */
constexpr int MARKER_COUNT = COLOURS.size() * 2;

/** Marker indexes by the record number of the leader. */
std::map<short, int> markerIndexes;


bool isLeader(
  const ::Unit* _7kaaUnit
) {
  return _7kaaUnit->rank_id != RANK_SOLDIER;
}

bool hasMembersOutside(
  const short leader
) {
  for (auto i = unit_array.size(); i > 0; i--) {
    if (!unit_array.is_deleted(i)
      && unit_array[i]->leader_unit_recno == leader
    ) {
      return true;
    }
  }

  return false;
}

/** The marker index that the fewest of the current teams are using. */
int leastUsedMarkerIndex(
) {
  std::array<int, MARKER_COUNT> uses = {};
  for (auto it = markerIndexes.begin(); it != markerIndexes.end();) {
    if (unit_array.is_deleted(it->first)
      || !isLeader(unit_array[it->first])
    ) {
      it = markerIndexes.erase(it);
      continue;
    }

    /* Prefer sharing with a leader whose team is not on the map. */
    constexpr auto TEAM_ON_MAP_WEIGHT = 1000;
    uses[it->second] += hasMembersOutside(it->first) ? TEAM_ON_MAP_WEIGHT : 1;
    it++;
  }

  return std::min_element(uses.begin(), uses.end()) - uses.begin();
}

bool canSelect(
  ::Unit* _7kaaUnit
) {
  return (
    _7kaaUnit->is_own()
    && _7kaaUnit->is_visible()
    && _7kaaUnit->hit_points > 0
    && _7kaaUnit->cur_action != SPRITE_DIE
    && _7kaaUnit->action_mode != ACTION_DIE
  );
}

} // namespace


short leaderRecordNumber(
  const ::Unit* _7kaaUnit
) {
  if (isLeader(_7kaaUnit)) {
    return _7kaaUnit->sprite_recno;
  }

  const auto leader = _7kaaUnit->leader_unit_recno;
  return leader && !unit_array.is_deleted(leader) ? leader : 0;
}

std::optional<Marker> marker(
  const ::Unit* _7kaaUnit
) {
  const auto leader = leaderRecordNumber(_7kaaUnit);
  if (!leader || (isLeader(_7kaaUnit) && !hasMembersOutside(leader))) {
    return std::nullopt;
  }

  auto found = markerIndexes.find(leader);
  if (found == markerIndexes.end()) {
    found = markerIndexes.emplace(leader, leastUsedMarkerIndex()).first;
  }

  const auto index = found->second;
  return Marker {
    .colour = COLOURS[index % COLOURS.size()],
    .striped = index >= static_cast<int>(COLOURS.size()),
  };
}

void resetMarkers(
) {
  markerIndexes.clear();
}

void selectWhole(
) {
  const auto current = unit_array.selected_recno;
  if (!current
    || unit_array.is_deleted(current)
    || !unit_array[current]->is_own()
  ) {
    return;
  }

  /* As when dragging a box, never select Units of more than one nation, which
   * are otherwise available through cloaked Spies. */
  const auto nation = unit_array[current]->nation_recno;

  std::set<short> leaders;
  std::set<uint32_t> leaderlessTeams;
  for (auto i = unit_array.size(); i > 0; i--) {
    if (unit_array.is_deleted(i) || !unit_array[i]->selected_flag) {
      continue;
    }

    if (const auto leader = leaderRecordNumber(unit_array[i])) {
      leaders.insert(leader);
    } else if (unit_array[i]->team_id) {
      leaderlessTeams.insert(unit_array[i]->team_id);
    }
  }

  std::vector<short> selection;
  for (short i = 1; i <= unit_array.size(); i++) {
    if (unit_array.is_deleted(i)) {
      continue;
    }

    const auto _7kaaUnit = unit_array[i];
    if (_7kaaUnit->nation_recno != nation || !canSelect(_7kaaUnit)) {
      continue;
    }

    const auto leader = leaderRecordNumber(_7kaaUnit);
    if (_7kaaUnit->selected_flag
      || (leader
        ? leaders.contains(leader)
        : leaderlessTeams.contains(_7kaaUnit->team_id))
    ) {
      selection.push_back(i);
    }
  }
  if (selection.empty()) {
    return;
  }

  /* The first one is the one shown in the information pane. */
  std::ranges::stable_sort(
    selection,
    [current](const short a, const short b) {
      const auto rankA = unit_array[a]->rank_id;
      const auto rankB = unit_array[b]->rank_id;
      return rankA != rankB ? rankA > rankB : a == current && b != current;
    }
  );

  _7kaaAmbitionInterface::Unit::selectUnits(selection);

  const auto shown = unit_array[unit_array.selected_recno];
  if (se_res.mark_select_object_time()) {
    se_res.sound(
      shown->cur_x_loc(),
      shown->cur_y_loc(),
      1,
      'S',
      shown->sprite_id,
      "SEL"
    );
  }
}

} // namespace Ambition::Team
