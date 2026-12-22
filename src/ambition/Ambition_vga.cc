/*
 * Seven Kingdoms: Ambition
 *
 * Copyright 2025–2026 Tim Sviridov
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
 * Header file for Ambition::Vga.
 */

#include "Ambition_vga.hh"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <numeric>
#include <ranges>
#include <SDL_events.h>
#include <SDL_timer.h>

#define _AMBITION_IMPLEMENTATION
#include "pragma_silence_7kaa_warnings.hh"
#include "COLCODE.h"
#include "gettext.h"
#include "OANLINE.h"
#include "OAUDIO.h"
#include "OBUTT3D.h"
#include "OCONFIG.h"
#include "ODATE.h"
#include "OF_BASE.h"
#include "OF_CAMP.h"
#include "OF_FACT.h"
#include "OF_HARB.h"
#include "OF_INN.h"
#include "OF_MARK.h"
#include "OF_MINE.h"
#include "OF_MONS.h"
#include "OF_RESE.h"
#include "OF_WAR.h"
#include "OFIRM.h"
#include "OFONT.h"
#include "OGODRES.h"
#include "OHELP.h"
#include "OIMGRES.h"
#include "OINGMENU.h"
#include "OMONSRES.h"
#include "OMOUSE.h"
#include "ONATIONA.h"
#include "OOPTMENU.h"
#include "OPOWER.h"
#include "ORACERES.h"
#include "OREMOTE.h"
#include "OSNOW.h"
#include "OSPY.h"
#include "OSTR.h"
#include "OSYS.h"
#include "OTECHRES.h"
#include "OTERRAIN.h"
#include "OTownNetwork.h"
#include "OUNIT.h"
#include "vga_util.h"
#pragma GCC diagnostic pop

#include "7kaaInterface/draw.hh"
#include "7kaaInterface/input.hh"
#include "Ambition_building.hh"
#include "Ambition_config.hh"
#include "Ambition_control.hh"
#include "Ambition_error_handling.hh"
#include "Ambition_inn.hh"
#include "Ambition_loyalty.hh"
#include "Ambition_polity.hh"
#include "Ambition_population.hh"
#include "Ambition_quality_of_life.hh"
#include "Ambition_report.hh"
#include "Ambition_spy.hh"
#include "Ambition_tooltip.hh"
#include "Ambition_trade_route.hh"
#include "Ambition_unit.hh"
#include "Ambition_user_interface.hh"
#include "format.hh"


