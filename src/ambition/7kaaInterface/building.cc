/*
 * Seven Kingdoms: Ambition
 *
 * Copyright 2025–26 Tim Sviridov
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
 * Implementation file for _7kaaAmbitionInterface::Building.
 */

#define _AMBITION_IMPLEMENTATION
#include "7kaaInterface/building.hh"

#include "pragma_silence_7kaa_warnings.hh"
#include "gettext.h"
#include "OF_CAMP.h"
#include "OF_MARK.h"
#include "OF_RESE.h"
#include "OFIRM.h"
#include "OFONT.h"
#include "OMOUSE.h"
#include "ORACERES.h"
#include "OREMOTE.h"
#include "OSERES.h"
#include "OTECHRES.h"
#include "OTOWN.h"
#pragma GCC diagnostic pop

#include "Ambition_building.hh"
#include "Ambition_config.hh"
#include "Ambition_coordinates.hh"
#include "Ambition_polity.hh"
#include "Ambition_unit.hh"
#include "Ambition_user_interface.hh"
#include "Ambition_vga.hh"
#include "format.hh"


namespace _7kaaAmbitionInterface::Building {

void clearRallyPoint(
  const Firm* _7kaaFirm
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  auto building = Ambition::Building::findBy7kaaFirm(_7kaaFirm);
  if (building) {
    building->clearRallyPoint();
  }
}
void clearRallyPoint(
  const Town* _7kaaTown
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  auto building = Ambition::Building::findBy7kaaTown(_7kaaTown);
  if (building) {
    building->clearRallyPoint();
  }
}

void clearTrainingQueue(
  const Town* _7kaaTown
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  auto building = Ambition::Building::findBy7kaaTown(_7kaaTown);
  if (building) {
    building->clearTrainingQueue();
  }
}

void commanderLeft(
  const FirmCamp* _7kaaFort,
  const short _7kaaUnitRecordNumber
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  Ambition::Building::commanderLeft(_7kaaFort, _7kaaUnitRecordNumber);
}

bool dequeueProduction(
  Firm* _7kaaFirm,
  const int _7kaaUnitId,
  const unsigned int amount
) {
    if (!Ambition::config.enhancementsAvailable()) {
    return false;
  }

  auto building = Ambition::Building::getBy7kaaFirm(_7kaaFirm);
  building->dequeueTraining(
    {
      ._7kaaRaceId = -1,
      ._7kaaSkillId = _7kaaUnitId,
      .amount = amount,
    }
  );
  return true;
}

bool dequeueTraining(
  Town* _7kaaTown,
  const char _7kaaSkillId,
  const unsigned int amount
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return false;
  }

  auto building = Ambition::Building::getBy7kaaTown(_7kaaTown);
  building->dequeueTraining(
    {
      ._7kaaRaceId = -1,
      ._7kaaSkillId = _7kaaSkillId,
      .amount = amount,
    }
  );
  return true;
}

void destroy(
  const Firm* _7kaaFirm
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  auto building = Ambition::Building::findBy7kaaFirm(_7kaaFirm);
  if (building) {
    building->destroy(Ambition::Time::now());
  }
}
void destroy(
  const Town* _7kaaTown
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  auto building = Ambition::Building::findBy7kaaTown(_7kaaTown);
  if (building) {
    building->destroy(Ambition::Time::now());
  }
}

void deconstruct(
  Firm* _7kaaFirm
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  auto _7kaaCamp = dynamic_cast<FirmCamp*>(_7kaaFirm);
  if (!_7kaaCamp) {
    if (mouse.skey_state & CONTROL_KEY_MASK) {
      _7kaaFirm->mobilize_all_workers(COMMAND_PLAYER);
    }

    return;
  }

  if (remote.is_enable()) {
    /* Packet structure: <Firm record number> */
    auto message = (short*)remote.new_send_queue_msg(
      MSG_F_CAMP_PATROL,
      sizeof(short)
    );
    message[0] = _7kaaCamp->firm_recno;
  } else {
    _7kaaCamp->patrol();
  }
}

unsigned int enqueuedProductionCount(
  Firm* _7kaaFirm,
  const int _7kaaCalculation,
  const int _7kaaUnitId
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return _7kaaCalculation;
  }

  const auto building = Ambition::Building::findBy7kaaFirm(_7kaaFirm);

  if (!building) {
    return _7kaaCalculation;
  }

  return _7kaaCalculation + building->enqueuedProductionCount(_7kaaUnitId);
}

unsigned int enqueuedTrainingCount(
  const Town* _7kaaTown,
  const int _7kaaCalculation,
  const short _7kaaSkillId
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return _7kaaCalculation;
  }

  const auto building = Ambition::Building::findBy7kaaTown(_7kaaTown);

  if (!building) {
    return _7kaaCalculation;
  }

  return _7kaaCalculation + building->enqueuedProductionCount(_7kaaSkillId);
}

bool enqueueProduction(
  const Firm* _7kaaFirm,
  const unsigned long long int order,
  const int _7kaaUnitId,
  const unsigned int amount
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return false;
  }

  auto building = Ambition::Building::getBy7kaaFirm(_7kaaFirm);

  building->enqueueProduction(
    {
      ._7kaaRaceId = -1,
      ._7kaaSkillId = _7kaaUnitId,
      .amount = amount,
    },
    order
  );
  return true;
}

bool enqueueTraining(
  Town* _7kaaTown,
  const unsigned long long int order,
  const char _7kaaRaceId,
  const char _7kaaSkillId,
  const unsigned int amount
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return false;
  }

  auto building = Ambition::Building::getBy7kaaTown(_7kaaTown);
  building->enqueueProduction(
    {
      ._7kaaRaceId = _7kaaRaceId,
      ._7kaaSkillId = _7kaaSkillId,
      .amount = amount,
    },
    order
  );
  return true;
}

