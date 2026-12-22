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
 * Implementation file for Ambition::Reward.
 */

#include "Ambition_reward.hh"

#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#define _AMBITION_IMPLEMENTATION
#include "pragma_silence_7kaa_warnings.hh"
#include "GAMEDEF.h"
#include "OBUTTON.h"
#include "OCONFIG.h"
#include "OFIRM.h"
#include "OFIRMA.h"
#include "OFONT.h"
#include "OINFO.h"
#include "OMOUSE.h"
#include "ONATION.h"
#include "OREMOTE.h"
#include "OSE.h"
#include "OSYS.h"
#include "OUNIT.h"
#pragma GCC diagnostic pop

#include "Ambition_tooltip.hh"
#include "Ambition_user_interface.hh"
#include "format.hh"
#include "gettext.h"


namespace Ambition::Reward {

namespace {

/** Unit::update_loyalty() weighs each $1 of reward against this contribution. */
constexpr auto CONTRIBUTION_PER_DOLLAR = 2;

/** Unit::update_loyalty() takes off at most this much loyalty. */
constexpr auto MAXIMUM_PENALTY = 50;

constexpr auto BUTTON_HEIGHT = 17;
constexpr auto BUTTON_PADDING = 4;

/**
 * The most rewards that one click orders in multiplayer games.  All orders of a
 * frame go out as a single packet, and one that is too large would be lost.
 */
constexpr auto MULTIPLAYER_MAXIMUM_REWARDS = 100;


struct GeneralButton {
  Button button;
  /** Whether it was part of the report the last time that it was drawn. */
  bool drawn = false;
};

/** By unit record number. */
std::map<short, GeneralButton> generalButtons;
GeneralButton allButton;

/**
 * Where the last button was clicked, until the mouse leaves it.  A button is
 * gone once it has been clicked, so the second click of a double click would
 * otherwise go to the list under it, which moves the map to that General.
 */
std::optional<UserInterface::Rectangle> clickedArea;

/** The game frame of the last rewards that were ordered in multiplayer. */
std::uint32_t lastOrderFrame = 0;


int unrewardedContribution(
  const ::Unit* unit
) {
  return unit->nation_contribution
    - unit->total_reward * CONTRIBUTION_PER_DOLLAR;
}

/** How much the target loyalty is lowered for want of a reward. */
int loyaltyPenalty(
  const ::Unit* unit
) {
  return std::clamp(unrewardedContribution(unit) / 2, 0, MAXIMUM_PENALTY);
}

/** Whether the General commands a Fort or a Seat of Power from the inside. */
bool isInCommand(
  const ::Unit* unit
) {
  return unit->unit_mode == UNIT_MODE_OVERSEE
    && !firm_array.is_deleted(unit->unit_mode_para);
}

/**
 * Whether the General can be rewarded where they are now.  In multiplayer games
 * there is no order that reaches those who are on a Ship.
 */
bool isInReach(
  const ::Unit* unit
) {
  return !remote.is_enable()
    || const_cast<::Unit*>(unit)->is_visible()
    || isInCommand(unit);
}

/** How many rewards it takes until the target loyalty is no longer lowered. */
int rewardsOwed(
  const ::Unit* unit
) {
  if (unit->rank_id != RANK_GENERAL
    || loyaltyPenalty(unit) == 0
    || !isInReach(unit)
  ) {
    return 0;
  }

  constexpr auto CONTRIBUTION_PER_REWARD = REWARD_COST * CONTRIBUTION_PER_DOLLAR;
  return (unrewardedContribution(unit) + CONTRIBUTION_PER_REWARD - 1)
    / CONTRIBUTION_PER_REWARD;
}

/** The Generals of the player who are owed a reward. */
std::vector<::Unit*> owedGenerals(
) {
  std::vector<::Unit*> generals;
  for (auto i = 1; i <= unit_array.size(); i++) {
    if (unit_array.is_deleted(i)) {
      continue;
    }

    const auto unit = unit_array[i];
    if (unit->nation_recno == nation_array.player_recno && rewardsOwed(unit)) {
      generals.push_back(unit);
    }
  }
  return generals;
}

int totalRewardsOwed(
) {
  auto rewards = 0;
  for (const auto general : owedGenerals()) {
    rewards += rewardsOwed(general);
  }
  return rewards;
}

int affordableRewards(
) {
  const auto cash = nation_array[nation_array.player_recno]->cash;
  return std::max(0, static_cast<int>(cash) / REWARD_COST);
}

/** Reports can also be of other Kingdoms. */
bool isPlayersReport(
) {
  return nation_array.player_recno
    && info.viewing_nation_recno == nation_array.player_recno;
}

/**
 * Whether rewards that were ordered in multiplayer have yet to be carried out.
 *
 * Until then the Generals still look unrewarded, so that a second click would
 * pay them twice.  This counts game frames, as orders wait for a number of
 * them, however long these take.
 */
bool ordersPending(
) {
  /* The frames start again from 1 in another game. */
  if (!lastOrderFrame || sys.frame_count < lastOrderFrame) {
    return false;
  }

  /* The queue being filled may be the one for the frame after the next, and may
   * have to wait for the player's turn to send. */
  constexpr auto MARGIN = 2;
  return sys.frame_count <= remote.next_send_frame(
    nation_array.player_recno,
    lastOrderFrame + remote.get_process_frame_delay()
  ) + MARGIN;
}

bool canReward(
) {
  /* In replays the orders are part of the recording. */
  if (affordableRewards() == 0 || remote.is_replay()) {
    return false;
  }

  return !remote.is_enable() || (::config.frame_speed > 0 && !ordersPending());
}

void rewardOnce(
  ::Unit* general
) {
  if (!remote.is_enable()) {
    general->reward(nation_array.player_recno);
    return;
  }

  /* The order for Units only reaches those who are on the map. */
  if (isInCommand(general)) {
    constexpr auto OVERSEER = 0;
    firm_array[general->unit_mode_para]->reward(OVERSEER, COMMAND_PLAYER);
    return;
  }

  // packet structure : <unit no> + <rewarding nation recno>
  const auto message = reinterpret_cast<short*>(
    remote.new_send_queue_msg(MSG_UNIT_REWARD, 2 * sizeof(short))
  );
  message[0] = general->sprite_recno;
  message[1] = nation_array.player_recno;
}

/**
 * Give the Generals what they are owed, for as long as there is money.
 *
 * Each reward goes to whoever is the least loyal by then, so that if there is
 * not enough for all, it keeps as many of them as possible from betraying.
 */
void reward(
  const std::vector<::Unit*>& generals
) {
  /* Loyalty is counted here, as in multiplayer games the Generals only change
   * once the orders have come back from the network. */
  struct Debt {
    ::Unit* general;
    int rewards;
    int loyalty;
  };
  std::vector<Debt> debts;
  for (const auto general : generals) {
    debts.push_back({ general, rewardsOwed(general), general->loyalty });
  }

  auto rewards = affordableRewards();
  if (remote.is_enable()) {
    rewards = std::min(rewards, MULTIPLAYER_MAXIMUM_REWARDS);
  }

  for (; rewards > 0; rewards--) {
    std::erase_if(debts, [](const Debt& debt) { return debt.rewards == 0; });
    const auto leastLoyal = std::min_element(
      debts.begin(),
      debts.end(),
      [](const Debt& left, const Debt& right) {
        return left.loyalty < right.loyalty;
      }
    );
    if (leastLoyal == debts.end()) {
      break;
    }

    rewardOnce(leastLoyal->general);
    leastLoyal->rewards--;
    leastLoyal->loyalty += REWARD_LOYALTY_INCREASE;
  }

  if (remote.is_enable()) {
    lastOrderFrame = sys.frame_count;
  }
  se_ctrl.immediate_sound("TURN_ON");
}

int buttonWidth(
  const std::string& label
) {
  return font_san.text_width(label.c_str()) + BUTTON_PADDING * 2;
}

void draw(
  GeneralButton& generalButton,
  const int left,
  const int top,
  const std::string& label
) {
  auto& button = generalButton.button;
  generalButton.drawn = true;

  const auto pushed = button.button_wait > 0;
  button.create_text(
    left,
    top,
    left + buttonWidth(label) - 1,
    top + BUTTON_HEIGHT - 1,
    "",
    1,
    pushed
  );
  button.enable_flag = canReward();
  if (button.enable_flag) {
    button.paint();
  } // Without the panel it is plain that the amount cannot be clicked.

  // Text buttons need more height than there is here to centre their text.
  const auto offset = pushed ? 1 : 0;
  font_san.put(left + BUTTON_PADDING - 1 + offset, top + offset, label.c_str());
}

UserInterface::Rectangle area(
  const Button& button
) {
  return {
    .start = { .left = button.x1, .top = button.y1 },
    .end = { .left = button.x2, .top = button.y2 },
  };
}

bool isMouseOver(
  const GeneralButton& generalButton
) {
  const auto& button = generalButton.button;
  return generalButton.drawn
    && mouse.in_area(button.x1, button.y1, button.x2, button.y2);
}

/** @return The General, or nullptr if they are gone since the last drawing. */
::Unit* playersGeneral(
  const short recordNumber
) {
  if (unit_array.is_deleted(recordNumber)) {
    return nullptr;
  }

  const auto unit = unit_array[recordNumber];
  return unit->nation_recno == nation_array.player_recno && rewardsOwed(unit)
    ? unit
    : nullptr;
}

void addMoney(
  UserInterface::Tooltip::Content& content,
  const int rewards
) {
  using UserInterface::Tooltip::Tone;

  const auto cost = rewards * REWARD_COST;
  const auto affordable = affordableRewards();

  content.value(
    // TRANSLATORS: The number of rewards, and the cost of each of them.
    format(_("Cost (%d x $%d)"), rewards, REWARD_COST),
    format("$%d", cost)
  );
  if (affordable == 0) {
    content.text(_("You do not have the money for a reward."), Tone::Negative);
  } else if (affordable < rewards) {
    content.text(
      format(
        _("You only have the money for $%d of this."),
        affordable * REWARD_COST
      ),
      Tone::Negative
    );
  }
}

UserInterface::Tooltip::Content generalTooltip(
  const ::Unit* general
) {
  using UserInterface::Tooltip::Content;
  using UserInterface::Tooltip::Tone;

  Content content;
  content.title(_("Reward General"));
  content.modifier(
    _("Contribution not yet rewarded"),
    -loyaltyPenalty(general)
  );
  addMoney(content, rewardsOwed(general));
  content.separator();
  content.text(
    _("Pays what this General has earned by fighting, so that it no longer lowers their loyalty."),
    Tone::Subdued
  );
  return content;
}

UserInterface::Tooltip::Content allTooltip(
) {
  using UserInterface::Tooltip::Content;
  using UserInterface::Tooltip::Tone;

  Content content;
  content.title(_("Reward All Generals"));
  content.value(
    _("Generals not fully rewarded"),
    format("%d", static_cast<int>(owedGenerals().size()))
  );
  addMoney(content, totalRewardsOwed());
  content.separator();
  content.text(
    _("Pays what your Generals have earned by fighting, the least loyal first."),
    Tone::Subdued
  );
  return content;
}

} // namespace


void beginReport(
) {
  // Buttons of Generals who are gone or paid are not drawn again.
  std::erase_if(generalButtons, [](const auto& entry) {
    return !entry.second.drawn;
  });
  for (auto& [recordNumber, generalButton] : generalButtons) {
    generalButton.drawn = false;
  }
  allButton.drawn = false;
}

bool drawAllButton(
  const int centre,
  const int top
) {
  if (!isPlayersReport()) {
    return false;
  }

  const auto rewards = totalRewardsOwed();
  if (rewards == 0) {
    return false;
  }

  // TRANSLATORS: A button to reward all Generals, with the total cost.  Space is
  // limited.
  const auto label = format(_("All $%d"), rewards * REWARD_COST);
  draw(allButton, centre - buttonWidth(label) / 2, top, label);
  return true;
}

void drawGeneralButton(
  const ::Unit* _7kaaUnit,
  const int left,
  const int top
) {
  if (!isPlayersReport()) {
    return;
  }

  const auto rewards = rewardsOwed(_7kaaUnit);
  if (rewards == 0) {
    return;
  }

  draw(
    generalButtons[_7kaaUnit->sprite_recno],
    left,
    top,
    format("$%d", rewards * REWARD_COST)
  );
}

void attachTooltips(
) {
  if (!isPlayersReport()) {
    return;
  }

  if (isMouseOver(allButton)) {
    UserInterface::Tooltip::attach(area(allButton.button), &allTooltip);
    return;
  }

  for (const auto& [recordNumber, generalButton] : generalButtons) {
    if (!isMouseOver(generalButton)) {
      continue;
    }

    if (const auto general = playersGeneral(recordNumber)) {
      UserInterface::Tooltip::attach(
        area(generalButton.button),
        [general]() { return generalTooltip(general); }
      );
    }
    return;
  }
}

bool detectButtons(
) {
  if (!isPlayersReport()) {
    return false;
  }

  if (clickedArea && !UserInterface::mouseCursorInArea(*clickedArea)) {
    clickedArea.reset();
  }

  auto mouseOverButton = clickedArea.has_value() || isMouseOver(allButton);
  if (allButton.drawn && allButton.button.detect()) {
    clickedArea = area(allButton.button);
    reward(owedGenerals());
    return true;
  }

  for (auto& [recordNumber, generalButton] : generalButtons) {
    if (!generalButton.drawn) {
      continue;
    }

    mouseOverButton = mouseOverButton || isMouseOver(generalButton);
    if (!generalButton.button.detect()) {
      continue;
    }

    clickedArea = area(generalButton.button);
    if (const auto general = playersGeneral(recordNumber)) {
      reward({ general });
    }
    return true;
  }

  return mouseOverButton;
}

} // namespace Ambition::Reward
