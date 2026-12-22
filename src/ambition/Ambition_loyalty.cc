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
 * Implementation file for Ambition::Loyalty.
 */

#include "Ambition_loyalty.hh"

#include <algorithm>
#include <array>
#include <limits>
#include <utility>

#define _AMBITION_IMPLEMENTATION
#include "pragma_silence_7kaa_warnings.hh"
#include "ConfigAdv.h"
#include "GAMEDEF.h"
#include "OFIRM.h"
#include "OFIRMA.h"
#include "OFIRMID.h"
#include "OINFO.h"
#include "OMISC.h"
#include "ONATIONA.h"
#include "ORACERES.h"
#include "OSKILL.h"
#include "OSPY.h"
#include "OSYS.h"
#include "OTOWN.h"
#include "OUNIT.h"
#pragma GCC diagnostic pop

#include "format.hh"
#include "gettext.h"


namespace Ambition::Loyalty {

using UserInterface::Tooltip::Content;
using UserInterface::Tooltip::Tone;

namespace {

constexpr auto MINIMUM_LOYALTY = 0;
constexpr auto MAXIMUM_LOYALTY = 100;

/**
 * Adds up the factors of a Breakdown, recording each one, and recording any
 * time the total is held within limits as a factor of its own, so that the
 * factors shown always add up to the target.
 */
class Total {
public:
  explicit Total(
    Breakdown& breakdown
  ) : _breakdown(breakdown) {
  }

  void add(
    std::string description,
    const int amount
  ) {
    _sum += amount;
    if (amount != 0) {
      _breakdown.factors.push_back({ std::move(description), amount });
    }
  }

  void limit(
    const int minimum,
    const int maximum
  ) {
    const auto limited = std::clamp(_sum, minimum, maximum);
    if (limited == _sum) {
      return;
    }

    _breakdown.factors.push_back({
      .description = limited > _sum
        ? format(_("Cannot fall below %d"), minimum)
        : format(_("Cannot exceed %d"), maximum),
      .amount = limited - _sum,
      .limit = true,
    });
    _sum = limited;
  }