std::size_t getTownNameArrayIndex(
  const int _7kaaRecordNumber
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return _7kaaRecordNumber - 1;
  }

  for (auto i = 1; i <= race_res.race_count; i++) {
    const auto _7kaaRaceResource = race_res[i];
    const auto first = _7kaaRaceResource->first_town_name_recno;
    const auto last = first + _7kaaRaceResource->town_name_count - 1;
    if (_7kaaRecordNumber >= first && _7kaaRecordNumber <= last) {
      const auto range = last - first + 1;
      return (_7kaaRecordNumber + info.random_seed) % range + first - 1;
    }
  }

  return _7kaaRecordNumber - 1;
}

void playCaravanHireSound(
  const FirmMarket* _7kaaMarket
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  constexpr auto SPRITE_ID_CARAVAN = 11;

  se_res.far_sound(
    _7kaaMarket->center_x,
    _7kaaMarket->center_y,
    1,
    'S',
    SPRITE_ID_CARAVAN,
    "SEL"
  );
}

void printProductionQueueTotals(
  const Firm* _7kaaFirm,
  const int refreshFlag,
  const int doneButtonRight,
  const int top,
  const int bottom
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  auto building = Ambition::Building::getBy7kaaFirm(_7kaaFirm);
  building->drawProductionQueueTotals(
    refreshFlag,
    doneButtonRight,
    top,
    bottom
  );
}

bool printWarMachineIdentifier(
  const Worker* _7kaaWorker,
  const int left,
  const int top,
  const int right
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return false;
  }

  std::string text;

  if (_7kaaWorker->unit_id != UNIT_F_BALLISTA
      && (_7kaaWorker->unit_id < UNIT_CATAPULT
          || _7kaaWorker->unit_id > UNIT_EXPLOSIVE_CART)
  ) {
    return false;
  }

  const std::string LETTERS[] = {
    /* TRANSLATORS: Single-letter war machine identifier for Catapult. */
    _("C"),
    /* TRANSLATORS: Single-letter war machine identifier for Ballista. */
    _("B"),
    /* TRANSLATORS: Single-letter war machine identifier for Spitfire. */
    _("S"),
    /* TRANSLATORS: Single-letter war machine identifier for Cannon. */
    _("N"),
    /* TRANSLATORS: Single-letter war machine identifier for Porcupine. */
    _("P"),
    /* TRANSLATORS: Single-letter war machine identifier for Unicorn. */
    _("U"),
  };
  if (_7kaaWorker->unit_id == UNIT_F_BALLISTA) {
    text = LETTERS[5];
  } else {
    text = LETTERS[_7kaaWorker->unit_id - UNIT_CATAPULT];
  }
  text += format("%d", _7kaaWorker->extra_para);

  Ambition::UserInterface::printText(
    font_san,
    text,
    {
      .start = {
        .left = left,
        .top = top,
      },
      .end = {
        .left = right,
        .top = top + font_san.font_height - 1,
      },
    },
    Ambition::UserInterface::Clear::EntireArea
  );

  return true;
}

void processIdleTowerOfScience(
  FirmResearch* _7kaaFirmResearch
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  if (_7kaaFirmResearch->tech_id) {
    return;
  }

  const auto _7kaaNationRecordNumber = _7kaaFirmResearch->nation_recno;
  const auto polity
    = Ambition::Polity::findBy7kaaRecordNumber(_7kaaNationRecordNumber);
  if (polity) {
    const auto researchTarget = polity->researchTarget();
    if (!researchTarget) {
      return;
    }

    const auto technologyInfo = tech_res[researchTarget];
    if (researchTarget
      && technologyInfo->can_research(_7kaaNationRecordNumber)
    ) {
      _7kaaFirmResearch->start_research(researchTarget, COMMAND_PLAYER);
    }
  }
}

void processProductionQueue(
  Firm* _7kaaFirm
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  const auto building = Ambition::Building::findBy7kaaFirm(_7kaaFirm);

  if (!building) {
    return;
  }

  building->processProductionQueue();
}

void processTrainingQueue(
  Town* _7kaaTown
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  const auto building = Ambition::Building::findBy7kaaTown(_7kaaTown);

  if (!building) {
    return;
  }

  building->processProductionQueue();
}

void productionAccepted(
  const Firm* _7kaaFirm,
  const int _7kaaUnitId
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  const auto building = Ambition::Building::findBy7kaaFirm(_7kaaFirm);

  if (!building) {
    return;
  }

  building->productionAccepted(-1, _7kaaUnitId);
}
void productionAccepted(
  const Town* _7kaaTown,
  const int _7kaaRaceId,
  const int _7kaaSkillId
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  const auto building = Ambition::Building::findBy7kaaTown(_7kaaTown);

  if (!building) {
    return;
  }

  building->productionAccepted(_7kaaRaceId, _7kaaSkillId);
}

void sendUnitsToRallyPoint(
  const Firm* _7kaaFirm,
  std::vector<short> _7kaaUnitRecordNumbers
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  const auto building = Ambition::Building::findBy7kaaFirm(_7kaaFirm);
  if (building) {
    building->sendUnitsToRallyPoint(_7kaaUnitRecordNumbers);
  }
}
void sendUnitsToRallyPoint(
  const Town* _7kaaTown,
  std::vector<short> _7kaaUnitRecordNumbers
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  const auto building = Ambition::Building::findBy7kaaTown(_7kaaTown);
  if (building) {
    building->sendUnitsToRallyPoint(_7kaaUnitRecordNumbers);
  }
}

} // namespace _7kaaAmbitionInterface::Building
