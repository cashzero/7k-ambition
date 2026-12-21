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
 * Implementation file for the caravans that have nothing to trade on their
 * route, in Ambition::Trade.
 */

#include "Ambition_trade_route.hh"

#include <algorithm>

#define _AMBITION_IMPLEMENTATION
#include "pragma_silence_7kaa_warnings.hh"
#include "OFIRMA.h"
#include "ONATIONA.h"
#include "OPOWER.h"
#include "OU_CARA.h"
#include "OWORLD.h"
#pragma GCC diagnostic pop

#include "Ambition_polity.hh"


namespace Ambition::Trade {

namespace {

bool isPlayers(
  const UnitCaravan* caravan
) {
  return nation_array.player_recno
    && caravan->nation_recno == nation_array.player_recno;
}

} // namespace


void caravanVisitedStop(
  const UnitCaravan* _7kaaCaravan,
  const bool traded
) {
  if (!isPlayers(_7kaaCaravan)) {
    return;
  }

  Polity::getBy7kaaRecordNumber(_7kaaCaravan->nation_recno)
    ->caravanVisitedStop(_7kaaCaravan->sprite_recno, traded);
}

void caravanRouteChanged(
  const UnitCaravan* _7kaaCaravan
) {
  if (!isPlayers(_7kaaCaravan)) {
    return;
  }

  Polity::getBy7kaaRecordNumber(_7kaaCaravan->nation_recno)
    ->caravanRouteChanged(_7kaaCaravan->sprite_recno);
}

int emptyCaravanCount(
) {
  if (!nation_array.player_recno) {
    return 0;
  }
  return static_cast<int>(
    Polity::getBy7kaaRecordNumber(nation_array.player_recno)
      ->emptyCaravans().size()
  );
}

void selectNextEmptyCaravan(
) {
  if (!nation_array.player_recno) {
    return;
  }
  const auto caravans
    = Polity::getBy7kaaRecordNumber(nation_array.player_recno)->emptyCaravans();
  if (caravans.empty()) {
    return;
  }

  const auto next
    = std::ranges::upper_bound(caravans, unit_array.selected_recno);
  const auto recordNumber = next == caravans.end() ? caravans.front() : *next;
  const auto caravan = static_cast<UnitCaravan*>(unit_array[recordNumber]);

  power.reset_selection();
  caravan->selected_flag = 1;
  unit_array.selected_recno = recordNumber;
  unit_array.selected_count = 1;

  if (caravan->is_visible()) {
    world.go_loc(caravan->cur_x_loc(), caravan->cur_y_loc());
  } else if (!firm_array.is_deleted(caravan->action_para)) {
    /* It is inside the firm of its stop. */
    const auto firm = firm_array[caravan->action_para];
    world.go_loc(firm->center_x, firm->center_y);
  }
}

} // namespace Ambition::Trade