  int value(
  ) const {
    return _sum;
  }

private:
  Breakdown& _breakdown;
  int _sum = 0;
};


std::string signedNumber(
  const int number
) {
  return (number > 0 ? "+" : "") + std::to_string(number);
}

std::string raceName(
  const int _7kaaRaceId
) {
  return _(race_res[_7kaaRaceId]->name);
}

/**
 * The leader whose leadership counts towards a Soldier's loyalty, if any.
 *
 * The same as Unit::is_leader_in_range(), except that it does not clear the
 * leader of a Unit whose leader has died, as the interface must not change the
 * game.
 */
::Unit* leaderInCommand(
  ::Unit* _7kaaUnit
) {
  const auto leaderRecordNumber = _7kaaUnit->leader_unit_recno;
  if (!leaderRecordNumber || unit_array.is_deleted(leaderRecordNumber)) {
    return nullptr;
  }

  const auto leader = unit_array[leaderRecordNumber];
  if (!config_adv.unit_loyalty_require_local_leader) {
    return leader;
  }

  if (!leader->is_visible() && leader->unit_mode == UNIT_MODE_CONSTRUCT) {
    return nullptr;
  }

  short leaderLeft, leaderTop, left, top;
  leader->get_cur_loc2(leaderLeft, leaderTop);
  _7kaaUnit->get_cur_loc2(left, top);

  if (leaderLeft >= 0
    && misc.points_distance(left, top, leaderLeft, leaderTop)
      <= EFFECTIVE_LEADING_DISTANCE
  ) {
    return leader;
  }

  return nullptr;
}

/** As in Unit::commander_power(). */
void addCommanderPower(
  Total& total,
  ::Unit* _7kaaUnit
) {
  if (_7kaaUnit->unit_mode != UNIT_MODE_OVERSEE) {
    const auto memberCount
      = _7kaaUnit->team_info ? _7kaaUnit->team_info->member_count : 0;
    total.add(
      format(_("Units under command (%d)"), memberCount),
      memberCount * 3
    );
    return;
  }

  const auto _7kaaFirm = firm_array[_7kaaUnit->unit_mode_para];

  if (_7kaaFirm->firm_id == FIRM_CAMP) {
    for (auto i = _7kaaFirm->linked_town_count - 1; i >= 0; i--) {
      if (_7kaaFirm->linked_town_enable_array[i] != LINK_EE) {
        continue;
      }

      const auto _7kaaTown = town_array[_7kaaFirm->linked_town_array[i]];
      const auto campCount = _7kaaTown->linked_active_camp_count();
      const std::string townName = _7kaaTown->town_name();
      total.add(
        campCount > 1
          ? format(
            _("Population of %s (%d), shared by %d Forts"),
            townName.c_str(),
            _7kaaTown->population,
            campCount
          )
          : format(
            _("Population of %s (%d)"),
            townName.c_str(),
            _7kaaTown->population
          ),
        _7kaaTown->population / campCount
      );
    }

    total.add(
      format(_("Soldiers under command (%d)"), _7kaaFirm->worker_count),
      _7kaaFirm->worker_count * 3
    );
  } else if (_7kaaFirm->firm_id == FIRM_BASE) {
    const std::string firmName = _7kaaFirm->firm_name();
    total.add(format(_("In command of %s"), firmName.c_str()), 60);
  }
}

/**
 * @param targetLabel What to call the target, "Target loyalty" if empty.
 * @param higherIsBetter Whether a higher target is good for the player, which
 * is not so for resistance.
 */
void addBreakdown(
  Content& content,
  const Breakdown& breakdown,
  const std::string& targetLabel = {},
  const bool higherIsBetter = true
) {
  if (!breakdown.fixedReason.empty()) {
    content.text(breakdown.fixedReason);
  } else {
    for (const auto& factor : breakdown.factors) {
      if (factor.limit) {
        content.value(
          factor.description,
          signedNumber(factor.amount),
          Tone::Subdued
        );
      } else {
        content.modifier(factor.description, factor.amount, higherIsBetter);
      }
    }
    for (const auto& remark : breakdown.remarks) {
      content.text(remark, Tone::Subdued);
    }
  }

  content.separator();
  content.value(
    targetLabel.empty() ? _("Target loyalty") : targetLabel,
    std::to_string(breakdown.target)
  );
}

/**
 * How loyalty moves towards its target each month, as in
 * Unit::update_loyalty() and Firm::update_loyalty().
 */
void addMonthlyChange(
  Content& content,
  const int current,
  const int target
) {
  if (target > current) {
    const auto difference = target - current;
    content.text(
      format(
        _("Rises by %d at the next monthly update."),
        std::min(difference, std::max(1, difference / 10))
      ),
      Tone::Subdued
    );
  } else if (target < current) {
    content.text(_("Falls by 1 at each monthly update."), Tone::Subdued);
  } else {
    content.text(_("Has reached its target."), Tone::Subdued);
  }
}

void addNoFoodWarning(
  Content& content,
  const int _7kaaNationRecordNumber
) {
  if (nation_array[_7kaaNationRecordNumber]->food > 0) {
    return;
  }

  content.text(
    format(
      _("There is no food, so loyalty falls by 1 every %d days."),
      NO_FOOD_LOYALTY_DECREASE_INTERVAL
    ),
    Tone::Negative
  );
}

/** The factors and timing of a Town's loyalty, without a title. */
void addTownRace(
  Content& content,
  Town* _7kaaTown,
  const int _7kaaRaceId
) {
  const auto breakdown = ofTownRace(_7kaaTown, _7kaaRaceId);
  addBreakdown(content, breakdown);

  /* The Town only recalculates its target every 15 days (in
   * Town::next_day()), and moves towards the last one until then. */
  const auto raceIndex = _7kaaRaceId - 1;
  const auto current = _7kaaTown->race_loyalty_array[raceIndex];
  const int heading = _7kaaTown->race_target_loyalty_array[raceIndex];
  if (heading != breakdown.target) {
    content.text(
      format(
        _("The Town updates its target every 15 days.  Until then, loyalty heads towards %d."),
        heading
      ),
      Tone::Subdued
    );
  }

  /* As in Town::update_loyalty(). */
  if (current < heading) {
    if (!_7kaaTown->has_linked_own_camp && _7kaaTown->has_linked_enemy_camp) {
      content.text(
        _("Cannot rise while the Town is linked to enemy Forts but none of your own."),
        Tone::Negative
      );
    } else {
      content.text(
        format(
          _("Rises by %.1f every 5 days."),
          std::max((heading - current) / 30, 0.5f)
        ),
        Tone::Subdued
      );
    }
  } else if (current > heading) {
    content.text(
      format(
        _("Falls by %.1f every 5 days."),
        std::max((current - heading) / 30, 0.5f)
      ),
      Tone::Subdued
    );
  } else {
    content.text(_("Has reached its target."), Tone::Subdued);
  }
}

} // namespace


Breakdown ofCampWorker(
  Firm* _7kaaFirm,
  const Worker* _7kaaWorker
) {
  Breakdown breakdown;

  if (!_7kaaFirm->overseer_recno) {
    breakdown.fixedReason
      = _("Without a General in command, loyalty does not change.");
    breakdown.target = _7kaaWorker->worker_loyalty;
    return breakdown;
  }

  /* As in Worker::target_loyalty(). */
  const auto overseer = unit_array[_7kaaFirm->overseer_recno];
  const auto leadership = overseer->skill.get_skill(SKILL_LEADING);

  Total total(breakdown);
  total.add(_("Base loyalty"), 30);
  total.add(
    format(_("Leadership of %s (%d)"), overseer->unit_name(), leadership),
    leadership / 2
  );
  total.add(
    format(_("Own combat level (%d)"), _7kaaWorker->combat_level),
    -(_7kaaWorker->combat_level / 2)
  );
  if (_7kaaWorker->skill_level > leadership) {
    total.add(
      format(
        _("Own skill level (%d) above the General's leadership"),
        _7kaaWorker->skill_level
      ),
      -(_7kaaWorker->skill_level - leadership)
    );
  }
  if (overseer->rank_id == RANK_KING) {
    total.add(_("Led by the King"), 20);
  }
  if (race_res.is_same_race(_7kaaWorker->race_id, overseer->race_id)) {
    total.add(_("Same race as the General"), 20);
  }
  total.limit(MINIMUM_LOYALTY, MAXIMUM_LOYALTY);

  breakdown.target = total.value();
  return breakdown;
}

Breakdown ofSpy(
  const Spy* _7kaaSpy
) {
  Breakdown breakdown;

  /* As in Spy::update_loyalty(). */
  const auto _7kaaNation = nation_array[_7kaaSpy->true_nation_recno];
  const auto reputation = static_cast<int>(_7kaaNation->reputation);
  const auto rating = _7kaaNation->overall_rank_rating();

  Total total(breakdown);
  total.add(_("Base loyalty"), 50);
  total.add(
    format(_("Kingdom reputation (%d)"), reputation),
    reputation / 4
  );
  total.add(format(_("Kingdom rating (%d)"), rating), rating / 4);
  if (_7kaaSpy->race_id == _7kaaNation->race_id) {
    total.add(_("Same race as the King"), 20);
  }
  /* The game only limits the maximum; the minimum cannot be reached. */
  total.limit(MINIMUM_LOYALTY, MAXIMUM_LOYALTY);

  breakdown.target = total.value();
  return breakdown;
}

Breakdown ofTownRace(
  Town* _7kaaTown,
  const int _7kaaRaceId,
  ::Unit* returningLeader
) {
  Breakdown breakdown;

  if (!_7kaaTown->nation_recno) {
    return breakdown;
  }

  /* As in Town::update_target_loyalty(). */
  const auto raceIndex = _7kaaRaceId - 1;
  const auto _7kaaNation = nation_array[_7kaaTown->nation_recno];
  const auto reputation = static_cast<int>(_7kaaNation->reputation);
  const auto racePopulation = _7kaaTown->race_pop_array[raceIndex];
  const auto joblessPopulation = _7kaaTown->jobless_race_pop_array[raceIndex];
  const auto harmony = _7kaaTown->race_harmony(_7kaaRaceId);

  Total total(breakdown);
  total.add(
    format(
      _("%s are %d%% of the population"),
      raceName(_7kaaRaceId).c_str(),
      harmony
    ),
    harmony / 3
  );
  total.add(
    format(_("Kingdom reputation (%d)"), reputation),
    reputation / 4
  );
  if (racePopulation) {
    total.add(
      format(
        _("Employment (%d of %d without a job)"),
        joblessPopulation,
        racePopulation
      ),
      30 - 30 * joblessPopulation / racePopulation
    );
  }
  if (race_res.is_same_race(_7kaaRaceId, _7kaaNation->race_id)) {
    total.add(_("Same race as the King"), 10);
  }
  total.limit(MINIMUM_LOYALTY, MAXIMUM_LOYALTY);

  for (auto i = 0; i < _7kaaTown->linked_firm_count; i++) {
    if (_7kaaTown->linked_firm_enable_array[i] != LINK_EE) {
      continue;
    }

    const auto _7kaaFirm = firm_array[_7kaaTown->linked_firm_array[i]];
    if (_7kaaFirm->firm_id != FIRM_CAMP) {
      continue;
    }

    ::Unit* overseer = nullptr;
    if (_7kaaFirm->overseer_recno) {
      overseer = unit_array[_7kaaFirm->overseer_recno];
    } else if (returningLeader
      && returningLeader->home_camp_firm_recno == _7kaaFirm->firm_recno
    ) {
      overseer = returningLeader;
    }
    if (!overseer) {
      continue;
    }

    const auto campNation = nation_array[_7kaaFirm->nation_recno];

    auto influence = overseer->skill.get_skill(SKILL_LEADING) / 3;
    if (overseer->rank_id == RANK_KING) {
      influence += 20;
    }
    if (overseer->race_id == _7kaaRaceId) {
      influence += 8;
    }
    if (campNation->race_id == _7kaaRaceId) {
      influence += 8;
    }

    const std::string firmName = _7kaaFirm->firm_name();
    const std::string overseerName = overseer->unit_name();
    if (_7kaaFirm->nation_recno == _7kaaTown->nation_recno) {
      total.add(
        format(_("%s, led by %s"), firmName.c_str(), overseerName.c_str()),
        influence
      );
    } else if (overseer->race_id == _7kaaRaceId) {
      /* Enemy Forts only lower the loyalty of their General's race. */
      total.add(
        format(
          _("Enemy %s, led by %s"),
          firmName.c_str(),
          overseerName.c_str()
        ),
        -influence
      );
    } else {
      continue;
    }
    total.limit(MINIMUM_LOYALTY, MAXIMUM_LOYALTY);
  }

  if (config_adv.town_loyalty_qol) {
    /* Quality of life only applies to the part above 30 loyalty. */
    constexpr auto QUALITY_OF_LIFE_THRESHOLD = 30;
    const auto qualityOfLife = _7kaaTown->quality_of_life;
    if (total.value() > QUALITY_OF_LIFE_THRESHOLD) {
      total.add(
        format(_("Quality of life (%d)"), qualityOfLife),
        (qualityOfLife - 50) / 3
      );
      total.limit(QUALITY_OF_LIFE_THRESHOLD, MAXIMUM_LOYALTY);
    } else {
      breakdown.remarks.push_back(
        format(
          _("Quality of life (%d) has no effect at %d loyalty or below."),
          qualityOfLife,
          QUALITY_OF_LIFE_THRESHOLD
        )
      );
    }
  }

  breakdown.target = total.value();
  return breakdown;
}

Breakdown ofTownRaceResistance(
  Town* _7kaaTown,
  const int _7kaaRaceId,
  const int _7kaaNationRecordNumber
) {
  Breakdown breakdown;

  const auto raceIndex = _7kaaRaceId - 1;
  breakdown.target = static_cast<int>(
    _7kaaTown->race_resistance_array[raceIndex][_7kaaNationRecordNumber - 1]
  );

  if (_7kaaTown->nation_recno) {
    return breakdown;
  }

  /* As in Town::update_target_resistance(). */
  if (_7kaaTown->rebel_recno) {
    breakdown.fixedReason
      = _("Rebels hold this Town, so Forts cannot lower its resistance.");
    return breakdown;
  }

  /* Only Forts whose General is of the residents' own race have influence,
   * and of those, only the one with the most. */
  auto bestOverseerRecordNumber = 0;
  auto bestInfluence = 0;
  auto fortCount = 0;

  for (auto i = 0; i < _7kaaTown->linked_firm_count; i++) {
    if (_7kaaTown->linked_firm_enable_array[i] != LINK_EE) {
      continue;
    }

    const auto _7kaaFirm = firm_array[_7kaaTown->linked_firm_array[i]];
    if (_7kaaFirm->firm_id != FIRM_CAMP || !_7kaaFirm->overseer_recno) {
      continue;
    }

    const auto overseer = unit_array[_7kaaFirm->overseer_recno];
    if (overseer->nation_recno != _7kaaNationRecordNumber
      || overseer->race_id != _7kaaRaceId
    ) {
      continue;
    }

    fortCount++;
    const auto influence = _7kaaTown->camp_influence(_7kaaFirm->overseer_recno);
    if (!bestOverseerRecordNumber || influence > bestInfluence) {
      bestOverseerRecordNumber = _7kaaFirm->overseer_recno;
      bestInfluence = influence;
    }
  }

  if (!bestOverseerRecordNumber) {
    breakdown.fixedReason = format(
      _("Only a linked Fort whose General is %s can lower it."),
      raceName(_7kaaRaceId).c_str()
    );
    return breakdown;
  }

  /* As in Town::camp_influence(). */
  const auto overseer = unit_array[bestOverseerRecordNumber];
  const auto _7kaaNation = nation_array[overseer->nation_recno];
  const auto reputation = static_cast<int>(_7kaaNation->reputation);
  const auto leadership = overseer->skill.get_skill(SKILL_LEADING);
  const auto leadershipInfluence = leadership * 2 / 3;

  Total total(breakdown);
  total.add(_("Base resistance"), 100);
  total.add(
    format(_("Leadership of %s (%d)"), overseer->unit_name(), leadership),
    -leadershipInfluence
  );
  if (race_res.is_same_race(_7kaaNation->race_id, overseer->race_id)) {
    total.add(_("General is the same race as the King"), -(leadershipInfluence / 3));
  }
  total.add(
    format(_("Kingdom reputation (%d)"), reputation),
    -(reputation / 2)
  );
  /* The game limits the influence to 100, so the target to 0 or more. */
  total.limit(0, std::numeric_limits<int>::max());

  if (fortCount > 1) {
    breakdown.remarks.push_back(
      _("Only the linked Fort with the most influence counts.")
    );
  }

  breakdown.target = total.value();
  return breakdown;
}

Breakdown ofUnit(
  ::Unit* _7kaaUnit
) {
  Breakdown breakdown;

  /* Unit::update_loyalty() also holds the loyalty of Spies steady when the
   * unit_spy_fixed_target_loyalty setting is on, but that is ignored here, as
   * showing it would give away enemy Spies. */

  if (!_7kaaUnit->nation_recno) {
    /* Units without a Kingdom have no loyalty to change. */
    breakdown.target = _7kaaUnit->loyalty;

  } else if (_7kaaUnit->rank_id == RANK_GENERAL) {
    const auto _7kaaNation = nation_array[_7kaaUnit->nation_recno];
    const auto reputation = static_cast<int>(_7kaaNation->reputation);

    Total total(breakdown);
    addCommanderPower(total, _7kaaUnit);
    if (_7kaaNation->race_id == _7kaaUnit->race_id) {
      total.add(_("Same race as the King"), 20);
    }
    total.add(
      format(_("Kingdom reputation (%d)"), reputation),
      reputation / 4
    );
    if (_7kaaNation->king_unit_recno) {
      const auto kingSkill
        = unit_array[_7kaaNation->king_unit_recno]->skill.skill_level;
      total.add(
        format(_("The King's leadership (%d)"), kingSkill),
        kingSkill / 4
      );
    }
    const auto unrewarded
      = _7kaaUnit->nation_contribution - _7kaaUnit->total_reward * 2;
    if (unrewarded > 0) {
      total.add(
        _("Contribution not yet rewarded"),
        -std::min(50, unrewarded / 2)
      );
    }
    total.limit(MINIMUM_LOYALTY, MAXIMUM_LOYALTY);
    breakdown.target = total.value();

  } else if (_7kaaUnit->rank_id == RANK_SOLDIER) {
    const auto leader = leaderInCommand(_7kaaUnit);
    if (!leader) {
      breakdown.fixedReason
        = _7kaaUnit->leader_unit_recno
        ? _("Its General is too far away to lead it, so loyalty falls towards 0.")
        : _("Without a General leading it, loyalty falls towards 0.");
      breakdown.target = 0;
      return breakdown;
    }

    const auto leadership = leader->skill.get_skill(SKILL_LEADING);

    Total total(breakdown);
    total.add(_("Base loyalty"), 30);
    /* The full values are added here, so the amounts say them already. */
    total.add(
      format(_("Leadership of %s"), leader->unit_name()),
      leadership
    );
    total.add(
      format(_("Own combat level (%d)"), _7kaaUnit->skill.combat_level),
      -(_7kaaUnit->skill.combat_level / 2)
    );
    total.add(_("Own skill level"), -_7kaaUnit->skill.skill_level);
    if (leader->rank_id == RANK_KING) {
      total.add(_("Led by the King"), 20);
    }
    if (race_res.is_same_race(_7kaaUnit->race_id, leader->race_id)) {
      total.add(_("Same race as the General"), 20);
    }
    total.limit(MINIMUM_LOYALTY, MAXIMUM_LOYALTY);
    breakdown.target = total.value();

  } else {
    breakdown.target = _7kaaUnit->loyalty;
  }

  return breakdown;
}


namespace {

/** What the loyalty of a Town does while nothing changes. */
struct TownConditions {
  std::array<int, MAX_RACE> targets = {};
  bool loyaltyCanRise = true;
};

TownConditions townConditions(
  Town* _7kaaTown,
  ::Unit* returningLeader = nullptr
) {
  TownConditions conditions;

  for (auto i = 0; i < MAX_RACE; i++) {
    if (_7kaaTown->race_pop_array[i]) {
      conditions.targets[i]
        = ofTownRace(_7kaaTown, i + 1, returningLeader).target;
    }
  }

  /* As in Town::update_loyalty(). */
  conditions.loyaltyCanRise = returningLeader
    || _7kaaTown->has_linked_own_camp
    || !_7kaaTown->has_linked_enemy_camp;

  return conditions;
}

/** As in Town::think_rebel(). */
bool wouldRebel(
  const Town* _7kaaTown,
  const std::array<float, MAX_RACE>& loyalties,
  const int date
) {
  constexpr auto DAYS_BETWEEN_REBELLIONS = 3 * 30;
  constexpr auto DAYS_AFTER_BEING_ATTACKED = 10;
  if (date < _7kaaTown->last_rebel_date + DAYS_BETWEEN_REBELLIONS
    || date < _7kaaTown->last_being_attacked_date + DAYS_AFTER_BEING_ATTACKED
  ) {
    return false;
  }

  auto discontented = 0;
  for (auto i = 0; i < MAX_RACE; i++) {
    if (loyalties[i] <= REBEL_LOYALTY) {
      discontented += _7kaaTown->race_pop_array[i];
    }
  }

  return discontented > 0 && discontented >= _7kaaTown->population * 2 / 3;
}

/** A change of conditions, when a leader returns to a Fort. */
struct Return {
  int day;
  TownConditions conditions;
};

/**
 * Plays the loyalty of a Town forward, in the same steps as Town::next_day().
 *
 * @param conditions The current conditions, which last until any return.
 * @return In how many days the Town rebels, if it does.
 */
std::optional<int> rebellionDay(
  const Town* _7kaaTown,
  TownConditions conditions,
  const std::optional<Return>& leaderReturn = std::nullopt
) {
  /* Loyalty falls by at least 0.5 every 5 days, so by now it has long reached
   * its target. */
  constexpr auto DAYS_TO_FORESEE = 3 * 365;

  std::array<float, MAX_RACE> loyalties;
  std::array<int, MAX_RACE> headings;
  std::copy_n(_7kaaTown->race_loyalty_array, MAX_RACE, loyalties.begin());
  std::copy_n(_7kaaTown->race_target_loyalty_array, MAX_RACE, headings.begin());

  /* Each Town has its own time of the day, as in TownArray::process(), which
   * may still be to come today. */
  auto framesUntilProcessed = 1;
  while ((sys.frame_count + framesUntilProcessed) % FRAMES_PER_DAY
    != static_cast<uint32_t>(_7kaaTown->town_recno % FRAMES_PER_DAY)
  ) {
    framesUntilProcessed++;
  }
  const auto framesLeftToday = FRAMES_PER_DAY - sys.day_frame_count;
  const auto firstDay = framesUntilProcessed <= framesLeftToday ? 0 : 1;

  for (auto day = firstDay; day <= DAYS_TO_FORESEE; day++) {
    const auto date = info.game_date + day;
    const auto dayMatches = [&](const int interval) {
      return date % interval == _7kaaTown->town_recno % interval;
    };

    if (leaderReturn && leaderReturn->day == day) {
      /* The target changes at once, as in FirmCamp::update_influence(). */
      conditions = leaderReturn->conditions;
      headings = conditions.targets;
    } else if (dayMatches(15)) {
      headings = conditions.targets;
    }

    if (dayMatches(5)) {
      for (auto i = 0; i < MAX_RACE; i++) {
        const auto difference = headings[i] - loyalties[i];
        const auto change = std::max(std::abs(difference) / 30, 0.5f);
        if (difference > 0 && conditions.loyaltyCanRise) {
          loyalties[i] = std::min(loyalties[i] + change, 100.0f);
        } else if (difference < 0) {
          loyalties[i] = std::max(loyalties[i] - change, 0.0f);
        }
      }
    }

    if (dayMatches(15) && wouldRebel(_7kaaTown, loyalties, date)) {
      return day;
    }
  }

  return std::nullopt;
}

Absence::TownOutcome townOutcome(
  Town* _7kaaTown,
  ::Unit* leader,
  const bool canReturn
) {
  using Outcome = Absence::Outcome;

  const auto away = townConditions(_7kaaTown);
  const auto rebellion = rebellionDay(_7kaaTown, away);
  if (!rebellion) {
    return { _7kaaTown->town_recno, Outcome::Stable, 0 };
  }

  const auto back = townConditions(_7kaaTown, leader);
  const auto rebelsDespiteReturn = [&](const int day) {
    return rebellionDay(_7kaaTown, away, Return{ day, back }).has_value();
  };

  /* Count from tomorrow, as the Town may already be done with today. */
  constexpr auto TOMORROW = 1;
  if (!canReturn || rebelsDespiteReturn(TOMORROW)) {
    return { _7kaaTown->town_recno, Outcome::Rebellion, *rebellion };
  }

  /* Returning just before the rebellion can be too late, as loyalty first has
   * to rise again.  Find the last day that is not. */
  auto inTime = TOMORROW;
  auto tooLate = *rebellion + 1;
  while (tooLate - inTime > 1) {
    const auto day = (inTime + tooLate) / 2;
    if (rebelsDespiteReturn(day)) {
      tooLate = day;
    } else {
      inTime = day;
    }
  }

  /* Be there the day before, as the Town may come early in the day. */
  return { _7kaaTown->town_recno, Outcome::MustReturn, inTime - 1 };
}

} // namespace


std::optional<Absence> ofAbsence(
  ::Unit* _7kaaUnit
) {
  if (_7kaaUnit->rank_id == RANK_SOLDIER
    || !_7kaaUnit->home_camp_firm_recno
    || firm_array.is_deleted(_7kaaUnit->home_camp_firm_recno)
  ) {
    return std::nullopt;
  }

  const auto _7kaaFirm = firm_array[_7kaaUnit->home_camp_firm_recno];

  Absence absence;
  for (auto i = 0; i < _7kaaFirm->linked_town_count; i++) {
    const auto _7kaaTown = town_array[_7kaaFirm->linked_town_array[i]];
    if (_7kaaFirm->linked_town_enable_array[i] != LINK_EE
      || _7kaaTown->nation_recno != _7kaaUnit->nation_recno
    ) {
      continue;
    }

    absence.towns.push_back(
      townOutcome(_7kaaTown, _7kaaUnit, !_7kaaFirm->overseer_recno)
    );
  }
  if (absence.towns.empty()) {
    return std::nullopt;
  }

  /* What can still be prevented comes first, then what cannot. */
  const auto urgency = [](const Absence::TownOutcome& town) {
    return std::pair(
      town.outcome == Absence::Outcome::MustReturn ? 0
        : town.outcome == Absence::Outcome::Rebellion ? 1
        : 2,
      town.days
    );
  };
  std::ranges::stable_sort(absence.towns, {}, urgency);

  return absence;
}

std::string describe(
  const Absence::TownOutcome& town
) {
  switch (town.outcome) {
  case Absence::Outcome::Stable:
    break;
  case Absence::Outcome::MustReturn:
    return town.days
      ? format(
        ngettext("Return within %d day", "Return within %d days", town.days),
        town.days
      ) : _("Return right away");
  case Absence::Outcome::Rebellion:
    return format(
      ngettext("Town rebels in %d day", "Town rebels in %d days", town.days),
      town.days
    );
  }

  return _("No need to return");
}

std::optional<int> daysUntilRebellion(
  Town* _7kaaTown
) {
  if (!_7kaaTown->nation_recno) {
    return std::nullopt;
  }

  return rebellionDay(_7kaaTown, townConditions(_7kaaTown));
}

std::vector<Rebellion> imminentRebellions(
  const int _7kaaNationRecordNumber,
  const int withinDays
) {
  std::vector<Rebellion> rebellions;

  for (auto i = 1; i <= town_array.size(); i++) {
    if (town_array.is_deleted(i)
      || town_array[i]->nation_recno != _7kaaNationRecordNumber
    ) {
      continue;
    }

    const auto days = daysUntilRebellion(town_array[i]);
    if (days && *days <= withinDays) {
      rebellions.push_back({ static_cast<short>(i), *days });
    }
  }

  std::ranges::stable_sort(rebellions, {}, &Rebellion::days);
  return rebellions;
}


Content absenceTooltip(
  ::Unit* _7kaaUnit
) {
  Content content;
  const auto absence = ofAbsence(_7kaaUnit);
  if (!absence) {
    return content;
  }

  content.title(_("Towns linked to the home Fort"));
  for (const auto& town : absence->towns) {
    content.value(
      town_array[town._7kaaTownRecordNumber]->town_name(),
      describe(town),
      town.outcome == Absence::Outcome::Stable ? Tone::Positive : Tone::Negative
    );
  }
  content.separator();
  content.text(
    _("A Fort only adds to the loyalty of its Towns while it has a commander.  A Town rebels when two thirds of its residents have a loyalty of 29 or below."),
    Tone::Subdued
  );
  content.text(
    _("Allow for the time it takes to travel back.  Assumes that nothing else changes."),
    Tone::Subdued
  );

  return content;
}


Content campWorkerTooltip(
  Firm* _7kaaFirm,
  const Worker* _7kaaWorker
) {
  const auto breakdown = ofCampWorker(_7kaaFirm, _7kaaWorker);

  Content content;
  content.title(format(_("Loyalty: %d"), _7kaaWorker->worker_loyalty));
  addBreakdown(content, breakdown);
  if (breakdown.fixedReason.empty()) {
    addMonthlyChange(content, _7kaaWorker->worker_loyalty, breakdown.target);
  }
  addNoFoodWarning(content, _7kaaFirm->nation_recno);

  return content;
}

Content spyTooltip(
  const Spy* _7kaaSpy
) {
  const auto breakdown = ofSpy(_7kaaSpy);

  Content content;
  content.title(format(_("Loyalty: %d"), _7kaaSpy->spy_loyalty));
  addBreakdown(content, breakdown);

  /* As in Spy::update_loyalty(), called from Spy::next_day(). */
  if (breakdown.target > _7kaaSpy->spy_loyalty) {
    content.text(_("Rises by 1 every 60 days."), Tone::Subdued);
  } else if (breakdown.target < _7kaaSpy->spy_loyalty) {
    content.text(_("Falls by 1 every 60 days."), Tone::Subdued);
  } else {
    content.text(_("Has reached its target."), Tone::Subdued);
  }

  return content;
}

Content townRaceTooltip(
  Town* _7kaaTown,
  const int _7kaaRaceId
) {
  Content content;
  content.title(
    format(
      _("%s loyalty: %d"),
      raceName(_7kaaRaceId).c_str(),
      static_cast<int>(_7kaaTown->race_loyalty_array[_7kaaRaceId - 1])
    )
  );
  addTownRace(content, _7kaaTown, _7kaaRaceId);

  if (const auto days = daysUntilRebellion(_7kaaTown)) {
    content.text(
      format(
        ngettext(
          "If nothing changes, the Town rebels in about %d day.",
          "If nothing changes, the Town rebels in about %d days.",
          *days
        ),
        *days
      ),
      Tone::Negative
    );
  }

  return content;
}

Content townRaceResistanceTooltip(
  Town* _7kaaTown,
  const int _7kaaRaceId,
  const int _7kaaNationRecordNumber
) {
  const auto raceIndex = _7kaaRaceId - 1;
  const auto nationIndex = _7kaaNationRecordNumber - 1;
  const auto current = _7kaaTown->race_resistance_array[raceIndex][nationIndex];

  Content content;
  content.title(
    format(
      _("%s resistance: %d"),
      raceName(_7kaaRaceId).c_str(),
      static_cast<int>(current)
    )
  );
  content.text(
    _("The Town joins your Kingdom once the resistance of all its residents falls to 0."),
    Tone::Subdued
  );

  const auto breakdown
    = ofTownRaceResistance(_7kaaTown, _7kaaRaceId, _7kaaNationRecordNumber);
  if (breakdown.fixedReason.empty()) {
    addBreakdown(content, breakdown, _("Target resistance"), false);
  } else {
    content.text(breakdown.fixedReason);
  }

  /* The Town only recalculates its target every 15 days (in
   * Town::next_day()), and moves towards the last one until then. */
  const int heading = _7kaaTown->race_target_resistance_array[raceIndex][nationIndex];
  const auto newHeading = breakdown.fixedReason.empty() ? breakdown.target : -1;
  if (heading != newHeading) {
    content.text(
      heading >= 0
        ? format(
          _("The Town updates its target every 15 days.  Until then, resistance heads towards %d."),
          heading
        )
        : _("The Town updates its target every 15 days.  Until then, Forts do not lower resistance."),
      Tone::Subdued
    );
  }

  /* As in Town::update_resistance(), which never raises resistance. */
  if (heading >= 0) {
    if (current > heading) {
      content.text(
        format(
          _("Falls by %.1f every 5 days."),
          std::max((current - heading) / 30, 1.0f)
        ),
        Tone::Subdued
      );
    } else if (static_cast<int>(current) == heading) {
      content.text(_("Has reached its target."), Tone::Subdued);
    } else {
      content.text(
        _("Already below its target, and resistance does not rise towards it."),
        Tone::Subdued
      );
    }
  }

  /* As in Firm::process_independent_town_worker(), which every Firm runs
   * every 15 days. */
  auto workerCount = 0;
  for (auto i = 0; i < _7kaaTown->linked_firm_count; i++) {
    if (firm_array.is_deleted(_7kaaTown->linked_firm_array[i])) {
      continue;
    }

    const auto _7kaaFirm = firm_array[_7kaaTown->linked_firm_array[i]];
    if (_7kaaFirm->nation_recno != _7kaaNationRecordNumber) {
      continue;
    }

    for (auto j = 0; j < _7kaaFirm->worker_count; j++) {
      const auto& worker = _7kaaFirm->worker_array[j];
      if (worker.race_id == _7kaaRaceId
        && worker.town_recno == _7kaaTown->town_recno
      ) {
        workerCount++;
      }
    }
  }
  if (workerCount) {
    content.text(
      format(
        _("%d of its %s residents work for you, which lowers resistance by %.1f every 15 days, all the way to 0."),
        workerCount,
        raceName(_7kaaRaceId).c_str(),
        workerCount * 0.2
      ),
      Tone::Positive
    );
  }

  /* As in Spy::process_town_action(), which each Spy runs every 30 days. */
  const auto racePopulation = _7kaaTown->race_pop_array[raceIndex];
  if (racePopulation > _7kaaTown->race_spy_count_array[raceIndex]) {
    auto dissent = 0.0;
    for (auto i = 1; i <= spy_array.size(); i++) {
      if (spy_array.is_deleted(i)) {
        continue;
      }

      const auto _7kaaSpy = spy_array[i];
      if (_7kaaSpy->spy_place == SPY_TOWN
        && _7kaaSpy->spy_place_para == _7kaaTown->town_recno
        && _7kaaSpy->true_nation_recno == _7kaaNationRecordNumber
        && _7kaaSpy->race_id == _7kaaRaceId
        && _7kaaSpy->action_mode == SPY_SOW_DISSENT
      ) {
        dissent += static_cast<float>(_7kaaSpy->spy_skill) / 5 / racePopulation;
      }
    }
    if (dissent > 0) {
      content.text(
        format(
          _("Your Spies sowing dissent lower resistance by %.1f every 30 days."),
          dissent
        ),
        Tone::Positive
      );
    }
  }

  return content;
}

Content townWorkerTooltip(
  const Worker* _7kaaWorker
) {
  const auto _7kaaTown = town_array[_7kaaWorker->town_recno];

  Content content;
  content.title(
    format(
      _("Loyalty: %d"),
      static_cast<int>(
        _7kaaTown->race_loyalty_array[_7kaaWorker->race_id - 1]
      )
    )
  );
  content.text(
    format(
      _("Lives in %s, so has the loyalty of its %s residents."),
      _7kaaTown->town_name(),
      raceName(_7kaaWorker->race_id).c_str()
    ),
    Tone::Subdued
  );
  addTownRace(content, _7kaaTown, _7kaaWorker->race_id);

  return content;
}

Content unitTooltip(
  ::Unit* _7kaaUnit
) {
  const auto breakdown = ofUnit(_7kaaUnit);

  Content content;
  content.title(format(_("Loyalty: %d"), _7kaaUnit->loyalty));
  if (!_7kaaUnit->nation_recno) {
    return content;
  }
  addBreakdown(content, breakdown);
  addMonthlyChange(content, _7kaaUnit->loyalty, breakdown.target);

  /* As in Unit::pay_expense(). */
  if (nation_array[_7kaaUnit->nation_recno]->cash <= 0) {
    content.text(
      _("The treasury is empty, so it goes unpaid and loyalty falls by 1 every day."),
      Tone::Negative
    );
  }
  addNoFoodWarning(content, _7kaaUnit->nation_recno);

  return content;
}

} // namespace Ambition::Loyalty
