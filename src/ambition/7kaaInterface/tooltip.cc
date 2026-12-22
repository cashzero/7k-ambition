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
 * Implementation file for _7kaaAmbitionInterface::Tooltip.
 */

#define _AMBITION_IMPLEMENTATION
#include "tooltip.hh"

#include "pragma_silence_7kaa_warnings.hh"
#include "OFIRM.h"
#include "ONATION.h"
#pragma GCC diagnostic pop

#include "Ambition_config.hh"
#include "Ambition_loyalty.hh"
#include "Ambition_tooltip.hh"
#include "Ambition_vga.hh"


namespace _7kaaAmbitionInterface::Tooltip {

namespace {

Ambition::UserInterface::Rectangle area(
  const int x1,
  const int y1,
  const int x2,
  const int y2
) {
  return {
    .start = { .left = x1, .top = y1 },
    .end = { .left = x2, .top = y2 },
  };
}

} // namespace


void beginFrame(
) {
  Ambition::UserInterface::Tooltip::beginFrame();
}

bool hasAttached(
) {
  return Ambition::UserInterface::Tooltip::hasAttached();
}

void cash(
  const int x1,
  const int y1,
  const int x2,
  const int y2,
  Nation* _7kaaNation
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  Ambition::UserInterface::Tooltip::attach(
    area(x1, y1, x2, y2),
    [_7kaaNation]() { return Ambition::cashTooltip(_7kaaNation); }
  );
}

void food(
  const int x1,
  const int y1,
  const int x2,
  const int y2,
  Nation* _7kaaNation
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  Ambition::UserInterface::Tooltip::attach(
    area(x1, y1, x2, y2),
    [_7kaaNation]() { return Ambition::foodTooltip(_7kaaNation); }
  );
}

void spyLoyalty(
  const int x1,
  const int y1,
  const int x2,
  const int y2,
  const Spy* _7kaaSpy
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  Ambition::UserInterface::Tooltip::attach(
    area(x1, y1, x2, y2),
    [_7kaaSpy]() { return Ambition::Loyalty::spyTooltip(_7kaaSpy); }
  );
}

void townLoyalty(
  const int x1,
  const int y1,
  const int x2,
  const int y2,
  Town* _7kaaTown,
  const int _7kaaRaceId
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  Ambition::UserInterface::Tooltip::attach(
    area(x1, y1, x2, y2),
    [_7kaaTown, _7kaaRaceId]() {
      return Ambition::Loyalty::townRaceTooltip(_7kaaTown, _7kaaRaceId);
    }
  );
}

void townResistance(
  const int x1,
  const int y1,
  const int x2,
  const int y2,
  Town* _7kaaTown,
  const int _7kaaRaceId
) {
  if (!Ambition::config.enhancementsAvailable() || !nation_array.player_recno) {
    return;
  }

  const auto _7kaaNationRecordNumber = nation_array.player_recno;
  Ambition::UserInterface::Tooltip::attach(
    area(x1, y1, x2, y2),
    [_7kaaTown, _7kaaRaceId, _7kaaNationRecordNumber]() {
      return Ambition::Loyalty::townRaceResistanceTooltip(
        _7kaaTown,
        _7kaaRaceId,
        _7kaaNationRecordNumber
      );
    }
  );
}

void unitLoyalty(
  const int x1,
  const int y1,
  const int x2,
  const int y2,
  ::Unit* _7kaaUnit
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  Ambition::UserInterface::Tooltip::attach(
    area(x1, y1, x2, y2),
    [_7kaaUnit]() { return Ambition::Loyalty::unitTooltip(_7kaaUnit); }
  );
}

void workerLoyalty(
  const int x1,
  const int y1,
  const int x2,
  const int y2,
  Firm* _7kaaFirm,
  const Worker* _7kaaWorker
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  Ambition::UserInterface::Tooltip::attach(
    area(x1, y1, x2, y2),
    [_7kaaFirm, _7kaaWorker]() {
      return _7kaaWorker->town_recno
        ? Ambition::Loyalty::townWorkerTooltip(_7kaaWorker)
        : Ambition::Loyalty::campWorkerTooltip(_7kaaFirm, _7kaaWorker);
    }
  );
}

} // namespace _7kaaAmbitionInterface::Tooltip