namespace Ambition {

constexpr auto STEPS_PER_SECOND = 4;
constexpr auto MILLISECONDS_PER_STEP = 1000 / STEPS_PER_SECOND;

int calculateFirmFrame(
  const Firm* firm
);

void drawHitbar(
  const bool isOwn,
  const char baseColour,
  const double filledFraction,
  const int x,
  const int y,
  const int width,
  const int height
);

namespace Vga {

UserInterface::Rectangle buildingArea(
  const Firm* _7kaaFirm
);
UserInterface::Rectangle buildingArea(
  const Town* _7kaaTown
);

bool drawBuildingInformationPanel(
  const Firm* _7kaaFirm
);
bool drawBuildingInformationPanel(
  const Town* _7kaaTown
);

void drawIfHoveringIcon(
  const UserInterface::Rectangle& area,
  char* const bitmap
);

UserInterface::Rectangle informationPanelArea(
  const Firm* _7kaaFirm
);
UserInterface::Rectangle informationPanelArea(
  const Town* _7kaaTown
);

} // namespace Ambition::Vga


short calculateAnimatedLinePhase(
  const int animatedFlag,
  const int orthogonalLength,
  const int perpendicularLength,
  const int orthogonalProgress
) {
  constexpr auto PHASE_COUNT = 8;
  constexpr auto PHASES_PER_SECOND = 60;

  const auto timeProgress
    = animatedFlag
    ? SDL_GetTicks64() / PHASES_PER_SECOND
    : 0;

  const auto lineProgress
    = std::sqrt(
      1 + std::pow(
        static_cast<double>(perpendicularLength) / orthogonalLength,
        2
      )
    ) * orthogonalProgress;
  return (unsigned short)(lineProgress - timeProgress) % PHASE_COUNT;
}


FirmBitmap* calculateFirmBitmap(
  FirmBitmap* _7kaaCalculation,
  Firm* firm
) {
  if (!firm->under_construction
    && firm->is_operating()
  ) {
    const auto firmBuild = firm_res.get_build(firm->firm_build_id);
    return firm_res.get_bitmap(
      firmBuild->first_bitmap(calculateFirmFrame(firm))
    );
  }

  return _7kaaCalculation;
}

int calculateHitbarBaseColour(
  const double maximumHitpoints
) {
  constexpr auto HITBAR_COLOUR_COUNT = 6;

  struct ColourThreshold {
    int threshold;
    unsigned char colour;
  };

  constexpr ColourThreshold COLOUR_THRESHOLDS[HITBAR_COLOUR_COUNT] = {
    {
      .threshold = -1,
      .colour = VGA_DARK_GREEN,
    },
    {
      .threshold = 60,
      .colour = VGA_LIGHT_GREEN,
    },
    {
      .threshold = 95,
      .colour = VGA_YELLOW,
    },
    {
      .threshold = 130,
      .colour = VGA_ORANGE,
    },
    {
      .threshold = 165,
      .colour = VGA_PURPLE,
    },
    {
      .threshold = 200,
      .colour = VGA_RED,
    },
  };

  for (auto i = 0; i < HITBAR_COLOUR_COUNT; i++) {
    if (maximumHitpoints < COLOUR_THRESHOLDS[i].threshold) {
      return COLOUR_THRESHOLDS[i - 1].colour;
    }
  }

  return COLOUR_THRESHOLDS[HITBAR_COLOUR_COUNT - 1].colour;
}

int calculateHitbarWidth(
  const int availableWidth,
  const double maximumHitpoints
) {
  constexpr auto FULL_WIDTH_HITPOINTS = 200.0;

  return availableWidth * std::sqrt(maximumHitpoints / FULL_WIDTH_HITPOINTS);
}

short calculateRainSpeed(
  const short _7kaaCalculation
) {
  return _7kaaCalculation / 4;
}

char calculateRockRemainingDelay(
  const char _7kaaCalculation
) {
  return _7kaaCalculation * 3;
}

char* calculateTerrainBitmap(
  const short terrainId,
  const int x,
  const int y
) {
  return terrain_res[terrainId]->get_bitmap(
    misc.get_time() / MILLISECONDS_PER_STEP
    + x - y
  );
}

char calculateTownFlagNumber(
  const int townRecordNumber
) {
  constexpr auto STEP_COUNT = 4;

  return
    '1'
    + (char)(
      (SDL_GetTicks64() / MILLISECONDS_PER_STEP + townRecordNumber)
      % STEP_COUNT
    );
}

int calculateUnitHitbarWidth(
) {
  return ZOOM_LOC_WIDTH - 2;
}

int calculateUnitIconY(
  const int _7kaaCalculation
) {
  constexpr auto UNIT_HITBAR_HEIGHT = 4;
  constexpr auto GAP = 4;
  constexpr auto ICON_OFFSET = UNIT_HITBAR_HEIGHT + GAP;

  return _7kaaCalculation + ICON_OFFSET;
}

int calculateWorkerPortraitX(
  const int workerIndex
) {
  constexpr auto COLUMN_COUNT = 4;
  constexpr auto COLUMN_SIZE = 50;

  return
    (UserInterface::infoPaneContents().start.left + 2)
    + ((workerIndex % COLUMN_COUNT) * COLUMN_SIZE);
}

namespace Vga {

std::string checksumMismatchExtraMessage(
) {
  return format(_(
      /* TRANSLATORS: … Your config.txt file can be found here: <config
       * directory path and path separator>config.txt …
       * The name of the file—config.txt—does not change with language. */
      "Your config.txt settings do not match the host's."
      "\nYour config.txt file can be found here: %sconfig.txt"
      "\n(The path has been copied to your clipboard.)"
    ),
    Ambition::DirectoryPath::config().string().c_str()
  );
}

}

void copyVgaBufferToBuffer(
  const UserInterface::Rectangle& area,
  VgaBuf& from,
  VgaBuf& to
) {
  mouse.hide_area(
    area.start.left,
    area.start.top,
    area.end.left,
    area.end.top
  );

  IMGcopy(
    to.buf_ptr(),
    to.buf_pitch(),
    from.buf_ptr(),
    from.buf_pitch(),
    area.start.left,
    area.start.top,
    area.end.left,
    area.end.top
  );

  mouse.show_area();
}
void copyBackBufferToFront(
  const UserInterface::Rectangle& area
) {
  copyVgaBufferToBuffer(area, vga_back, vga_front);
}
void copyFrontBufferToBack(
  const UserInterface::Rectangle& area
) {
  copyVgaBufferToBuffer(area, vga_front, vga_back);
}

void delayFrame(
  const unsigned long long int deadlineSdlTicks64
) {
  constexpr unsigned long long int STANDARD_DELAY = 250;

  while (true) {
    if (SDL_PollEvent(nullptr)) {
      break;
    }
    if (sys.signal_exit_flag == 1) {
      break;
    }
    if (deadlineSdlTicks64 > 0
      && SDL_GetTicks64() >= deadlineSdlTicks64
    ) {
      break;
    }

    const auto ticksAvailable = deadlineSdlTicks64 - SDL_GetTicks64();
    SDL_WaitEventTimeout(nullptr, std::min(ticksAvailable, STANDARD_DELAY));

    audio.yield();
    if (remote.is_enable()
      && remote.poll_msg()
    ) {
      break;
    }
  }
}

int centreHitbar(
  const int left,
  const int maximumWidth,
  const int currentWidth
) {
  return left + (maximumWidth - currentWidth) / 2;
}

namespace {

UserInterface::Rectangle commanderPanel(
  const int top
) {
  constexpr auto PANEL_HEIGHT = 46;
  const auto infoPane = UserInterface::infoPaneContents();
  return {
    .start = { .left = infoPane.start.left, .top = top },
    .end = { .left = infoPane.end.left, .top = top + PANEL_HEIGHT },
  };
}

} // namespace

bool detectAbsentCommanderClick(
  FirmCamp* _7kaaFort,
  const int top
) {
  const auto commander = Building::absentCommander(_7kaaFort);
  if (!commander || !UserInterface::detectMouseClick(commanderPanel(top))) {
    return false;
  }

  if (commander->is_visible()) {
    power.reset_selection();
    commander->selected_flag = 1;
    unit_array.selected_recno = commander->sprite_recno;
    unit_array.selected_count = 1;
    world.go_loc(commander->next_x_loc(), commander->next_y_loc());
    return true;
  }

  /* Select the Ship or building that the commander is in. */
  short xLoc, yLoc;
  if (commander->get_cur_loc(xLoc, yLoc)) {
    constexpr auto SELECT = 1;
    world.go_loc(xLoc, yLoc, SELECT);
  }
  return true;
}

void displayAbsentCommander(
  FirmCamp* _7kaaFort,
  const int top,
  const int refreshFlag
) {
  static short shownRecordNumber = 0;

  const auto commander = Building::absentCommander(_7kaaFort);
  const short recordNumber = commander ? commander->sprite_recno : 0;
  const auto needsRepaint
    = refreshFlag == INFO_REPAINT || recordNumber != shownRecordNumber;
  shownRecordNumber = recordNumber;

  const auto panel = commanderPanel(top);
  if (needsRepaint) {
    UserInterface::drawPanel(panel);
  }
  if (!commander) {
    return;
  }

  const UserInterface::Pixel portrait = {
    .left = panel.start.left + 6,
    .top = panel.start.top + 4,
  };
  if (needsRepaint) {
    vga_front.put_bitmap(
      portrait.left,
      portrait.top,
      unit_res[commander->unit_id]->get_large_icon_ptr(commander->rank_id)
    );
    /* Darkened, as this is not somebody in the Fort. */
    vga_front.adjust_brightness(
      portrait.left,
      portrait.top,
      portrait.left + UNIT_LARGE_ICON_WIDTH - 1,
      portrait.top + UNIT_LARGE_ICON_HEIGHT - 1,
      -6
    );
  }

  constexpr auto WITHOUT_TITLE = 0;
  const auto absence = Loyalty::ofAbsence(commander);
  const std::array<std::string, 3> lines = {
    commander->unit_name(WITHOUT_TITLE),
    commander->unit_mode == UNIT_MODE_ON_SHIP ? _("On Ship")
      : commander->unit_mode == UNIT_MODE_OVERSEE ? _("In Seat")
      // TRANSLATORS: Where the commander of a Fort is, when outside.
      : _("Away"),
    absence ? Loyalty::describe(absence->mostUrgent()) : "",
  };
  constexpr auto LINE_HEIGHT = 14;
  for (std::size_t i = 0; i < lines.size(); i++) {
    /* This cuts off names that are too long, and clears what was there. */
    font_san.disp(
      portrait.left + UNIT_LARGE_ICON_WIDTH + 8,
      portrait.top + static_cast<int>(i) * LINE_HEIGHT,
      lines[i].c_str(),
      panel.end.left - 4
    );
  }

  UserInterface::Tooltip::attach(panel, [commander]() {
    auto content = Loyalty::absenceTooltip(commander);
    if (content.empty()) {
      content.title(commander->unit_name());
    } else {
      content.separator();
    }
    content.text(_("Click to go to the commander who left this Fort."));
    return content;
  });
}

void displayAssassinationConfirmationMenu(
  const int refreshFlag,
  const ::Spy* _7kaaSpy,
  const Firm* _7kaaFirm,
  ::Unit* target
) {
  if (refreshFlag != INFO_REPAINT) {
    return;
  }

  const auto titleArea = UserInterface::infoPaneContents().internal(
    {
      .width = UserInterface::infoPaneContents().width(),
      .height = 19,
    }
  );

  UserInterface::drawPanel(titleArea);
  UserInterface::printText(
    font_san,
    _("Assassinate"),
    titleArea,
    UserInterface::Clear::None,
    UserInterface::HorizontalAlignment::Centre,
    UserInterface::VerticalAlignment::Centre
  );

  const auto panelArea
    = UserInterface::infoPaneContents()
    .inner(0, 22, 0, 0)
    .internal(
      {
        .width = UserInterface::infoPaneContents().width(),
        .height = 46,
      }
    );

  UserInterface::drawPanel(panelArea);

  const auto bitmap
    = unit_res[target->unit_id]->get_large_icon_ptr(target->rank_id);
  const auto bitmapSize = UserInterface::bitmapSize(bitmap);

  const auto bitmapArea = panelArea.inner(6, 4);

  vga_front.put_bitmap(bitmapArea.start.left, bitmapArea.start.top, bitmap);

  const auto textArea = panelArea.inner(12 + bitmapSize.width, 4, 0, 0);

  UserInterface::printText(font_san, target->unit_name(), textArea);
  UserInterface::printText(
    font_san,
    format(_("Hit Points: %.0f"), target->hit_points),
    textArea.inner(0, 20)
  );
  printAssasinationEstimate(_7kaaSpy, _7kaaFirm, target);

  Spy::assassinationButton.paint(
    UserInterface::assassinationButton().start.left,
    UserInterface::assassinationButton().start.top,
    'A',
    "ASSASSIN"
  );
  _7kaaAmbitionInterface::Draw::buttonKeybind(
    _7kaaAmbitionInterface::Input::getKeyEvent(
      _7kaaAmbitionInterface::Input::Action::Common_Confirm
    ),
    Spy::assassinationButton
  );

  Spy::cancelButton.paint(
    UserInterface::cancelButton().start.left,
    UserInterface::cancelButton().start.top,
    'A',
    "PREVMENU"
  );
  _7kaaAmbitionInterface::Draw::buttonKeybind(
    _7kaaAmbitionInterface::Input::getKeyEvent(
      _7kaaAmbitionInterface::Input::Action::Common_Cancel
    ),
    Spy::cancelButton
  );
}

void displayGameSpeed(
  int speed
) {
  const auto savedUseBackBuffer = vga.use_back_buf;

  vga.use_front();

  String str = _("Speed: ");
  if (speed == 0) {
    str += _("PAUSED");
  } else if (speed == 99) {
    str += _("UNLIMITED");
  } else {
    str += speed / 3;
  }
  switch (speed % 3) {
  case 1:
    str += ".3";
    break;
  case 2:
    str += ".7";
    break;
  }

  /* It would cover the heading of a report. */
  if (sys.view_mode == MODE_NORMAL) {
    font_news.right_put(
      ZOOM_X2 - 4,
      ZOOM_Y1 + 4,
      str
    );
  }

  if (speed == 0) {
    font_news.center_put(
      ZOOM_X1,
      ZOOM_Y1,
      ZOOM_X2,
      ZOOM_Y2,
      _("GAME IS PAUSED")
    );
  }

  if (savedUseBackBuffer) {
    vga.use_back();
  }
}

namespace {

struct HostileBadge {
  int nationRecno;
  UserInterface::Rectangle area;
};

/** Shows how many of the player's places need attention; a click selects the
 * next one. */
struct AttentionBadge {
  UserInterface::Rectangle area;
  std::string text;
  const char* title;
  const char* description;
  /** The places by name, each with a value. */
  std::vector<std::pair<std::string, std::string>> list;
  /** Whether to stand out like the war badge. */
  bool urgent {false};
  void (*selectNext)();
};

struct WarAlertHudLayout {
  std::vector<HostileBadge> badges;
  UserInterface::Rectangle labelArea {};
  bool hasLabel {false};
  std::vector<AttentionBadge> attentionBadges;
  std::optional<Control::MajorEventAlert> alert;
  UserInterface::Rectangle bannerArea {};
  std::string bannerHint;
  bool bannerCanGo {false};
};

bool nationHasDiplomaticContact(
  const int nationRecno
) {
  if (!nation_array.player_recno
    || nationRecno < 1
    || nationRecno > nation_array.size()
    || nation_array.is_deleted(nationRecno)
  ) {
    return false;
  }

  return nation_array[nation_array.player_recno]
    ->get_relation(nationRecno)->has_contact != 0;
}

/** The player's Towns that are about to rebel, the first to rebel first. */
std::vector<Loyalty::Rebellion> townsAboutToRebel(
) {
  /* Long enough for a General to come back from anywhere on the map. */
  constexpr auto DAYS_TO_WARN = 90;

  /* Looking ahead takes some time, so do not do it for every frame. */
  constexpr auto MILLISECONDS_KEPT = 250;
  static std::vector<Loyalty::Rebellion> rebellions;
  static std::uint64_t keptUntilTicks = 0;

  const auto now = SDL_GetTicks64();
  if (now >= keptUntilTicks) {
    rebellions = Loyalty::imminentRebellions(
      nation_array.player_recno,
      DAYS_TO_WARN
    );
    keptUntilTicks = now + MILLISECONDS_KEPT;
  }

  std::erase_if(rebellions, [](const Loyalty::Rebellion& rebellion) {
    const auto recordNumber = rebellion._7kaaTownRecordNumber;
    return town_array.is_deleted(recordNumber)
      || town_array[recordNumber]->nation_recno != nation_array.player_recno;
  });
  return rebellions;
}

void selectNextTownAboutToRebel(
) {
  const auto rebellions = townsAboutToRebel();
  if (rebellions.empty()) {
    return;
  }

  const auto selected = std::ranges::find(
    rebellions,
    town_array.selected_recno,
    &Loyalty::Rebellion::_7kaaTownRecordNumber
  );
  const auto next
    = selected == rebellions.end() || std::next(selected) == rebellions.end()
    ? rebellions.begin()
    : std::next(selected);
  const auto recordNumber = next->_7kaaTownRecordNumber;
  const auto town = town_array[recordNumber];

  power.reset_selection();
  town_array.selected_recno = recordNumber;
  world.go_loc(town->center_x, town->center_y);
}

/** The badges to show, from right to left, without their areas. */
std::vector<AttentionBadge> neededAttentionBadges(
) {
  std::vector<AttentionBadge> badges;

  const auto rebellions = townsAboutToRebel();
  if (!rebellions.empty()) {
    AttentionBadge badge = {
      .area = {},
      // TRANSLATORS: The number of the player's Towns that are about to rebel.
      // Space is limited.
      .text = format(_("Unrest: %d"), static_cast<int>(rebellions.size())),
      .title = _("Towns about to rebel"),
      .description = _("If nothing changes, these Towns will rebel."),
      .list = {},
      .urgent = true,
      .selectNext = &selectNextTownAboutToRebel,
    };
    for (const auto& rebellion : rebellions) {
      badge.list.emplace_back(
        town_array[rebellion._7kaaTownRecordNumber]->town_name(),
        format(ngettext("%d day", "%d days", rebellion.days), rebellion.days)
      );
    }
    badges.push_back(badge);
  }

  const auto fullTownCount = town_array.count_full(nation_array.player_recno);
  if (fullTownCount > 0) {
    badges.push_back({
      .area = {},
      // TRANSLATORS: The number of the player's Towns that have reached their
      // maximum population.  Space is limited.
      .text = format(_("Full Towns: %d"), fullTownCount),
      .title = _("Full Towns"),
      .description = _("These Towns have reached their maximum population."),
      .list = {},
      .selectNext = []() {
        town_array.disp_next_full(nation_array.player_recno);
      },
    });
  }

  const auto exhaustedMineCount
    = firm_array.count_exhausted_mine(nation_array.player_recno);
  if (exhaustedMineCount > 0) {
    badges.push_back({
      .area = {},
      // TRANSLATORS: The number of the player's Mines that have used up their
      // deposits.  Space is limited.
      .text = format(_("Exhausted Mines: %d"), exhaustedMineCount),
      .title = _("Exhausted Mines"),
      .description = _("These Mines have used up their deposits."),
      .list = {},
      .selectNext = []() {
        firm_array.disp_next_exhausted_mine(nation_array.player_recno);
      },
    });
  }

  const auto emptyCaravanCount = Trade::emptyCaravanCount();
  if (emptyCaravanCount > 0) {
    badges.push_back({
      .area = {},
      // TRANSLATORS: The number of the player's Caravans that have been
      // travelling without loading or unloading any goods.  Space is limited.
      .text = format(_("Empty Caravans: %d"), emptyCaravanCount),
      .title = _("Empty Caravans"),
      .description = _("These Caravans loaded and unloaded nothing at their last stops. Their routes need a change."),
      .list = {},
      .selectNext = &Trade::selectNextEmptyCaravan,
    });
  }

  return badges;
}

WarAlertHudLayout buildWarAlertHudLayout(
) {
  WarAlertHudLayout layout;

  if (sys.view_mode != MODE_NORMAL
    || in_game_menu.is_active()
    || option_menu.is_active()
    || !nation_array.player_recno
  ) {
    return layout;
  }

  Nation* playerNation = nation_array[nation_array.player_recno];

  std::vector<int> hostileNations;
  for (int i = 1; i <= nation_array.size(); i++) {
    if (i == nation_array.player_recno || nation_array.is_deleted(i)) {
      continue;
    }
    if (playerNation->get_relation_status(i) == NATION_HOSTILE) {
      hostileNations.push_back(i);
    }
  }

  constexpr auto BADGE_WIDTH = 20;
  constexpr auto BADGE_HEIGHT = 18;
  constexpr auto BADGE_GAP = 3;
  constexpr auto BADGES_TOP = 22;

  int rightEdge = ZOOM_X2 - 4;
  const int top = ZOOM_Y1 + BADGES_TOP;
  int badgesLeft = ZOOM_X2;

  if (!hostileNations.empty()) {
    layout.badges.reserve(hostileNations.size());
    for (auto it = hostileNations.rbegin(); it != hostileNations.rend(); ++it) {
      const int left = rightEdge - BADGE_WIDTH + 1;
      layout.badges.push_back({
        .nationRecno = *it,
        .area = {
          .start = { .left = left, .top = top },
          .end = { .left = rightEdge, .top = top + BADGE_HEIGHT - 1 },
        },
      });
      badgesLeft = left;
      rightEdge = left - BADGE_GAP - 1;
    }

    const auto labelText = format(_("War: %d"), static_cast<int>(hostileNations.size()));
    const int labelWidth = font_news.text_width(labelText.c_str()) + 10;
    const int labelLeft = rightEdge - labelWidth + 1;
    layout.labelArea = {
      .start = { .left = labelLeft, .top = top },
      .end = { .left = rightEdge, .top = top + BADGE_HEIGHT - 1 },
    };
    layout.hasLabel = true;
    badgesLeft = labelLeft;
    rightEdge = labelLeft - BADGE_GAP - 1;
  }

  layout.attentionBadges = neededAttentionBadges();
  int badgeTop = top;
  for (auto& badge : layout.attentionBadges) {
    const int width = font_news.text_width(badge.text.c_str()) + 10;
    if (rightEdge - width + 1 < ZOOM_X1 + 4) {
      /* No room left on this line. */
      badgeTop += BADGE_HEIGHT + BADGE_GAP;
      rightEdge = ZOOM_X2 - 4;
    }
    const int left = rightEdge - width + 1;
    badge.area = {
      .start = { .left = left, .top = badgeTop },
      .end = { .left = rightEdge, .top = badgeTop + BADGE_HEIGHT - 1 },
    };
    badgesLeft = std::min(badgesLeft, left);
    rightEdge = left - BADGE_GAP - 1;
  }

  layout.alert = Control::currentMajorEventAlert();
  if (layout.alert) {
    const auto& alert = *layout.alert;
    layout.bannerCanGo = (alert.targetXLoc >= 0 && alert.targetYLoc >= 0)
      || (alert.nationRecno > 0 && nationHasDiplomaticContact(alert.nationRecno));

    if (alert.isAutoPaused) {
      layout.bannerHint = layout.bannerCanGo
        ? _("Click: Go  |  Right-click: Dismiss  |  Space: Resume")
        : _("Right-click: Dismiss  |  Space: Resume");
    } else {
      layout.bannerHint = layout.bannerCanGo
        ? _("Click: Go  |  Right-click: Dismiss")
        : _("Right-click: Dismiss");
    }

    const int maxWidth = (ZOOM_X2 - ZOOM_X1) - 24;
    const int textWidth = std::max(
      font_news.text_width(alert.message.c_str()),
      font_news.text_width(layout.bannerHint.c_str())
    );
    const int bannerWidth = std::min(maxWidth, textWidth + 24);
    const int lineHeight = font_news.height() + 3;
    const int bannerHeight = lineHeight * 2 + 12;

    const int bannerLeft = ZOOM_X1 + ((ZOOM_X2 - ZOOM_X1 + 1) - bannerWidth) / 2;
    int bannerTop = (alert.isAutoPaused && ::config.frame_speed == 0)
      ? (ZOOM_Y1 + ZOOM_Y2) / 2 + 22
      : ZOOM_Y1 + 24;

    if (!(alert.isAutoPaused && ::config.frame_speed == 0)
      && (layout.hasLabel || !layout.attentionBadges.empty())
      && bannerLeft + bannerWidth - 1 + 8 > badgesLeft
    ) {
      bannerTop = ZOOM_Y1 + 46 + (badgeTop - top);
    }

    layout.bannerArea = {
      .start = { .left = bannerLeft, .top = bannerTop },
      .end = {
        .left = bannerLeft + bannerWidth - 1,
        .top = bannerTop + bannerHeight - 1,
      },
    };
  }

  return layout;
}

UserInterface::Tooltip::Content hostileBadgeTooltip(
  const int nationRecno
) {
  using UserInterface::Tooltip::Content;
  using UserInterface::Tooltip::Tone;

  Content content;
  if (!nation_array.player_recno
    || nation_array.is_deleted(nationRecno)
  ) {
    return content;
  }

  Nation* enemyNation = nation_array[nationRecno];
  NationRelation* relation
    = nation_array[nation_array.player_recno]->get_relation(nationRecno);
  const int daysAtWar = std::max(0, info.game_date - relation->last_change_status_date);

  content.title(enemyNation->nation_name());
  content.value(_("Status"), _("At War"), Tone::Negative);
  content.value(
    _("Since"),
    date.date_str(relation->last_change_status_date, 1)
  );
  content.value(_("Duration"), format(_("%d days"), daysAtWar));
  content.separator();
  content.text(
    relation->has_contact
      ? _("Click to open Diplomacy.")
      : _("No diplomatic contact yet."),
    Tone::Subdued
  );

  return content;
}

UserInterface::Tooltip::Content attentionBadgeTooltip(
  const AttentionBadge& badge
) {
  using UserInterface::Tooltip::Content;
  using UserInterface::Tooltip::Tone;

  Content content;
  content.title(badge.title);
  content.text(badge.description);

  constexpr std::size_t MAXIMUM_LINES = 12;
  const auto lineCount = std::min(badge.list.size(), MAXIMUM_LINES);
  for (std::size_t i = 0; i < lineCount; i++) {
    const auto& [name, value] = badge.list[i];
    content.value(name, value, Tone::Negative);
  }
  if (const int rest = badge.list.size() - lineCount) {
    content.text(
      format(ngettext("And %d more", "And %d more", rest), rest),
      Tone::Subdued
    );
  }
  content.separator();
  content.text(_("Click to select the next one."), Tone::Subdued);

  return content;
}

} // namespace

bool detectWarAlertHudClick(
) {
  const auto layout = buildWarAlertHudLayout();

  /* Count every click, as quickly clicking through the places would otherwise
   * be seen as double clicks, and select whatever is behind the badge. */
  for (const auto& badge : layout.attentionBadges) {
    if (mouse.any_click(
        badge.area.start.left,
        badge.area.start.top,
        badge.area.end.left,
        badge.area.end.top
      )
    ) {
      badge.selectNext();
      return true;
    }
  }

  for (const auto& badge : layout.badges) {
    if (mouse.single_click(
        badge.area.start.left,
        badge.area.start.top,
        badge.area.end.left,
        badge.area.end.top
      )
    ) {
      Control::clearHostileNationFlash(badge.nationRecno);
      if (nationHasDiplomaticContact(badge.nationRecno)) {
        info.view_nation_diplomacy(badge.nationRecno);
      }
      return true;
    }
  }

  if (layout.alert) {
    const auto& area = layout.bannerArea;
    if (mouse.single_click(
        area.start.left,
        area.start.top,
        area.end.left,
        area.end.top,
        RIGHT_BUTTON
      )
    ) {
      Control::dismissMajorEventAlert();
      return true;
    }

    if (mouse.single_click(
        area.start.left,
        area.start.top,
        area.end.left,
        area.end.top
      )
    ) {
      const auto alert = *layout.alert;
      Control::dismissMajorEventAlert();
      if (alert.targetXLoc >= 0 && alert.targetYLoc >= 0) {
        world.go_loc(alert.targetXLoc, alert.targetYLoc, 1);
      } else if (alert.nationRecno > 0) {
        Control::clearHostileNationFlash(alert.nationRecno);
        if (nationHasDiplomaticContact(alert.nationRecno)) {
          info.view_nation_diplomacy(alert.nationRecno);
        }
      }
      return true;
    }
  }

  return false;
}

void displayWarAlertHud(
) {
  const auto layout = buildWarAlertHudLayout();
  if (!layout.hasLabel && layout.attentionBadges.empty() && !layout.alert) {
    return;
  }

  const auto savedUseBackBuffer = vga.use_back_buf;
  vga.use_front();

  const bool flashOn = ((SDL_GetTicks64() / 300ULL) % 2ULL) == 0ULL;

  if (layout.hasLabel) {
    const auto labelText = format(
      _("War: %d"),
      static_cast<int>(layout.badges.size())
    );
    vga_front.bar(
      layout.labelArea.start.left,
      layout.labelArea.start.top,
      layout.labelArea.end.left,
      layout.labelArea.end.top,
      VGA_RED + 3
    );
    vga_front.rect(
      layout.labelArea.start.left,
      layout.labelArea.start.top,
      layout.labelArea.end.left,
      layout.labelArea.end.top,
      1,
      V_RED
    );
    font_news.center_put(
      layout.labelArea.start.left,
      layout.labelArea.start.top,
      layout.labelArea.end.left,
      layout.labelArea.end.top,
      labelText.c_str()
    );

    for (const auto& badge : layout.badges) {
      const auto& area = badge.area;
      const bool flashing = Control::isHostileNationFlashing(badge.nationRecno);
      const char borderColour = (flashing && flashOn) ? V_YELLOW : V_RED;

      vga_front.bar(
        area.start.left,
        area.start.top,
        area.end.left,
        area.end.top,
        V_BLACK
      );
      vga_front.rect(
        area.start.left,
        area.start.top,
        area.end.left,
        area.end.top,
        2,
        borderColour
      );

      if (!nation_array.is_deleted(badge.nationRecno)) {
        const auto swatchColour = nation_array[badge.nationRecno]->nation_color;
        vga_front.bar(
          area.start.left + 3,
          area.start.top + 3,
          area.end.left - 3,
          area.end.top - 3,
          swatchColour
        );
        vga_front.rect(
          area.start.left + 3,
          area.start.top + 3,
          area.end.left - 3,
          area.end.top - 3,
          1,
          V_BLACK
        );
      }

      const int nationRecno = badge.nationRecno;
      UserInterface::Tooltip::attach(
        area,
        [nationRecno]() { return hostileBadgeTooltip(nationRecno); }
      );
    }
  }

  for (const auto& badge : layout.attentionBadges) {
    const auto& area = badge.area;
    vga_front.bar(
      area.start.left,
      area.start.top,
      area.end.left,
      area.end.top,
      badge.urgent ? VGA_RED + 3 : VGA_DARK_BLUE + 3
    );
    vga_front.rect(
      area.start.left,
      area.start.top,
      area.end.left,
      area.end.top,
      1,
      badge.urgent ? V_RED : V_LIGHT_BLUE
    );
    font_news.center_put(
      area.start.left,
      area.start.top,
      area.end.left,
      area.end.top,
      badge.text.c_str()
    );

    UserInterface::Tooltip::attach(area, [&badge]() {
      return attentionBadgeTooltip(badge);
    });
  }

  if (layout.alert) {
    const auto& area = layout.bannerArea;
    const char borderColour = flashOn ? V_YELLOW : V_RED;
    vga_front.bar(
      area.start.left,
      area.start.top,
      area.end.left,
      area.end.top,
      VGA_RED + 3
    );
    vga_front.rect(
      area.start.left,
      area.start.top,
      area.end.left,
      area.end.top,
      2,
      borderColour
    );

    const int lineHeight = font_news.height() + 3;
    const int messageTop = area.start.top + 6;
    font_news.center_put(
      area.start.left + 8,
      messageTop,
      area.end.left - 8,
      messageTop + font_news.height(),
      layout.alert->message.c_str()
    );
    font_news.center_put(
      area.start.left + 8,
      messageTop + lineHeight,
      area.end.left - 8,
      messageTop + lineHeight + font_news.height(),
      layout.bannerHint.c_str()
    );
  }

  if (savedUseBackBuffer) {
    vga.use_back();
  }
}

void displayInnGuestDetailsStayingInformation(
  const InnUnit* _7kaaInnGuest,
  const int top,
  const int refreshFlag
) {
  const auto fieldArea = UserInterface::Rectangle::fromPixel(
    {
      .left = UserInterface::infoPaneContents().inner(4).start.left,
      .top = top,
    },
    {
      .width = 190,
      .height = 16,
    }
  );

  font_san.field(
    fieldArea.start.left,
    fieldArea.start.top,
    _("Status"),
    fieldArea.inner(100, 0, 0, 0).start.left,
    _7kaaInnGuest->stay_count <= 2 ? _("Leaving soon") : _("Enjoying stay"),
    fieldArea.end.left,
    refreshFlag
  );
}

void displayInnGuestLeavingSoonMark(
  const InnUnit* _7kaaInnGuest,
  const int top
) {
  constexpr auto STAY_CYCLE_LOW_THRESHOLD = 2;

  if (_7kaaInnGuest->stay_count <= STAY_CYCLE_LOW_THRESHOLD) {
    const auto textArea = UserInterface::Rectangle::fromPixel(
      {
        .left = VideoLayout::sidebarOffset() + 750,
        .top = top + 2,
      },
      {
        .width = 20,
        .height = 20,
      }
    );
    Ambition::UserInterface::printText(
      font_san,
      _("*"),
      textArea,
      Ambition::UserInterface::Clear::None,
      Ambition::UserInterface::HorizontalAlignment::Right
    );
  }
}

namespace Vga {

void displayLobbyChat(
  const std::vector<Remote::LobbyChatMessage>& messages,
  const int linesToSkip
) {
  assume(linesToSkip >= 0);

  using namespace UserInterface::Multiplayer::GameSetup;

  auto textArea = Chat::HISTORY_TEXT_AREA;
  copyBackBufferToFront(textArea);

  const auto linesThatFit = UserInterface::linesOfTextWithin(
    Chat::FONT,
    Chat::HISTORY_TEXT_AREA,
    Chat::HISTORY_TEXT_LINE_SPACING
  );

  auto linesSkipped = 0;
  auto linesPrinted = 0u;
  for (const auto& message : messages) {
    auto text = message.sender;
    if (Remote::senderHasTimestamp(message.sender)) {
      text = std::format(
        "[{:%R}]",
        Remote::extractSenderTimestamp(message.sender)
      ) + text.substr(7);
    }

    if (Remote::senderHasTimestamp(message.sender)
      && Remote::messageIsPlayerNotification(message.sender, message.contents)
    ) {
      text += " ";
      text += _(message.contents.c_str());
    } else {
      text += ": " + message.contents;
    }

    if (linesSkipped + static_cast<int>(message.lineCount) > linesToSkip) {
      const auto skip = std::max(0, linesToSkip - linesSkipped);
      UserInterface::printParagraph(
        Chat::FONT,
        text,
        textArea,
        Chat::HISTORY_TEXT_LINE_SPACING,
        UserInterface::Clear::None,
        UserInterface::HorizontalAlignment::Left,
        UserInterface::VerticalAlignment::Top,
        skip
      );

      assume(Chat::FONT.line_count - skip >= 0);
      linesPrinted += Chat::FONT.line_count - skip;
      if (linesPrinted >= linesThatFit) {
        break;
      }

      textArea = Chat::HISTORY_TEXT_AREA.inner({
        .top = static_cast<unsigned int>(
          (Chat::FONT.next_text_y
            - Chat::FONT.font_height
            - Chat::HISTORY_TEXT_LINE_SPACING
          ) - Chat::HISTORY_TEXT_AREA.start.top
        ),
      });
    }

    linesSkipped += message.lineCount;
  }
}

} // namespace Ambition::Vga

void displayStealReportsConfirmationMenu(
  const int refreshFlag,
  const ::Spy* _7kaaSpy,
  const int report
) {
  if (refreshFlag != INFO_REPAINT) {
    return;
  }

  const auto titleArea = UserInterface::infoPaneContents().internal(
    {
      .width = UserInterface::infoPaneContents().width(),
      .height = 19,
    }
  );

  UserInterface::drawPanel(titleArea);
  UserInterface::printText(
    font_san,
    _("Steal Reports"),
    titleArea,
    UserInterface::Clear::None,
    UserInterface::HorizontalAlignment::Centre,
    UserInterface::VerticalAlignment::Centre
  );

  const auto panelArea
    = UserInterface::infoPaneContents()
    .inner(0, 22, 0, 0)
    .internal(
      {
        .width = UserInterface::infoPaneContents().width(),
        .height = 19,
      }
    );

  UserInterface::drawPanel(panelArea);

  const auto textArea = panelArea.inner(4);

  constexpr const char* REPORT_NAMES[] = {
    "Kingdoms Report",
    "Villages Report",
    "Economy Report",
    "Trade Report",
    "Military Report",
    "Technology Report",
    "Espionage Report",
  };

  UserInterface::printText(font_san, _(REPORT_NAMES[report]), textArea);
  printStealReportsEstimate(_7kaaSpy, report);

  Spy::stealReportsButton.paint(
    UserInterface::assassinationButton().start.left,
    UserInterface::assassinationButton().start.top,
    'A',
    "VSECRET"
  );
  _7kaaAmbitionInterface::Draw::buttonKeybind(
    _7kaaAmbitionInterface::Input::getKeyEvent(
      _7kaaAmbitionInterface::Input::Action::Common_Confirm
    ),
    Spy::stealReportsButton
  );

  Spy::cancelButton.paint(
    UserInterface::cancelButton().start.left,
    UserInterface::cancelButton().start.top,
    'A',
    "PREVMENU"
  );
  _7kaaAmbitionInterface::Draw::buttonKeybind(
    _7kaaAmbitionInterface::Input::getKeyEvent(
      _7kaaAmbitionInterface::Input::Action::Common_Cancel
    ),
    Spy::cancelButton
  );
}

void displayTownQualityOfLife(
  Town* town,
  const int refreshFlag,
  const int displayTop
) {
  // Only show for the town's owner.
  if (town->nation_recno != nation_array.player_recno) {
    return;
  }

  if (refreshFlag == INFO_REPAINT) {
    vga_util.d3_panel_up(
      UserInterface::infoPaneContents().start.left,
      displayTop,
      UserInterface::infoPaneContents().end.left,
      displayTop + 21
    );
  }

  const auto goodsDemand
    = town->jobless_population * PEASANT_GOODS_MONTH_DEMAND
    + town->worker_population() * WORKER_GOODS_MONTH_DEMAND;

  const auto value = format(
    "%d%%/%.1f",
    town->quality_of_life,
    goodsDemand
  );

  font_san.field(
    UserInterface::infoPaneContents().start.left + 2,
    displayTop + 2,
    _("Goods supplied"),
    UserInterface::infoPaneContents().start.left + 112,
    value.c_str(),
    UserInterface::infoPaneContents().end.left - 2,
    refreshFlag
  );

  UserInterface::Tooltip::attach(
    {
      .start = {
        .left = UserInterface::infoPaneContents().start.left,
        .top = displayTop,
      },
      .end = {
        .left = UserInterface::infoPaneContents().end.left,
        .top = displayTop + 21,
      },
    },
    [town]() { return QualityOfLife::tooltip(town); }
  );
}

void displayUnitContribution(
  ::Unit* unit,
  const int x,
  const int y
) {
   if (unit->rank_id == RANK_KING
       || unit->is_civilian()
   ) {
     return;
   }

   const auto formatString = unit->is_own_spy() ? "%'.1f" : "%'.1f/$%'d";
   String str = format(
     formatString,
     unit->nation_contribution / 2.0,
     unit->total_reward
   ).c_str();

   font_san.field(
     x,
     y,
     "_UNUSED",
     x + 92,
     str,
     UserInterface::infoPaneContents().end.left - 2,
     INFO_SPECIAL
   );
}

namespace Vga {

bool drawBuildingInformationPanel(
  const Firm* _7kaaFirm
) {
  if (!shouldDrawBuildingInformationPanel(_7kaaFirm)) {
    return false;
  }

  std::vector<std::string> lines;

  if (_7kaaFirm->firm_id == FIRM_MONSTER) {
    const auto _7kaaFryhtanLair = dynamic_cast<const FirmMonster*>(_7kaaFirm);
    assume(_7kaaFryhtanLair);

    lines.push_back(_7kaaFryhtanLair->firm_name());
    lines.push_back(
      format(_("Level: %d"), monster_res[_7kaaFryhtanLair->monster_id]->level)
    );
  }

  if (_7kaaFirm->should_show_info()) {
    static const auto RESOURCE_NAMES = std::array{
      // TRANSLATORS: The short form of Clay.  Used when space is limited.
      _("Cl"),
      // TRANSLATORS: The short form of Copper.  Used when space is limited.
      _("Co"),
      // TRANSLATORS: The short form of Iron.  Used when space is limited.
      _("Ir"),
    };

    switch (_7kaaFirm->firm_id) {
    case FIRM_BASE: {
      const auto _7kaaSeatOfPower = dynamic_cast<const FirmBase*>(_7kaaFirm);
      assume(_7kaaSeatOfPower);
      lines.push_back(
        _(unit_res[god_res[_7kaaSeatOfPower->god_id]->unit_id]->name)
      );
      if (_7kaaFirm->overseer_recno) {
        lines.push_back(
          format(
            "%s: %d",
            _("Leadership"),
            unit_array[_7kaaFirm->overseer_recno]->skill.skill_level
          )
        );
      } else {
        lines.push_back(_("No general"));
      }
      break;
    }

    case FIRM_CAMP:
      if (_7kaaFirm->overseer_recno) {
        lines.push_back(
          format(
            // TRANSLATORS: Short form of Leadership, with the value following.
            _("Ldr: %d"),
            unit_array[_7kaaFirm->overseer_recno]->skill.skill_level
          )
        );
      } else {
        lines.push_back(_("No general"));
      }
      break;

    case FIRM_MONSTER: {
      const auto _7kaaFryhtanLair = dynamic_cast<const FirmMonster*>(_7kaaFirm);
      assume(_7kaaFryhtanLair);

      lines.push_back(
        format(_("Ordos: %d"), _7kaaFryhtanLair->monster_general_count)
      );
      break;
    }

    case FIRM_FACTORY: {
      const auto _7kaaFactory = dynamic_cast<const FirmFactory*>(_7kaaFirm);
      assume(_7kaaFactory);
      lines.push_back(
        format(
          "%s: %'.0f/%'.0f",
          RESOURCE_NAMES[_7kaaFactory->product_raw_id - 1],
          std::floor(_7kaaFactory->stock_qty),
          std::floor(_7kaaFactory->raw_stock_qty)
        )
      );
      break;
    }

    case FIRM_MINE: {
      const auto _7kaaMine = dynamic_cast<const FirmMine*>(_7kaaFirm);
      assume(_7kaaMine);
      if (_7kaaMine->raw_id > 0) {
        lines.push_back(
          format(
            "%s: %'.0f",
            RESOURCE_NAMES[_7kaaMine->raw_id - 1],
            std::floor(_7kaaMine->reserve_qty)
          )
        );
      } else {
        // TRANSLATORS: Short form of "no resources".
        lines.push_back(_("No res"));
      }
      break;
    }

    case FIRM_WAR_FACTORY: {
      const auto _7kaaWarFactory = dynamic_cast<const FirmWar*>(_7kaaFirm);
      assume(_7kaaWarFactory);

      if (_7kaaWarFactory->build_unit_id) {
        lines.push_back(_(unit_res[_7kaaWarFactory->build_unit_id]->name));
      } else {
        lines.push_back(_("Idle"));
      }
      break;
    }
    }

    switch (_7kaaFirm->firm_id) {
    case FIRM_BASE:
    case FIRM_FACTORY:
    case FIRM_MINE:
    case FIRM_WAR_FACTORY:
      lines.push_back(
        format(
          // TRANSLATORS: Short form of "<number> workers (<average skill>)".
          ngettext("%d wrk (%d)", "%d wrk (%d)", _7kaaFirm->worker_count),
          _7kaaFirm->worker_count,
          _7kaaFirm->average_worker_skill()
        )
      );
      break;

    case FIRM_RESEARCH:
      /* Towers of Science are narrow, so there isn't as much room for the
       * panel, so we split the worker count and average skill over two
       * lines. */
      lines.push_back(
        format(
          // TRANSLATORS: Short form of "<number> workers".
          ngettext("%d wrk", "%d wrk", _7kaaFirm->worker_count),
          _7kaaFirm->worker_count
        )
      );
      lines.push_back(format("(%d)", _7kaaFirm->average_worker_skill()));
      break;

    case FIRM_CAMP: {
      const auto _7kaaCamp = dynamic_cast<const FirmCamp*>(_7kaaFirm);
      assume(_7kaaCamp);
      lines.push_back(
        format(
          // TRANSLATORS: Short form of "<number> soldiers (<combined combat
          // rating>)".
          ngettext("%d sld (%.0f)", "%d sld (%.0f)", _7kaaCamp->worker_count),
          _7kaaCamp->worker_count,
          _7kaaCamp->total_combat_level() / 10.0
        )
      );
      break;
    }

    case FIRM_INN: {
      const auto _7kaaInn = dynamic_cast<const FirmInn*>(_7kaaFirm);
      assume(_7kaaInn);
      if (Inn::competingInnCount(_7kaaInn)) {
        /* TRANSLATORS: Indicator on the building information panel for an Inn
         * to indicate that this Inn is too close to another Inn, and so will
         * have fewer mercenaries.  There is less room here than next to the
         * name. */
        lines.push_back(pgettext("standard_panel", "(too close)"));
      }
      lines.push_back(
        format(
          ngettext("%d guest", "%d guests", _7kaaInn->inn_unit_count),
          _7kaaInn->inn_unit_count
        )
      );
      break;
    }

    case FIRM_HARBOR: {
      const auto _7kaaHarbour = dynamic_cast<const FirmHarbor*>(_7kaaFirm);
      assume(_7kaaHarbour);
      lines.push_back(
        format(
          _("Ships: %d/%d"),
          _7kaaHarbour->ship_count + (_7kaaHarbour->build_unit_id ? 1 : 0),
          MAX_SHIP_IN_HARBOR
        )
      );
      break;
    }

    case FIRM_MONSTER:
    case FIRM_MARKET:
      /* Markets should show when trade is allowed, which is handled below. */
      break;

    default:
      assume(false, "firmId is an unknown value");
    }
  }

  if (_7kaaFirm->firm_id == FIRM_MARKET
    && (_7kaaFirm->own_firm()
      || nation_array[_7kaaFirm->nation_recno]->get_relation(
        nation_array.player_recno
      )->trade_treaty)
  ) {
    static const auto GOOD_NAMES = std::array{
      // TRANSLATORS: The short form of Raw Clay.  Used when space is limited.
      _("Raw Cl"),
      // TRANSLATORS: The short form of Raw Copper.  Used when space is limited.
      _("Raw Co"),
      // TRANSLATORS: The short form of Raw Iron.  Used when space is limited.
      _("Raw Ir"),
      _("Clay"),
      _("Copper"),
      _("Iron"),
    };

    const auto _7kaaMarket = dynamic_cast<const FirmMarket*>(_7kaaFirm);
    assume(_7kaaMarket);

    for (const auto& marketGoods : _7kaaMarket->market_goods_array) {
      if (!marketGoods.raw_id && !marketGoods.product_raw_id) {
        continue;
      }

      lines.push_back(
        format(
          "%s: %'.0f",
          GOOD_NAMES[(marketGoods.raw_id ?: marketGoods.product_raw_id + MAX_RAW) - 1],
          std::floor(marketGoods.stock_qty)
        )
      );
    }

    if (lines.empty()) {
      lines.push_back(_("Empty"));
    }
  }

  if (::config.disp_spy_sign && _7kaaFirm->player_spy_count > 0) {
    const auto generalIsSpy
      = _7kaaFirm->overseer_recno
      && unit_array[_7kaaFirm->overseer_recno]->is_own_spy();

    lines.push_back(
      format(
        _7kaaFirm->firm_id == FIRM_RESEARCH
          // TRANSLATORS: Short form of "<number> Spy/Spies".  Used when space
          // is limited.
          ? npgettext(
            "narrow_panel",
            "(%s%d Spy)",
            "(%s%d Sp)" ,
            _7kaaFirm->player_spy_count - generalIsSpy
          )
          : npgettext(
            "standard_panel",
            "(%s%d Spy)",
            "(%s%d Spies)",
            _7kaaFirm->player_spy_count - generalIsSpy
          ),
        // TRANSLATORS: Short for "General", when the General is a spy.
        generalIsSpy ? _("G+") : "",
        _7kaaFirm->player_spy_count - generalIsSpy
      )
    );
  }

  if (lines.empty()) {
    return false;
  }

  auto panelArea = informationPanelArea(_7kaaFirm);
  if (_7kaaFirm->firm_id == FIRM_MARKET) {
    // Grow below the building so the hit bar stays visible above the goods.
    const auto height = static_cast<int>(lines.size()) * (font_san.font_height + 2) + 6;
    if (height > panelArea.height()) {
      panelArea = panelArea.outer({ .bottom = height - panelArea.height() });
    }
  }
  return UserInterface::drawInformationPanel(
    UserInterface::worldViewport(),
    panelArea,
    lines
  );
}
bool drawBuildingInformationPanel(
  const Town* _7kaaTown
) {
  if (!shouldDrawBuildingInformationPanel(_7kaaTown)) {
    return false;
  }

  std::vector<std::string> lines;

  if (::config.disp_town_name) {
    lines.push_back(_7kaaTown->town_name());

    const auto raceCount = Ambition::Population::raceCount(_7kaaTown);
    const auto countString = raceCount > 1 ? format(" (%d)", raceCount) : "";

    lines.push_back(
      format(
        "%s: %d/%d%s",
        // TRANSLATORS: Short for "population".
        _("Pop"),
        _7kaaTown->jobless_population,
        _7kaaTown->population,
        countString.c_str()
      )
    );

    // TRANSLATORS: Short for "loyalty" and "resistance".
    const auto levelName = _7kaaTown->nation_recno ? _("Lty") : _("Rst");

    const auto currentLevel
      = _7kaaTown->nation_recno
      ? _7kaaTown->average_loyalty()
      : _7kaaTown->average_resistance(nation_array.player_recno);
    const auto targetLevel
      = _7kaaTown->nation_recno
      ? _7kaaTown->average_target_loyalty()
      : static_cast<int>(
        std::floor(
          Population::averageTargetResistance(_7kaaTown, nation_array.player_ptr)
        )
      );

    if (targetLevel == currentLevel
      || (!_7kaaTown->nation_recno && targetLevel >= currentLevel)
    ) {
      lines.push_back(format("%s: %d", levelName, currentLevel, targetLevel));
    } else {
      const auto iconKey = targetLevel < currentLevel ? "ARROWDWN" : "ARROWUP";

      lines.push_back(
        format(
          "%s: %d@ICN(%s)%d",
          levelName,
          currentLevel,
          iconKey,
          targetLevel
        )
      );
    }
  }

  if (::config.disp_spy_sign && _7kaaTown->has_player_spy()) {
    const auto _7kaaSpyRecordNumbers = std::views::iota(1, spy_array.size() + 1);
    const auto spyCount = std::transform_reduce(
      _7kaaSpyRecordNumbers.begin(),
      _7kaaSpyRecordNumbers.end(),
      0,
      std::plus{},
      [&_7kaaTown](const auto _7kaaSpyRecordNumber) {
        if (spy_array.is_deleted(_7kaaSpyRecordNumber)) {
          return 0;
        }

        const auto _7kaaSpy = spy_array[_7kaaSpyRecordNumber];
        if (_7kaaSpy->spy_place == SPY_TOWN
          && _7kaaSpy->spy_place_para == _7kaaTown->town_recno
          && _7kaaSpy->true_nation_recno == nation_array.player_recno
        ) {
          return 1;
        }

        return 0;
      }
    );

    lines.push_back(
      format(ngettext("(%d Spy)", "(%d Spies)", spyCount), spyCount)
    );
  }

  if (lines.empty()) {
    return false;
  }

  return UserInterface::drawInformationPanel(
    UserInterface::worldViewport(),
    informationPanelArea(_7kaaTown),
    lines
  );
}

void drawBuildingInformationLayer(
) {
  if (::config.disp_spy_sign) {
    for (auto i = firm_array.size(); i > 0; i--) {
      if (firm_array.is_deleted(i)) {
        continue;
      }
      const auto _7kaaFirm = firm_array[i];

      if (!world.get_loc(_7kaaFirm->center_x, _7kaaFirm->center_y)->explored()) {
        continue;
      }

      drawFirmHitBar(_7kaaFirm);
      drawBuildingProgressBar(_7kaaFirm);
      drawFirmBuilderIcon(_7kaaFirm);
      drawBuildingInformationPanel(_7kaaFirm);
    }
  }

  if (::config.disp_town_name || ::config.disp_spy_sign) {
    for (auto i = town_array.size(); i > 0; i--) {
      if (town_array.is_deleted(i)) {
        continue;
      }
      const auto _7kaaTown = town_array[i];

      if (!world.get_loc(_7kaaTown->center_x, _7kaaTown->center_y)->explored()) {
        continue;
      }

      drawTownTrainingProgressBar(_7kaaTown);
      drawBuildingInformationPanel(_7kaaTown);
    }
  }

  if (firm_array.selected_recno
    && firm_array[firm_array.selected_recno]->nation_recno
      == nation_array.player_recno
  ) {
    const auto selected7kaaFirm = firm_array[firm_array.selected_recno];

    for (auto i = 0; i < selected7kaaFirm->linked_firm_count; i++) {
      const auto linked7kaaFirm
        = firm_array[selected7kaaFirm->linked_firm_array[i]];

      if (linked7kaaFirm->firm_id == FIRM_INN) {
        continue;
      }

      if (!selected7kaaFirm->can_toggle_firm_link(linked7kaaFirm->firm_recno)) {
        continue;
      }

      const auto bitmap = power.get_link_icon(
        selected7kaaFirm->linked_firm_enable_array[i],
        selected7kaaFirm->nation_recno == linked7kaaFirm->nation_recno
      );

      drawIfHoveringIcon(buildingArea(linked7kaaFirm), bitmap);
    }

    if (selected7kaaFirm->can_toggle_town_link()) {
      for (auto i = 0; i < selected7kaaFirm->linked_town_count; i++) {
        const auto linked7kaaTown
          = town_array[selected7kaaFirm->linked_town_array[i]];

        const auto bitmap = power.get_link_icon(
          selected7kaaFirm->linked_town_enable_array[i],
          selected7kaaFirm->nation_recno == linked7kaaTown->nation_recno
        );

        drawIfHoveringIcon(buildingArea(linked7kaaTown), bitmap);
      }
    }
  }

  if (town_array.selected_recno
    && town_array[town_array.selected_recno]->nation_recno
      == nation_array.player_recno
  ) {
    const auto selected7kaaTown = town_array[town_array.selected_recno];

    for (auto i = 0; i < selected7kaaTown->linked_firm_count; i++) {
      const auto linked7kaaFirm
        = firm_array[selected7kaaTown->linked_firm_array[i]];

      if (!selected7kaaTown->can_toggle_firm_link(linked7kaaFirm->firm_recno)) {
        continue;
      }

      const auto bitmap = power.get_link_icon(
        selected7kaaTown->linked_firm_enable_array[i],
        selected7kaaTown->nation_recno == linked7kaaFirm->nation_recno
      );

      drawIfHoveringIcon(buildingArea(linked7kaaFirm), bitmap);
    }

    if (selected7kaaTown->town_network_recno
      && selected7kaaTown->nation_recno == nation_array.player_recno
    ) {
      auto& townNetwork
        = *town_network_array[selected7kaaTown->town_network_recno];

      const auto bitmap = image_icon.get_ptr("MIGRATE");

      for (auto i = 0; i < townNetwork.size(); i++) {
        const auto linkedTown7kaaRecordNumber = townNetwork[i];
        const auto linked7kaaTown = town_array[linkedTown7kaaRecordNumber];

        if (linkedTown7kaaRecordNumber == selected7kaaTown->town_recno) {
          continue;
        }

        if (!selected7kaaTown->can_migrate(linkedTown7kaaRecordNumber)) {
          continue;
        }

        drawIfHoveringIcon(buildingArea(linked7kaaTown), bitmap);
      }
    }
  }

  return;
}

} // namespace Ambition::Vga

void drawBuildingLinkLine(
  const int sourceFirmId,
  const int destinationFirmId,
  int sourceLeft,
  int sourceTop,
  int destinationLeft,
  int destinationTop,
  const bool animated,
  const bool thick
) {
  constexpr auto BI_DIRECTIONAL_CHANGE_TIME_MILLISECONDS = 1000;

  enum class Direction {
    INWARD,
    OUTWARD,
    BI_DIRECTIONAL,
  };

  Direction direction = Direction::OUTWARD;

  if (config.enhancementsAvailable()) {
    switch (sourceFirmId) {
    case FIRM_ID_TOWN:
      switch (destinationFirmId) {
      case FIRM_CAMP:
      case FIRM_MARKET:
        direction = Direction::INWARD;
        break;
      case FIRM_BASE:
      case FIRM_FACTORY:
      case FIRM_MINE:
      case FIRM_RESEARCH:
      case FIRM_WAR_FACTORY:
        direction = Direction::OUTWARD;
        break;
      case FIRM_ID_TOWN:
        direction = Direction::BI_DIRECTIONAL;
        break;
      }
      break;

    case FIRM_BASE:
    case FIRM_RESEARCH:
    case FIRM_WAR_FACTORY:
      switch (destinationFirmId) {
      case FIRM_ID_TOWN:
        direction = Direction::INWARD;
        break;
      }
      break;

    case FIRM_FACTORY:
      switch (destinationFirmId) {
      case FIRM_ID_TOWN:
      case FIRM_MINE:
        direction = Direction::INWARD;
        break;
      case FIRM_HARBOR:
      case FIRM_MARKET:
        direction = Direction::BI_DIRECTIONAL;
        break;
      }
      break;

    case FIRM_CAMP:
      switch (destinationFirmId) {
      case FIRM_ID_TOWN:
        direction = Direction::OUTWARD;
        break;
      }
      break;

    case FIRM_MINE:
      switch (destinationFirmId) {
      case FIRM_ID_TOWN:
        direction = Direction::INWARD;
        break;
      case FIRM_FACTORY:
      case FIRM_MARKET:
      case FIRM_HARBOR:
        direction = Direction::OUTWARD;
        break;
      }
      break;

    case FIRM_MARKET:
      switch (destinationFirmId) {
      case FIRM_MINE:
        direction = Direction::INWARD;
        break;
      case FIRM_ID_TOWN:
        direction = Direction::OUTWARD;
        break;
      case FIRM_FACTORY:
      case FIRM_HARBOR:
        direction = Direction::BI_DIRECTIONAL;
        break;
      }
      break;

    case FIRM_HARBOR:
      switch (destinationFirmId) {
      case FIRM_MINE:
        direction = Direction::INWARD;
        break;
      case FIRM_FACTORY:
      case FIRM_MARKET:
        direction = Direction::BI_DIRECTIONAL;
        break;
      }
      break;
    }
  }

  if (direction == Direction::INWARD
      || (direction == Direction::BI_DIRECTIONAL
          && animated
          && (SDL_GetTicks64() / BI_DIRECTIONAL_CHANGE_TIME_MILLISECONDS) % 2 == 0)
  ) {
    std::swap(sourceLeft, destinationLeft);
    std::swap(sourceTop, destinationTop);
  }

  if (thick) {
    anim_line.thick_line(
      &vga_back,
      sourceLeft,
      sourceTop,
      destinationLeft,
      destinationTop,
      animated,
      -1
    );
  } else {
    anim_line.draw_line(
      &vga_back,
      sourceLeft,
      sourceTop,
      destinationLeft,
      destinationTop,
      animated
    );
  }
}

bool drawBuildingOccupantHitbar(
  const int leftX,
  const int topY,
  const int maximumWidth,
  const int currentHitpoints,
  const int maximumHitpoints
) {
  constexpr auto GREY_COLOUR = VGA_GRAY + 8;

  const auto baseColour = calculateHitbarBaseColour(maximumHitpoints) + 1;
  const auto darkColour = baseColour + 2;

  const auto width = Ambition::calculateHitbarWidth(
    maximumWidth,
    maximumHitpoints
  );
  const auto filledWidth = width * currentHitpoints / maximumHitpoints;
  /** The separating point between the filled and empty areas. */
  const auto emptyX = leftX + filledWidth;
  const auto rightX = leftX + width;

  // Top two lines filled.
  vga_front.bar(leftX, topY, emptyX, topY + 1, baseColour);
  // Clear out the empty portion.
  if (filledWidth < width) {
    vga_util.blt_buf(emptyX + 1, topY, rightX, topY + 1, 0);
  }

  // Dark line for the filled portion.
  vga_front.bar(leftX, topY + 2, emptyX, topY + 2, darkColour);
  // Grey line for the unfilled portion.
  if (filledWidth < width) {
    vga_front.bar(emptyX + 1, topY + 2, rightX, topY + 2, GREY_COLOUR);
  }
  // And a black pixel at the very end.
  vga_front.bar(rightX + 1, topY + 2, rightX + 1, topY + 2, V_BLACK);

  // Black underline all the way.
  vga_front.bar(leftX + 1, topY + 3, rightX + 1, topY + 3, V_BLACK);

  if (rightX + 2 < leftX + maximumWidth) {
    vga_util.blt_buf(rightX + 2, topY, leftX + maximumWidth, topY + 3, 0);
  }

  return true;
}

void drawBuildingProgressBar(
  const Firm* firm
) {
  if (firm->nation_recno != nation_array.player_recno) {
    return;
  }

  if (firm->firm_id != FIRM_RESEARCH
      && firm->firm_id != FIRM_HARBOR
      && firm->firm_id != FIRM_WAR_FACTORY
    && firm->firm_id != FIRM_BASE
  ) {
    return;
  }

  auto progress = 0.0;

  if (firm->firm_id == FIRM_RESEARCH) {
    if (!((FirmResearch*) firm)->tech_id) {
      return;
    }

    progress
      = (tech_res[((FirmResearch*) firm)->tech_id]
         ->get_progress(nation_array.player_recno))
      / 100.0;
  } else if (firm->firm_id == FIRM_HARBOR) {
    const auto harbour = (FirmHarbor*) firm;
    if (!harbour->build_unit_id) {
      return;
    }

    progress
      = static_cast<double>(sys.frame_count - harbour->start_build_frame_no)
      / (unit_res[harbour->build_unit_id]->build_days * FRAMES_PER_DAY);
  } else if (firm->firm_id == FIRM_WAR_FACTORY) {
    if (!((FirmWar*) firm)->build_unit_id) {
      return;
    }

    progress
      = ((FirmWar*) firm)->build_progress_days
      / unit_res[((FirmWar*) firm)->build_unit_id]->build_days;
  } else if (firm->firm_id == FIRM_BASE) {
    const auto _7kaaSeatOfPower = dynamic_cast<const FirmBase*>(firm);
    assume(_7kaaSeatOfPower);

    progress = _7kaaSeatOfPower->pray_points / MAX_PRAY_POINTS;
  }

  const auto barWidth = ZOOM_LOC_WIDTH * (firm->loc_x2 - firm->loc_x1 + 1);
  constexpr auto BAR_HEIGHT = 3;

  const auto barLeft = firm->loc_x1 * ZOOM_LOC_WIDTH - world.view_top_x + ZOOM_X1;
  const auto barTop = firm->loc_y1 * ZOOM_LOC_HEIGHT - world.view_top_y + ZOOM_Y1 + 9;

  drawHitbar(
    firm->own_firm(),
    VGA_YELLOW,
    progress,
    barLeft,
    barTop,
    barWidth,
    BAR_HEIGHT
  );
}

void drawBuildingRallyPoint(
  const Firm* _7kaaFirm
) {
  if (firm_array.selected_recno == _7kaaFirm->firm_recno
    && _7kaaFirm->own_firm()
  ) {
    const auto building = Building::findBy7kaaFirm(_7kaaFirm);
    if (building) {
      building->drawRallyPoint();
    }
  }
}
void drawBuildingRallyPoint(
  Town* _7kaaTown
) {
  if (town_array.selected_recno == _7kaaTown->town_recno
    && _7kaaTown->nation_recno == nation_array.player_recno
  ) {
    const auto building = Building::findBy7kaaTown(_7kaaTown);
    if (building) {
      building->drawRallyPoint();
    }
  }
}

void drawBuildMarkerGridLines(
  const UserInterface::Rectangle marker
) {
  int colour;
  assume(::config.terrain_set >= 1 && ::config.terrain_set <= 3);
  switch (::config.terrain_set) {
  case 1:
    colour = VGA_GRAY + 13;
    break;
  case 2:
    colour = VGA_GRAY + 6;
    break;
  case 3:
    colour = VGA_GRAY + 4;
    break;
  }

  constexpr auto PIXELS_PER_TILE = 32;

  const auto viewport = UserInterface::worldViewport();
  const auto buildMarker = marker.intersection(viewport);
  const auto perimeterMarker
    = buildMarker.outer(PIXELS_PER_TILE)
    .intersection(viewport);

  vga_back.bar(
    viewport.start.left,
    perimeterMarker.start.top,
    viewport.end.left,
    perimeterMarker.start.top,
    colour
  );
  vga_back.bar(
    viewport.start.left,
    buildMarker.start.top,
    viewport.end.left,
    buildMarker.start.top,
    colour
  );
  vga_back.bar(
    viewport.start.left,
    buildMarker.end.top,
    viewport.end.left,
    buildMarker.end.top,
    colour
  );
  vga_back.bar(
    viewport.start.left,
    perimeterMarker.end.top,
    viewport.end.left,
    perimeterMarker.end.top,
    colour
  );

  vga_back.bar(
    perimeterMarker.start.left,
    viewport.start.top,
    perimeterMarker.start.left,
    viewport.end.top,
    colour
  );
  vga_back.bar(
    buildMarker.start.left,
    viewport.start.top,
    buildMarker.start.left,
    viewport.end.top,
    colour
  );
  vga_back.bar(
    buildMarker.end.left,
    viewport.start.top,
    buildMarker.end.left,
    viewport.end.top,
    colour
  );
  vga_back.bar(
    perimeterMarker.end.left,
    viewport.start.top,
    perimeterMarker.end.left,
    viewport.end.top,
    colour
  );
}

void drawBuildModeHighlighting(
  const Coordinates::Rectangle& location,
  const UserInterface::Pixel screenCoordinates,
  const Coordinates::Rectangle& worldBounds
) {
  const auto firmId = power.command_para;
  const auto firmInfo = firm_res[firmId];

  const auto width
    = power.command_id == COMMAND_BUILD_FIRM
    ? firmInfo->loc_width
    : STD_TOWN_LOC_WIDTH;
  const auto height
    = power.command_id == COMMAND_BUILD_FIRM
    ? firmInfo->loc_height
    : STD_TOWN_LOC_HEIGHT;

  const auto buildStartArea = Coordinates::Rectangle::fromPoint(
    location.bottomRight(),
    Coordinates::Interval{ -width, height } * Coordinates::SCALING_FACTOR
  );

  auto canBuild = false;
  auto ideal = false;
  if (firmId == FIRM_HARBOR) {
    for (const auto buildStartTile : buildStartArea.subrectangles()) {
      if (!buildStartTile.within(worldBounds)) {
        continue;
      }

      if (world.can_build_firm(
          buildStartTile.to7kaaCoordinates().x,
          buildStartTile.to7kaaCoordinates().y,
          FIRM_HARBOR,
          unit_array.selected_recno
        )
      ) {
        canBuild = true;

        const auto linkCounts = Building::countLinks(
          nation_array.player_recno,
          firmId,
          Coordinates::Rectangle::fromPoint(
            buildStartTile.topLeft(),
            Coordinates::Interval{ width, -height }
              * Coordinates::SCALING_FACTOR
          )
        );

        if (linkCounts[FIRM_FACTORY] > 0
          || linkCounts[FIRM_MARKET] > 0
          || linkCounts[FIRM_MINE] > 0
        ) {
          ideal = true;
          break;
        }
      }
    }
  } else {
    if (firmId == FIRM_BASE || firmId == FIRM_INN) {
      ideal = true;
    }

    for (const auto buildStartTile : buildStartArea.subrectangles()) {
      if (!buildStartTile.within(worldBounds)) {
        continue;
      }

      const auto buildRectangle = Coordinates::Rectangle::fromPoint(
        buildStartTile.topLeft(),
        Coordinates::Interval{ width, -height } * Coordinates::SCALING_FACTOR
      );
      auto space = true;
      auto rawMaterial = false;
      for (const auto buildPoint : buildRectangle.subrectangles()) {
        if (!buildPoint.within(worldBounds)) {
          continue;
        }

        const auto _7kaaLocation = Coordinates::get7kaaLocation(buildPoint);
        if (_7kaaLocation->has_site()) {
          rawMaterial = true;
        }
        if (!(_7kaaLocation->loc_flag & LOCATE_WALK_LAND)
          || (_7kaaLocation->has_site() && firmId != FIRM_MINE)
          || _7kaaLocation->is_power_off()
        ) {
          space = false;
          break;
        }
      }
      if (space) {
        canBuild = true;
        if (firmId == FIRM_MINE) {
          if (rawMaterial) {
            ideal = true;
            break;
          }
        } else {
          const auto linkCounts = Building::countLinks(
            nation_array.player_recno,
            firmId,
            buildRectangle
          );

          switch (firmId) {
          case FIRM_ID_TOWN:
            if (linkCounts[FIRM_BASE] == 0
              && linkCounts[FIRM_INN] == 0
              && (linkCounts[FIRM_ID_TOWN] > 0
                || linkCounts[FIRM_FACTORY] > 0
                || linkCounts[FIRM_MARKET] > 0
                || linkCounts[FIRM_CAMP] > 0
                || linkCounts[FIRM_MINE] > 0
                || linkCounts[FIRM_RESEARCH] > 0
                || linkCounts[FIRM_WAR_FACTORY] > 0
              )
            ) {
              ideal = true;
            }
            break;
          case FIRM_BASE:
            if (linkCounts[FIRM_ID_TOWN] > 0) {
              ideal = false;
            }
            break;
          case FIRM_FACTORY:
            if (linkCounts[FIRM_ID_TOWN] > 0
              || linkCounts[FIRM_MINE] > 0
              || linkCounts[FIRM_MARKET] > 0
              || linkCounts[FIRM_HARBOR] > 0
            ) {
              ideal = true;
            }
            break;
          case FIRM_INN:
            if (linkCounts[FIRM_ID_TOWN] > 0
              || linkCounts[FIRM_INN] > 0
            ) {
              ideal = false;
            }
            break;
          case FIRM_MARKET:
            if (linkCounts[FIRM_ID_TOWN] > 0
              || linkCounts[FIRM_MINE] > 0
              || linkCounts[FIRM_FACTORY] > 0
              || linkCounts[FIRM_HARBOR] > 0
            ) {
              ideal = true;
            }
            break;
          case FIRM_CAMP:
          case FIRM_RESEARCH:
          case FIRM_WAR_FACTORY:
            if (linkCounts[FIRM_ID_TOWN] > 0) {
              ideal = true;
            }
            break;
          default:
            assume(false, "firmId is an unknown value");
          }
          if (firmId == FIRM_BASE || firmId == FIRM_INN) {
            if (!ideal) {
              break;
            }
          } else {
            if (ideal) {
              break;
            }
          }
        }
      }
    }
  }

  if (!canBuild) {
    ideal = false;
  }

  const auto _7kaaCoordinates = location.to7kaaCoordinates();
  int colour;
  if (ideal) {
    colour = V_WHITE;
  } else if (canBuild) {
    colour = VGA_GRAY + 8;
  } else if (!world.get_loc(_7kaaCoordinates.x, _7kaaCoordinates.y)->walkable()
  ) {
    colour = V_RED;
  } else {
    colour = V_BLACK;
  }
  vga_back.pixelize_32x32(screenCoordinates.left, screenCoordinates.top, colour);
}

void drawButtonOverlay(
  UserInterface::Rectangle buttonCoordinates,
  std::string text
) {
  const auto box
    = buttonCoordinates
    .inner(0, 3, 0, 0)
    .internal(
      {
        .width = 30,
        .height = 21,
      },
      UserInterface::HorizontalAlignment::Centre,
      UserInterface::VerticalAlignment::Centre
    );

  vga_front.bar(
    box.start.left,
    box.start.top,
    box.end.left,
    box.end.top,
    V_WHITE
  );
  vga_front.rect(
    box.start.left,
    box.start.top,
    box.end.left,
    box.end.top,
    1,
    V_BLACK
  );
  font_mid.center_put(
    box.start.left,
    box.start.top,
    box.end.left,
    box.end.top,
    text.c_str()
  );
}

void drawFeedbackLink(
) {
  UserInterface::printParagraph(
    font_news,
    std::string("_") + _("Feedback") + "_",
    UserInterface::TitleScreen::FEEDBACK_LINK,
    2,
    UserInterface::Clear::None,
    UserInterface::HorizontalAlignment::Left,
    UserInterface::VerticalAlignment::Bottom
  );
}

void drawFirmBuilderIcon(
  const Firm* firm
) {
  constexpr auto FRAME_COUNT = 2;
  constexpr auto FRAME_RATE = 2;
  constexpr auto MILLISECONDS_PER_FRAME = 1000 / FRAME_RATE;
  constexpr auto ICON_VERTICAL_OFFSET = 10;

  // If there is a builder, draw an icon.
  if(firm->own_firm()
     && firm->builder_recno
     && unit_array[firm->builder_recno]->skill.skill_id == SKILL_CONSTRUCTION
  ) {
    const auto x = firm->loc_x1 * ZOOM_LOC_WIDTH - world.view_top_x + ZOOM_X1;
    const auto y
      = firm->loc_y1 * ZOOM_LOC_HEIGHT
      - world.view_top_y + ZOOM_Y1
      + ICON_VERTICAL_OFFSET;
    char iconName[] = "REPAIR-1";

    if (firm->hit_points < firm->max_hit_points
        && nation_array[firm->nation_recno]->cash > 0
      && (Time::Stamp::from7kaaTimestamp({ .gameDate = info.game_date })
          - Time::Stamp::from7kaaTimestamp({ .gameDate = firm->last_attacked_date }))
        > Time::Interval::ofDays(1)
    ) {
      iconName[7]
        = '1' + ((SDL_GetTicks64() / MILLISECONDS_PER_FRAME) % FRAME_COUNT);
    }
    const auto icon = image_icon.get_ptr(iconName);
    world.zoom_matrix->put_bitmap_clip(x, y, icon, 1);

    const auto iconSize = UserInterface::bitmapSize(icon);

    const auto textArea = UserInterface::Rectangle::fromPixel(
      {
        .left = x,
        .top = y,
      },
      {
        .width = iconSize.width,
        .height = 20,
      }
    );

    if (UserInterface::worldViewport().contains(textArea)) {
      const auto savedUseBackBuffer = vga.use_back_buf;
      vga.use_back();

      UserInterface::printText(
        font_news,
        format("%d", unit_array[firm->builder_recno]->skill.skill_level),
        textArea,
        UserInterface::Clear::None,
        UserInterface::HorizontalAlignment::Centre,
        UserInterface::VerticalAlignment::Top
      );

      if (!savedUseBackBuffer) {
        vga.use_front();
      }
    }
  }
}

void drawFirmFrame(
  Firm* firm,
  const int displayLayer
) {
  const auto firmBuild = firm_res.get_build(firm->firm_build_id);

  if (!firmBuild->animate_full_size) {
    firm->draw_frame(1, displayLayer);
  }
  firm->draw_frame(calculateFirmFrame(firm), displayLayer);
}

void drawFirmHitBar(
  const Firm* firm
) {
  if (!shouldDrawFirmHitBar(firm)) {
    return;
  }

  const auto barWidth = ZOOM_LOC_WIDTH * (firm->loc_x2 - firm->loc_x1 + 1);
  constexpr auto BAR_HEIGHT = 5;

  const auto barX = firm->loc_x1 * ZOOM_LOC_WIDTH - world.view_top_x + ZOOM_X1;
  const auto barY = firm->loc_y1 * ZOOM_LOC_HEIGHT - world.view_top_y + ZOOM_Y1;

  const auto hitpointsFraction = firm->hit_points / firm->max_hit_points;

  drawHitbar(
    firm->own_firm(),
    VGA_DARK_BLUE,
    hitpointsFraction,
    barX,
    barY,
    barWidth,
    BAR_HEIGHT
  );
}

void drawInnGuestCount(
  const short count,
  const int refreshFlag
) {
  const auto panel = UserInterface::infoPaneContents().inner(0, 50).internal(
    {
      .width = UserInterface::infoPaneContents().width(),
      .height = 24,
    }
  );
  const auto field = panel.inner(4, 3);

  if (refreshFlag == INFO_REPAINT) {
    UserInterface::drawPanel(panel);
  }
  font_san.field(
    field.start.left,
    field.start.top,
    _("Guests"),
    field.start.left + 100,
    count,
    1,
    field.end.left,
    refreshFlag
  );
}

void drawLoadMenuDeleteButton(
  Button3D& button,
  const int left,
  const int top
) {
  button.paint(left, top, "DELETE", "CANCEL1D");
}

void drawMinimapLine(
  Coordinates::Point from,
  Coordinates::Point to,
  int effectFlag
) {
  const auto saveBoundLeft = anim_line.bound_x1;
  const auto saveBoundTop = anim_line.bound_y1;
  const auto saveBoundRight = anim_line.bound_x2;
  const auto saveBoundBottom = anim_line.bound_y2;
  anim_line.bound_x1 = MAP_X1;
  anim_line.bound_y1 = MAP_Y1;
  anim_line.bound_x2 = MAP_X2;
  anim_line.bound_y2 = MAP_Y2;

  const auto _7kaaFrom
    = Coordinates::Rectangle::_7kaaTile(from).to7kaaCoordinates();
  const auto _7kaaTo
    = Coordinates::Rectangle::_7kaaTile(to).to7kaaCoordinates();
  anim_line.draw_line(
    &vga_back,
    MAP_X1 + _7kaaFrom.x,
    MAP_Y1 + _7kaaFrom.y,
    MAP_X1 + _7kaaTo.x,
    MAP_Y1 + _7kaaTo.y,
    0,
    effectFlag
  );

  anim_line.bound_x1 = saveBoundLeft;
  anim_line.bound_y1 = saveBoundTop;
  anim_line.bound_x2 = saveBoundRight;
  anim_line.bound_y2 = saveBoundBottom;
}

void drawOutsideLeadershipIcon(
  const ::Unit* _7kaaUnit
) {
  const UserInterface::Pixel displayLocation = {
    .left = ZOOM_X1 + _7kaaUnit->cur_x - World::view_top_x + 10,
    .top = calculateUnitIconY(
      ZOOM_Y1 + _7kaaUnit->cur_y - World::view_top_y - 23
    ),
  };

  world.zoom_matrix->put_bitmap_clip(
    displayLocation.left,
    displayLocation.top,
    image_icon.get_ptr("U_NOLEAD")
  );
}

void drawTownTrainingProgressBar(
  const Town* town
) {
  if (town->nation_recno != nation_array.player_recno) {
    return;
  }

  if (!town->train_unit_recno) {
    return;
  }

  const auto progress
    = (sys.frame_count - town->start_train_frame_no)
    / static_cast<double>(TOTAL_TRAIN_DAYS * FRAMES_PER_DAY);

  const auto barWidth = ZOOM_LOC_WIDTH * (town->loc_x2 - town->loc_x1 + 1);
  constexpr auto BAR_HEIGHT = 3;

  const auto barLeft = town->loc_x1 * ZOOM_LOC_WIDTH - world.view_top_x + ZOOM_X1;
  const auto barTop = town->loc_y1 * ZOOM_LOC_HEIGHT - world.view_top_y + ZOOM_Y1;

  drawHitbar(
    town->nation_recno == nation_array.player_recno,
    VGA_YELLOW,
    progress,
    barLeft,
    barTop,
    barWidth,
    BAR_HEIGHT
  );

  const auto _7kaaUnit = unit_array[town->train_unit_recno];
  std::string iconKey = "U_";
  iconKey += _7kaaUnit->skill.skill_id
    ? Skill::skill_code_array[_7kaaUnit->skill.skill_id - 1]
    : "SPY";
  world.zoom_matrix->put_bitmap_clip(
    barLeft,
    barTop + 6,
    image_icon.get_ptr(iconKey.c_str())
  );
}

void drawWorldLine(
  Coordinates::Point from,
  Coordinates::Point to,
  int animatedFlag,
  int effectFlag
) {
  const auto screenFrom = UserInterface::fromWorldPoint(from);
  const auto screenTo = UserInterface::fromWorldPoint(to);
  anim_line.draw_line(
    &vga_back,
    screenFrom.left,
    screenFrom.top,
    screenTo.left,
    screenTo.top,
    animatedFlag,
    effectFlag
  );
}

bool initialiseSnowLayer(
  SnowLayer& layer,
  const int level,
  const char animationSpeed,
  double slideSpeed
) {
  layer.init(
    15 + 10 * level + animationSpeed,
    20 + 10 * level + animationSpeed,
    1 + level,
    level + 2,
    level / 2,
    slideSpeed,
    animationSpeed
  );

  return true;
}

namespace Vga {

char* prepareBitmapBuffer(
  char* buffer,
  const UserInterface::Size& size
) {
  constexpr auto BYTE_CAPACITY = 1 << 8;

  *(buffer++) = size.width % BYTE_CAPACITY;
  *(buffer++) = size.width / BYTE_CAPACITY;
  *(buffer++) = size.height % BYTE_CAPACITY;
  *(buffer++) = size.height / BYTE_CAPACITY;

  std::memset(buffer, TRANSPARENT_CODE, size.width * size.height);

  return buffer;
}

} // namespace UserInterface::Vga

void printAssasinationEstimate(
  const ::Spy* _7kaaSpy,
  const Firm* _7kaaFirm,
  ::Unit* target
) {
  const auto panelArea
    = UserInterface::infoPaneContents()
    .inner(0, 68, 0, 0)
    .inner(4)
    .internal(
      {
        .width = UserInterface::infoPaneContents().width() - 8,
        .height = 44,
      },
      UserInterface::HorizontalAlignment::Left,
      UserInterface::VerticalAlignment::Top
    );
  const auto textArea = panelArea.inner(4);

  const int estimatedChance = std::round(
    std::min(
      99.0, /* You know what happens if you tell people 100%. */
      Ambition::Spy::assassinationChanceEstimate(
        _7kaaSpy,
        _7kaaFirm,
        target
      ) * 100
    )
  );

  UserInterface::drawPanel(panelArea);
  UserInterface::printParagraph(
    font_std,
    format(
      _("Your spy estimates a success chance of %d%%."),
      estimatedChance
    ),
    textArea,
    DEFAULT_LINE_SPACE,
    UserInterface::Clear::None,
    UserInterface::HorizontalAlignment::Centre,
    UserInterface::VerticalAlignment::Centre
  );
}

UserInterface::Tooltip::Content cashTooltip(
  Nation* _7kaaNation
) {
  using UserInterface::Tooltip::Content;
  using UserInterface::Tooltip::Tone;

  Content content;
  if (!_7kaaNation) {
    return content;
  }

  const int cash = static_cast<int>(_7kaaNation->cash);
  const float fixedIncomeF = _7kaaNation->fixed_income_365days();
  const float fixedExpenseF = _7kaaNation->fixed_expense_365days();
  const float totalIncomeF = _7kaaNation->income_365days();
  const float totalExpenseF = _7kaaNation->expense_365days();

  const int fixedIncome = static_cast<int>(fixedIncomeF);
  const int fixedExpense = static_cast<int>(fixedExpenseF);
  const int fixedBalance = static_cast<int>(fixedIncomeF - fixedExpenseF);
  const int oneOffIncome = static_cast<int>(totalIncomeF - fixedIncomeF);
  const int oneOffExpense = static_cast<int>(totalExpenseF - fixedExpenseF);
  const int totalProfit = static_cast<int>(_7kaaNation->profit_365days());

  const auto signedFormat = [](const int amount) {
    return (amount > 0 ? "+" : "") + format("%'d", amount);
  };
  const auto balanceTone = [](const int amount) {
    return amount > 0 ? Tone::Positive
      : amount < 0 ? Tone::Negative
      : Tone::Subdued;
  };
  const auto cashString = cash < 0
    ? format("-$%'d", -cash)
    : format("$%'d", cash);

  content.title(format(_("Treasury: %s"), cashString.c_str()));
  content.value(
    _("Fixed income"),
    signedFormat(fixedIncome),
    fixedIncome > 0 ? Tone::Positive : Tone::Subdued
  );
  content.value(
    _("Fixed expenses"),
    fixedExpense > 0 ? format("-%'d", fixedExpense) : "0",
    fixedExpense > 0 ? Tone::Negative : Tone::Subdued
  );
  content.value(
    _("Fixed balance"),
    signedFormat(fixedBalance),
    balanceTone(fixedBalance)
  );
  content.separator();
  content.value(
    _("One-off income"),
    signedFormat(oneOffIncome),
    oneOffIncome > 0 ? Tone::Positive : Tone::Subdued
  );
  content.value(
    _("One-off expenses"),
    oneOffExpense > 0 ? format("-%'d", oneOffExpense) : "0",
    oneOffExpense > 0 ? Tone::Negative : Tone::Subdued
  );
  content.value(
    _("Total (365 days)"),
    signedFormat(totalProfit),
    balanceTone(totalProfit)
  );

  return content;
}

UserInterface::Tooltip::Content foodTooltip(
  Nation* _7kaaNation
) {
  using UserInterface::Tooltip::Content;
  using UserInterface::Tooltip::Tone;

  Content content;
  if (!_7kaaNation) {
    return content;
  }

  const int currentPeasants = _7kaaNation->total_jobless_population;
  const int totalPopulation = _7kaaNation->all_population();
  const int yearlyProduction = _7kaaNation->yearly_food_production();
  const int yearlyConsumption = _7kaaNation->yearly_food_consumption();
  const int yearlyChange = yearlyProduction - yearlyConsumption;
  const int requiredPeasants = yearlyConsumption > 0
    ? (yearlyConsumption + PEASANT_FOOD_YEAR_PRODUCTION - 1)
      / PEASANT_FOOD_YEAR_PRODUCTION
    : 0;
  const int peasantBalance = currentPeasants - requiredPeasants;

  const auto signedFormat = [](const int amount) {
    return (amount > 0 ? "+" : "") + format("%'d", amount);
  };

  content.title(format(_("Food: %'d"), static_cast<int>(_7kaaNation->food)));
  content.value(_("Current Peasants"), format("%'d", currentPeasants));
  content.value(_("Peasants needed"), format("%'d", requiredPeasants));
  content.value(
    _("Surplus / Deficit"),
    signedFormat(peasantBalance),
    peasantBalance > 0 ? Tone::Positive
      : peasantBalance < 0 ? Tone::Negative
      : Tone::Subdued
  );
  content.separator();
  content.value(
    format(
      _("Yearly production (%'d x %d)"),
      currentPeasants,
      PEASANT_FOOD_YEAR_PRODUCTION
    ),
    signedFormat(yearlyProduction),
    yearlyProduction > 0 ? Tone::Positive : Tone::Subdued
  );
  content.value(
    format(
      _("Yearly consumption (%'d x %d)"),
      totalPopulation,
      PERSON_FOOD_YEAR_CONSUMPTION
    ),
    yearlyConsumption > 0 ? format("-%'d", yearlyConsumption) : "0",
    yearlyConsumption > 0 ? Tone::Negative : Tone::Subdued
  );
  content.value(
    _("Yearly change"),
    signedFormat(yearlyChange),
    yearlyChange > 0 ? Tone::Positive
      : yearlyChange < 0 ? Tone::Negative
      : Tone::Subdued
  );

  return content;
}

void printBribeEstimate(
  const ::Spy* _7kaaSpy,
  Firm* _7kaaFirm,
  const char selectedWorkerId
) {
  const auto panelArea
    = UserInterface::infoPaneContents()
    .inner(4)
    .internal(
      {
        .width = UserInterface::infoPaneContents().width() - 8,
        .height = 44,
      },
      UserInterface::HorizontalAlignment::Left,
      UserInterface::VerticalAlignment::Bottom
    );
  const auto textArea = panelArea.inner(4);

  const auto bribeEstimate = std::max(
    1,
    selectedWorkerId > 0
      ? Ambition::Spy::bribeAmountEstimate(
        _7kaaSpy,
        _7kaaFirm->worker_array[selectedWorkerId - 1]
      ) : Ambition::Spy::bribeAmountEstimate(
        _7kaaSpy,
        unit_array[_7kaaFirm->overseer_recno]
      )
  );

  UserInterface::drawPanel(panelArea);
  UserInterface::printParagraph(
    font_std,
    format(_("Your spy suggests a bribe of $%'d."), bribeEstimate),
    textArea,
    DEFAULT_LINE_SPACE,
    UserInterface::Clear::None,
    UserInterface::HorizontalAlignment::Centre,
    UserInterface::VerticalAlignment::Centre
  );
}

void printHarbourShipCount(
  const FirmHarbor* _7kaaHarbour,
  const int refreshFlag
) {
  const auto panel = UserInterface::infoPaneContents().inner(0, 50).internal(
    {
      .width = UserInterface::infoPaneContents().width(),
      .height = 24,
    }
  );
  const auto field = panel.inner(4, 3);

  if (refreshFlag == INFO_REPAINT) {
    UserInterface::drawPanel(panel);
  }
  font_san.field(
    field.start.left,
    field.start.top,
    _("Ships"),
    field.start.left + 100,
    format(
      "%d/%d",
      _7kaaHarbour->ship_count + (_7kaaHarbour->build_unit_id ? 1 : 0),
      MAX_SHIP_IN_HARBOR
    ).c_str(),
    field.end.left,
    refreshFlag
  );
}

bool printAbsenceStatus(
  ::Unit *_7kaaUnit,
  const int top,
  const int refreshFlag
) {
  const auto absence = Loyalty::ofAbsence(_7kaaUnit);
  if (!absence) {
    return false;
  }

  constexpr auto PANEL_HEIGHT = 17;
  const auto PANEL = UserInterface::Rectangle {
    .start = {
      .left = UserInterface::infoPaneContents().start.left,
      .top = top,
    },
    .end = {
      .left = UserInterface::infoPaneContents().end.left,
      .top = top + PANEL_HEIGHT,
    },
  };

  if (refreshFlag == INFO_REPAINT) {
    drawPanel(PANEL);
  }

  printText(
    font_san,
    Loyalty::describe(absence->mostUrgent()),
    PANEL.inner(4, 1),
    UserInterface::Clear::EntireArea
  );

  UserInterface::Tooltip::attach(
    PANEL,
    [_7kaaUnit]() { return Loyalty::absenceTooltip(_7kaaUnit); }
  );

  return true;
}

bool printLeadershipStatus(
  ::Unit *_7kaaUnit,
  const int top,
  const int refreshFlag
) {
  if (!Unit::canReceiveLeadershipBonus(_7kaaUnit)
    && !Unit::isLeader(_7kaaUnit)
  ) {
    return false;
  }

  constexpr auto PANEL_HEIGHT = 17;
  const auto PANEL = UserInterface::Rectangle {
    .start = {
      .left = UserInterface::infoPaneContents().start.left,
      .top = top,
    },
    .end = {
      .left = UserInterface::infoPaneContents().end.left,
      .top = top + PANEL_HEIGHT,
    },
  };
  const auto TEXT_BOX = PANEL.inner(4, 1);

  if (refreshFlag == INFO_REPAINT) {
    drawPanel(PANEL);
  }

  std::string statusText;
  if (Unit::isLeader(_7kaaUnit)) {
    const auto count = Unit::ledUnitCount(_7kaaUnit);
    if (count) {
      statusText = format(
        ngettext("Leading %d unit", "Leading %d units", count),
        count
      );
    } else {
      statusText = _("No units assigned");
    }
  } else if (!_7kaaUnit->leader_unit_recno) {
    statusText = _("No leader assigned");
  } else if (!Unit::isReceivingLeadershipBonus(_7kaaUnit)) {
    statusText = _("Leader out of range");
  } else {
    statusText = _("Leader is providing bonuses");
  }
  printText(font_san, statusText, TEXT_BOX, UserInterface::Clear::EntireArea);

  return true;
}

int yearlyUnitCost(
  const int unitID
) {
  return unitID == -1 ? GENERAL_YEAR_SALARY : unit_res[unitID]->year_cost;
}

int yearlyUnitExpense(
  const int unitID,
  const int unitCount
) {
  /* Generals who are spies only get paid their spy salary, and do not show up
     under general expenses. */
  const auto paidUnitCount = unitID == -1
    ? Polity::getBy7kaaRecordNumber(info.viewing_nation_recno)
      ->nonSpyGeneralCount()
    : unitCount;
  return paidUnitCount * yearlyUnitCost(unitID);
}

void printMilitaryReportCostHeadings(
) {
  const auto headingArea = [](const UserInterface::Rectangle& column) {
    constexpr auto HEIGHT = 20;
    return column.internal({ .width = column.width(), .height = HEIGHT });
  };

  UserInterface::printText(
    font_san,
    _("Unit Cost"),
    UserInterface::MilitaryReport::UnitList::UnitCost::column().inner(0, 3),
    UserInterface::Clear::None,
    UserInterface::HorizontalAlignment::Centre
  );
  Report::makeHeadingSort(
    Report::ReportType::MilitaryUnits,
    Report::MilitaryUnitColumn::UnitCost,
    Report::Order::Descending,
    Font::CENTER_JUSTIFY,
    headingArea(UserInterface::MilitaryReport::UnitList::UnitCost::column()),
    _("Unit Cost")
  );
  UserInterface::printText(
    font_san,
    _("Yearly Expense"),
    UserInterface::MilitaryReport::UnitList::TotalCost::column().inner(0, 3),
    UserInterface::Clear::None,
    UserInterface::HorizontalAlignment::Centre
  );
  Report::makeHeadingSort(
    Report::ReportType::MilitaryUnits,
    Report::MilitaryUnitColumn::YearlyExpense,
    Report::Order::Descending,
    Font::CENTER_JUSTIFY,
    headingArea(UserInterface::MilitaryReport::UnitList::TotalCost::column()),
    _("Yearly Expense")
  );
}

void printMilitaryReportCostLine(
  const UserInterface::Rectangle rowArea,
  const int unitID,
  const int unitCount
) {
  const auto viewedNation7kaaRecordNumber = info.viewing_nation_recno;

  const auto totalYearyCost = yearlyUnitExpense(unitID, unitCount);

  const auto unitCostCell = rowArea.intersection(
    Ambition::UserInterface::MilitaryReport::UnitList::UnitCost::columnContents()
  );

  Ambition::UserInterface::printText(
    font_san,
    _("$"),
    unitCostCell,
    Ambition::UserInterface::Clear::None,
    Ambition::UserInterface::HorizontalAlignment::Left
  );
  Ambition::UserInterface::printText(
    font_san,
    format("%'d", yearlyUnitCost(unitID)),
    unitCostCell,
    Ambition::UserInterface::Clear::None,
    Ambition::UserInterface::HorizontalAlignment::Right
  );

  const auto totalCostValueCell = rowArea.intersection(
    Ambition::UserInterface::MilitaryReport::UnitList::TotalCost::value()
  );

  Ambition::UserInterface::printText(
    font_san,
    _("$"),
    totalCostValueCell,
    Ambition::UserInterface::Clear::None,
    Ambition::UserInterface::HorizontalAlignment::Left
  );
  Ambition::UserInterface::printText(
    font_san,
    format("%'d", totalYearyCost),
    totalCostValueCell,
    Ambition::UserInterface::Clear::None,
    Ambition::UserInterface::HorizontalAlignment::Right
  );

  const auto totalCostPercentageCell = rowArea.intersection(
    Ambition::UserInterface::MilitaryReport::UnitList::TotalCost::percentage()
  );

  Ambition::UserInterface::printText(
    font_san,
    "(",
    totalCostPercentageCell,
    Ambition::UserInterface::Clear::None,
    Ambition::UserInterface::HorizontalAlignment::Left
  );
  const auto percentage = totalYearyCost
    / nation_array[viewedNation7kaaRecordNumber]->fixed_expense_365days()
    * 100;
  Ambition::UserInterface::printText(
    font_san,
    format(
      percentage < 1 ? "%#.2g%%)" : "%#.3g%%)",
      percentage
    ),
    totalCostPercentageCell,
    Ambition::UserInterface::Clear::None,
    Ambition::UserInterface::HorizontalAlignment::Right
  );
}

void printMilitaryReportTotalCost(
  const UserInterface::Rectangle rowArea
) {
  const auto viewedNation7kaaRecordNumber = info.viewing_nation_recno;

  auto totalUnitCost
    = GENERAL_YEAR_SALARY
    * Polity::getBy7kaaRecordNumber(viewedNation7kaaRecordNumber)
      ->nonSpyGeneralCount();
  for (auto unitId = 1; unitId <= MAX_UNIT_TYPE; unitId++) {
    const auto unitInfo = unit_res[unitId];

    if (!unitInfo->race_id) {
      totalUnitCost
        += unitInfo->year_cost
        * unitInfo->nation_unit_count_array[
          viewedNation7kaaRecordNumber - 1
        ];
    }
  }

  const auto totalCostCell = rowArea.intersection(
    Ambition::UserInterface::MilitaryReport::UnitList::TotalCost::value()
  );

  Ambition::UserInterface::printText(
    font_san,
    _("$"),
    totalCostCell,
    Ambition::UserInterface::Clear::None,
    Ambition::UserInterface::HorizontalAlignment::Left
  );
  Ambition::UserInterface::printText(
    font_san,
    format("%'d", totalUnitCost),
    totalCostCell,
    Ambition::UserInterface::Clear::None,
    Ambition::UserInterface::HorizontalAlignment::Right
  );

  const auto typeCostPercentageCell = rowArea.intersection(
    Ambition::UserInterface::MilitaryReport::UnitList::TotalCost::percentage()
  );

  Ambition::UserInterface::printText(
    font_san,
    "(",
    typeCostPercentageCell,
    Ambition::UserInterface::Clear::None,
    Ambition::UserInterface::HorizontalAlignment::Left
  );
  const auto percentage = totalUnitCost
    / nation_array[viewedNation7kaaRecordNumber]->fixed_expense_365days()
    * 100;
  Ambition::UserInterface::printText(
    font_san,
    format(
      percentage < 1 ? "%#.2g%%)" : "%#.3g%%)",
      percentage
    ),
    typeCostPercentageCell,
    Ambition::UserInterface::Clear::None,
    Ambition::UserInterface::HorizontalAlignment::Right
  );
}

void printVillagesReportTownHeadings(
  const int top
) {
  using namespace UserInterface::Report::Villages::Towns;
  using Report::Order;

  const auto print = [top](
    const int column,
    const Order firstOrder,
    const int left,
    const int right,
    const char* text
  ) {
    Report::printHeading(
      Report::ReportType::VillagesTowns,
      column,
      firstOrder,
      left,
      top,
      right,
      text
    );
  };

  print(
    Report::TownColumn::Name,
    Order::Ascending,
    nameLeft(),
    villagersLeft(),
    _("Village")
  );
  print(
    Report::TownColumn::Villagers,
    Order::Descending,
    villagersLeft(),
    peasantsLeft(),
    _("Villagers")
  );
  print(
    Report::TownColumn::Peasants,
    Order::Descending,
    peasantsLeft(),
    loyaltyLeft(),
    _("Peasants")
  );
  print(
    Report::TownColumn::Loyalty,
    Order::Ascending,
    loyaltyLeft(),
    goodsLeft(),
    _("Loyalty")
  );
  print(
    Report::TownColumn::Goods,
    Order::Ascending,
    goodsLeft(),
    racesLeft(),
    _("Goods")
  );
  print(
    Report::TownColumn::Races,
    Order::Ascending,
    racesLeft(),
    rowsRight(),
    _("Races")
  );
}

void printVillagesReportTown(
  Town* _7kaaTown,
  const int top
) {
  using namespace UserInterface::Report::Villages::Towns;

  constexpr auto COLUMN_GAP = 4;

  font_san.put(
    nameLeft(),
    top,
    _7kaaTown->town_name(),
    0,
    villagersColumn().start.left - COLUMN_GAP
  );

  printVillagesReportTownPopulations(
    top,
    _7kaaTown->population,
    _7kaaTown->jobless_population
  );
  if (_7kaaTown->population >= MAX_TOWN_GROWTH_POPULATION) {
    font_san.put(
      villagersColumn().end.left + COLUMN_GAP + 1,
      top,
      // TRANSLATORS: Beside the number of villagers of a Village that has
      // reached its maximum population.  Space is limited.
      _("Full"),
      0,
      peasantsLeft() - COLUMN_GAP
    );
  }

  /* Loyalty, and what it is moving to in the same way as elsewhere. */
  const auto loyalty = _7kaaTown->average_loyalty();
  const auto targetLoyalty = _7kaaTown->average_target_loyalty();
  const auto loyaltyEnd = font_san.put(loyaltyLeft(), top, loyalty);
  if (loyalty != targetLoyalty) {
    constexpr auto ARROW_WIDTH = 10;
    image_icon.put_back(
      loyaltyEnd + 2,
      top,
      targetLoyalty > loyalty ? "ARROWUP" : "ARROWDWN"
    );
    font_san.put(loyaltyEnd + 2 + ARROW_WIDTH, top, targetLoyalty);
  }

  /* Each kind of goods has its own place, so that a missing one is noticed. */
  constexpr auto PRODUCT_WIDTH = 13;
  const auto purchase = QualityOfLife::of(_7kaaTown).productPurchase;
  for (auto i = 0; i < MAX_PRODUCT; i++) {
    if (purchase[i] > 0) {
      vga_back.put_bitmap(
        goodsLeft() + PRODUCT_WIDTH * i,
        top + 1,
        raw_res.small_product_icon(i + 1)
      );
    }
  }
  font_san.put(
    goodsLeft() + PRODUCT_WIDTH * MAX_PRODUCT,
    top,
    format("%d%%", static_cast<int>(_7kaaTown->quality_of_life)).c_str()
  );

  std::vector<int> raceIds;
  for (auto raceId = 1; raceId <= MAX_RACE; raceId++) {
    if (_7kaaTown->race_pop_array[raceId - 1] > 0) {
      raceIds.push_back(raceId);
    }
  }
  /* The icons overlap if there is no room for them side by side. */
  const auto iconSpacing = std::min<int>(
    RACE_ICON_WIDTH + 2,
    (rowsRight() - racesLeft() - RACE_ICON_WIDTH)
      / std::max<int>(raceIds.size() - 1, 1)
  );
  auto iconLeft = racesLeft();
  for (const auto raceId : raceIds) {
    vga_back.put_bitmap(iconLeft, top - 2, race_res[raceId]->icon_bitmap_ptr);
    iconLeft += iconSpacing;
  }
}

void printVillagesReportTownPopulations(
  const int top,
  const int villagers,
  const int peasants
) {
  using namespace UserInterface::Report::Villages::Towns;

  const auto rowArea = UserInterface::Rectangle::fromPixel(
    {
      .left = area().start.left,
      .top = top,
    },
    {
      .width = area().width(),
      .height = 21,
    }
  );

  UserInterface::printText(
    font_san,
    format("%'d", villagers),
    rowArea.intersection(villagersColumn()),
    UserInterface::Clear::None,
    UserInterface::HorizontalAlignment::Right
  );

  UserInterface::printText(
    font_san,
    format("%'d", peasants),
    rowArea.intersection(peasantsColumn()),
    UserInterface::Clear::None,
    UserInterface::HorizontalAlignment::Right
  );
}

void printVillagesReportUpperTotals(
  const int totalVillagers,
  const int totalPeasants,
  Nation* target7kaaNation
) {
  using namespace UserInterface::Report::Villages::Towns;

  UserInterface::printText(
    font_san,
    format("%'d", totalVillagers),
    upperTotalTextArea().intersection(villagersColumn()),
    UserInterface::Clear::None,
    UserInterface::HorizontalAlignment::Right
  );

  UserInterface::printText(
    font_san,
    format("%'d", totalPeasants),
    upperTotalTextArea().intersection(peasantsColumn()),
    UserInterface::Clear::None,
    UserInterface::HorizontalAlignment::Right
  );

  const auto surplusPeasantCount
    = (target7kaaNation->yearly_food_production()
      - target7kaaNation->yearly_food_consumption())
    / PEASANT_FOOD_YEAR_PRODUCTION;
  UserInterface::printText(
    font_san,
    format(_("Surplus Peasants: %'d"), surplusPeasantCount),
    surplusTextArea(),
    UserInterface::Clear::None,
    UserInterface::HorizontalAlignment::Left
  );
}

void printWarMachineInBuildingInformation(
  const Worker* _7kaaWorker
) {
  constexpr UserInterface::Size FIELD_NAME_SIZE = {
    .width = 98,
    .height = 16,
  };
  constexpr UserInterface::Size FIELD_VALUE_SIZE = {
    .width = 88,
    .height = 16,
  };
  constexpr UserInterface::Size TOTAL_SIZE = {
    .width = FIELD_NAME_SIZE.width + FIELD_VALUE_SIZE.width + 4,
    .height = FIELD_NAME_SIZE.height * 2,
  };

  const auto FIELD_AREAS
    = UserInterface::infoPaneContents()
    .inner(4)
    .inner(0, 174, 0, 0)
    .inner(2)
    .internal(TOTAL_SIZE);

  const auto FIELD_1_NAME_AREA = FIELD_AREAS.internal(FIELD_NAME_SIZE);
  const auto FIELD_1_VALUE_AREA = FIELD_AREAS.internal(
    FIELD_VALUE_SIZE,
    UserInterface::HorizontalAlignment::Right
  );
  const auto FIELD_2_NAME_AREA
    = FIELD_AREAS
    .inner(0, FIELD_NAME_SIZE.height, 0, 0)
    .internal(FIELD_NAME_SIZE);
  const auto FIELD_2_VALUE_AREA
    = FIELD_AREAS
    .inner(0, FIELD_NAME_SIZE.height, 0, 0)
    .internal(
      FIELD_VALUE_SIZE,
      UserInterface::HorizontalAlignment::Right
    );

  if (!Unit::isWarMachine(_7kaaWorker)) {
    UserInterface::printText(
      font_san,
      _("Loyalty"),
      FIELD_1_NAME_AREA,
      UserInterface::Clear::EntireArea
    );
    UserInterface::printText(
      font_san,
      _("Leadership"),
      FIELD_2_NAME_AREA,
      UserInterface::Clear::EntireArea
    );
    return;
  }

  const auto _7kaaUnitInformation = unit_res[_7kaaWorker->unit_id];

  UserInterface::printText(
    font_san,
    _("Yearly Upkeep"),
    FIELD_1_NAME_AREA,
    UserInterface::Clear::EntireArea
  );
  UserInterface::printText(
    font_san,
    format("$%'d", _7kaaUnitInformation->year_cost),
    FIELD_1_VALUE_AREA,
    UserInterface::Clear::EntireArea
  );

  UserInterface::printText(
    font_san,
    _("Attack Range"),
    FIELD_2_NAME_AREA,
    UserInterface::Clear::EntireArea
  );
  UserInterface::printText(
    font_san,
    format("%'d", Unit::attackRange(_7kaaWorker)),
    FIELD_2_VALUE_AREA,
    UserInterface::Clear::EntireArea
  );
}

int printWarMachineInformation(
  const ::Unit* _7kaaUnit,
  const int refreshFlag
) {
  const UserInterface::Size SIZE = {
    .width = UserInterface::infoPaneContents().width(),
    .height = 42,
  };
  const auto AREA
    = UserInterface::infoPaneContents()
    .inner(0, 98, 0, 0)
    .internal(SIZE);
  const UserInterface::Size FIELD_SIZE = {
    .width = AREA.width(),
    .height = 16,
  };
  const UserInterface::Size NAME = {
    .width = 100,
    .height = FIELD_SIZE.height,
  };

  const auto FIELD_1_AREA
    = AREA
    .inner(4)
    .internal(FIELD_SIZE);
  const auto FIELD_2_AREA
    = AREA
    .inner(4)
    .inner(0, FIELD_SIZE.height, 0, 0)
    .internal(FIELD_SIZE);

  const auto _7kaaUnitInformation = unit_res[_7kaaUnit->unit_id];

  if (refreshFlag == INFO_REPAINT) {
    UserInterface::drawPanel(AREA);
  }

  font_san.field(
    FIELD_1_AREA.start.left,
    FIELD_1_AREA.start.top,
    _("Yearly Upkeep"),
    FIELD_1_AREA.inner(NAME.width, 0, 0, 0).start.left,
    _7kaaUnitInformation->year_cost,
    2,
    FIELD_1_AREA.end.left,
    refreshFlag
  );

  font_san.field(
    FIELD_2_AREA.start.left,
    FIELD_2_AREA.start.top,
    _("Attack Range"),
    FIELD_2_AREA.inner(NAME.width, 0, 0, 0).start.left,
    Unit::attackRange(_7kaaUnit),
    1,
    FIELD_2_AREA.end.left,
    refreshFlag
  );

  return SIZE.height + 1;
}

void printStealReportsEstimate(
  const ::Spy* _7kaaSpy,
  const char report
) {
  const auto panelArea
    = UserInterface::infoPaneContents()
    .inner(0, 41, 0, 0)
    .inner(4)
    .internal(
      {
        .width = UserInterface::infoPaneContents().width() - 8,
        .height = 44,
      },
      UserInterface::HorizontalAlignment::Left,
      UserInterface::VerticalAlignment::Top
    );
  const auto textArea = panelArea.inner(4);

  const int estimatedChance = std::round(
    std::min(
      99.0, /* You know what happens if you tell people 100%. */
      Ambition::Spy::stealReportEspaceChanceEstimate(
        _7kaaSpy,
        report
      ) * 100
    )
  );

  UserInterface::drawPanel(panelArea);
  UserInterface::printParagraph(
    font_std,
    format(
      _("Your spy estimates an escape chance of %d%%."),
      estimatedChance
    ),
    textArea,
    DEFAULT_LINE_SPACE,
    UserInterface::Clear::None,
    UserInterface::HorizontalAlignment::Centre,
    UserInterface::VerticalAlignment::Centre
  );
}


namespace Vga {

bool shouldDrawBuildingInformationPanel(
  const Firm* _7kaaFirm
) {
  if (!world.get_loc(_7kaaFirm->center_x, _7kaaFirm->center_y)->explored()) {
    return false;
  }

  if (_7kaaFirm->under_construction) {
    return false;
  }

  if (::config.help_mode == NO_HELP) {
    return false;
  }

  if (::config.help_mode == BRIEF_HELP
    && firm_array.selected_recno != _7kaaFirm->firm_recno
    && !UserInterface::mouseCursorInArea(buildingArea(_7kaaFirm))
  ) {
    return false;
  }

  if (!UserInterface::worldViewport().intersects(informationPanelArea(_7kaaFirm))) {
    return false;
  }

  return true;
}
bool shouldDrawBuildingInformationPanel(
  const Town* _7kaaTown
) {
  if (!world.get_loc(_7kaaTown->center_x, _7kaaTown->center_y)->explored()) {
    return false;
  }

  if (::config.help_mode == NO_HELP) {
    return false;
  }

  if (::config.help_mode == BRIEF_HELP
    && town_array.selected_recno != _7kaaTown->town_recno
    && !UserInterface::mouseCursorInArea(buildingArea(_7kaaTown))
  ) {
    return false;
  }

  if (!UserInterface::worldViewport().intersects(informationPanelArea(_7kaaTown))) {
    return false;
  }

  return true;
}

} // namespace Ambition::Vga

void unlockBuffer(
  VgaBuf& buffer
) {
  constexpr auto TARGET_FPS = 60;
  constexpr auto MILLISECONDS_PER_FRAME = 1000 / TARGET_FPS;

  static auto nextFlipTick = SDL_GetTicks64();

  const auto currentTick = SDL_GetTicks64();
  if (currentTick >= nextFlipTick) {
    nextFlipTick = currentTick + MILLISECONDS_PER_FRAME;

    if (buffer.buf_locked) {
      /* Tooltips are only on the screen for the flip, so that nothing drawing
       * onto the front buffer between frames ever draws over or saves them. */
      const auto tooltipDrawn
        = buffer.is_front && UserInterface::Tooltip::drawBeforeFlip(buffer);

      buffer.unlock_buf();

      if (tooltipDrawn) {
        /* Drawing needs the buffer locked, but unlock_buf() would flip it
         * again, so lock it only in name, as is done below. */
        buffer.buf_locked = 1;
        UserInterface::Tooltip::eraseAfterFlip(buffer);
        buffer.buf_locked = 0;
      }
    }
  } else {
    buffer.buf_locked = 0;
  }
}

namespace Vga {

std::string versionMismatchExtraMessage(
) {
  return format(
    _(
      // TRANSLATORS: … You have a version compatible with 7kfans' 7kaa <version
      // number>. … Your config.txt file can be found here: <config directory
      // path and path separator>config.txt …
      // The name of the file—config.txt—does not change with language.
      "Your game version may not match the host's version."
      "\nYou have a version compatible with 7kfans' 7kaa %s."
      "\nOr, if your versions do match (check the bottom-right of the main"
      " menu), you may have incompatible config.txt settings."
      "\nYour config.txt file can be found here: %sconfig.txt"
      "\n(The path has been copied to your clipboard.)"
    ),
    GAME_VERSION_STR,
    Ambition::DirectoryPath::config().string().c_str()
  );
}

} // namespace Ambition::Vga


/* Private functions. */

int calculateFirmFrame(
  const Firm* firm
) {
  constexpr auto STEPS_PER_SECOND = 12;
  constexpr auto MILLISECONDS_PER_STEP = 1000 / STEPS_PER_SECOND;

  const auto firmBuild = firm_res.get_build(firm->firm_build_id);

  const auto startingFrame = firmBuild->animate_full_size ? 1 : 2;
  const auto animatedFrameCount = firmBuild->frame_count - startingFrame + 1;

  auto totalSteps = 0u;

  unsigned short frameSteps[animatedFrameCount];
  for (int i = 0; i < animatedFrameCount; i++) {
    frameSteps[i] = 1 + firmBuild->frame_delay(i + 1);
    totalSteps += frameSteps[i];
  }

  auto step
    = (SDL_GetTicks64() / MILLISECONDS_PER_STEP
      + firm->firm_recno)
    % totalSteps;

  auto frame = startingFrame;
  while(step > frameSteps[frame - startingFrame]) {
    step -= frameSteps[frame - startingFrame];
    frame++;
  }

  return frame;
}

void drawHitbar(
  const bool isOwn,
  const char baseColour,
  const double filledFraction,
  const int x,
  const int y,
  const int width,
  const int height
) {
  const auto HITBAR_LIGHT_BORDER_COLOUR = baseColour;
  const auto HITBAR_DARK_BORDER_COLOUR = baseColour + 3;
  const auto HITBAR_BODY_COLOUR = baseColour + 1;

  constexpr auto EMPTY_BASE_COLOUR = 0x40;
  constexpr auto EMPTY_LIGHT_BORDER_COLOUR = EMPTY_BASE_COLOUR + 11;
  constexpr auto EMPTY_DARK_BORDER_COLOUR = EMPTY_BASE_COLOUR + 3;
  constexpr auto EMPTY_BODY_COLOUR = EMPTY_BASE_COLOUR + 7;

  auto dataPtr = sys.common_data_buf;
  const auto pitch = width;
  /** The separating point between the filled and empty areas. */
  const int emptyX = (width - 1) * filledFraction;

  *((short*)dataPtr) = pitch;
  *(((short*)dataPtr)+1) = height;

  dataPtr += sizeof(short) * 2;

  const auto bottomY = height - 1;
  const auto darkY = bottomY - (height >= 5 ? 1 : 0);

#define drawBar(x1, y1, x2, y2, colour) \
  IMGbar(dataPtr, pitch, (x1), (y1), (x2), (y2), (colour))

  // Light left line filled.
  drawBar(0, 0, 0, bottomY, HITBAR_LIGHT_BORDER_COLOUR);

  // Light top line filled.
  drawBar(0, 0, emptyX, 0, HITBAR_LIGHT_BORDER_COLOUR);
  // Light top line empty.
  if (emptyX < width - 1) {
    drawBar(emptyX + 1, 0, width - 1, 0, EMPTY_LIGHT_BORDER_COLOUR);
  }

  // Dark right line.
  if (emptyX == width - 1) { // Filled.
    drawBar(width - 1, 1, width - 1, darkY, HITBAR_DARK_BORDER_COLOUR);
  } else { // Empty.
    drawBar(width - 1, 1, width - 1, darkY, EMPTY_DARK_BORDER_COLOUR);
  }

  // Bar body filled.
  drawBar(1, 1, std::min(emptyX, width - 2), darkY, HITBAR_BODY_COLOUR);
  // Bar body empty.
  if (emptyX < width - 2) {
    drawBar(emptyX + 1, 1, width - 2, darkY, EMPTY_BODY_COLOUR);
  }

  // Dark bottom line filled.
  drawBar(1, darkY, emptyX, bottomY, HITBAR_DARK_BORDER_COLOUR);
  // Dark bottom line empty.
  if (emptyX < width - 1) {
    drawBar(emptyX + 1, darkY, width - 1, bottomY, EMPTY_DARK_BORDER_COLOUR);
  }

  world.zoom_matrix->put_bitmap_clip(x, y, sys.common_data_buf);

  drawHitbarOutline(isOwn, x, y, pitch, height);
}

void drawHitbarOutline(
  const bool isOwn,
  const int x,
  const int y,
  const int width,
  const int height
) {
  const auto pitch = width + 2;

  auto dataPtr = sys.common_data_buf;

  *((short*)dataPtr) = pitch;
  *(((short*)dataPtr) + 1) = height + 2;

  dataPtr += sizeof(short) * 2;

  const auto outlineColour = isOwn ? VGA_LIGHT_GREEN : VGA_RED;
  const auto shadowColour = outlineColour + 3;

  IMGbar(dataPtr, pitch, 1, 1, width, height, 0xFF);
  IMGbar(dataPtr, pitch, 0, 0, width + 1, 0, outlineColour);
  IMGbar(dataPtr, pitch, 0, 0, 0, height, outlineColour);
  IMGbar(dataPtr, pitch, 0, height + 1, width + 1, height + 1, shadowColour);
  IMGbar(dataPtr, pitch, width + 1, 1, width + 1, height + 1, shadowColour);

  world.zoom_matrix->put_bitmap_clip(x - 1, y - 1, sys.common_data_buf);
}


namespace Vga {

UserInterface::Rectangle buildingArea(
  const Firm* _7kaaFirm
) {
  return UserInterface::Rectangle::fromWorldRectangle(
    Coordinates::Rectangle::from7kaaRectangle(
      { .x = _7kaaFirm->loc_x1, .y = _7kaaFirm->loc_y1 },
      { .x = _7kaaFirm->loc_x2, .y = _7kaaFirm->loc_y2 }
    )
  );
}
UserInterface::Rectangle buildingArea(
  const Town* _7kaaTown
) {
  return UserInterface::Rectangle::fromWorldRectangle(
    Coordinates::Rectangle::from7kaaRectangle(
      { .x = _7kaaTown->loc_x1, .y = _7kaaTown->loc_y1 },
      { .x = _7kaaTown->loc_x2, .y = _7kaaTown->loc_y2 }
    )
  );
}

void drawIfHoveringIcon(
  const UserInterface::Rectangle& area,
  char* const bitmap
) {
  const auto iconArea = area.internal(
    UserInterface::bitmapSize(bitmap),
    UserInterface::HorizontalAlignment::Centre,
    UserInterface::VerticalAlignment::Centre
  );

  if (!UserInterface::mouseCursorInArea(iconArea)) {
    return;
  }

  world.zoom_matrix->put_bitmap_clip(
    iconArea.start.left,
    iconArea.start.top,
    bitmap
  );
}

UserInterface::Rectangle informationPanelArea(
  const Firm* _7kaaFirm
) {
  const auto firmArea = buildingArea(_7kaaFirm);

  constexpr auto BUILDER_ICON_CLEARANCE = 12;
  constexpr auto PANEL_SIDE_MARGINS = 2 * 8;
  const auto height = _7kaaFirm->firm_id == FIRM_BASE ? 70 : 54;

  return (
    firmArea
    .inner({ .top = BUILDER_ICON_CLEARANCE })
    .internal(
      { .width = firmArea.width() - PANEL_SIDE_MARGINS, .height = height },
      UserInterface::HorizontalAlignment::Centre,
      UserInterface::VerticalAlignment::Centre
    )
  );
}
UserInterface::Rectangle informationPanelArea(
  const Town* _7kaaTown
) {
  const auto townArea = buildingArea(_7kaaTown);

  constexpr auto PANEL_SIDE_MARGINS = 2 * 8;
  constexpr auto PANEL_HEIGHT = 70;

  return townArea.internal(
    { .width = townArea.width() - PANEL_SIDE_MARGINS, .height = PANEL_HEIGHT },
    UserInterface::HorizontalAlignment::Centre,
    UserInterface::VerticalAlignment::Centre
  );
}

} // namespace Ambition::Vga

} // namespace Ambition
