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
 * Implementation file for Ambition::Trade: the list of Caravans or ships in the
 * Trade report.
 */

#define _AMBITION_IMPLEMENTATION
#include "Ambition_trade_report.hh"

#include <algorithm>
#include <string>
#include <vector>

#include "pragma_silence_7kaa_warnings.hh"
#include "COLOR.h"
#include "gettext.h"
#include "OFIRMA.h"
#include "OFIRMRES.h"
#include "OFONT.h"
#include "OIMGRES.h"
#include "OINFO.h"
#include "ONATIONA.h"
#include "ORAWRES.h"
#include "OTOWNRES.h"
#include "OU_CARA.h"
#include "OU_MARI.h"
#include "OVGABUF.h"
#pragma GCC diagnostic pop

#include "Ambition_report.hh"
#include "Ambition_trade_route.hh"
#include "Ambition_user_interface.hh"
#include "format.hh"


namespace Ambition::Trade {

namespace {

using namespace UserInterface::Report::Trade::Traders;

constexpr auto COLUMN_GAP = 4;
/** The nation colour before the name of a stop. */
constexpr auto COLOUR_WIDTH = 16;
constexpr auto GOODS_ICON_WIDTH = 12;

/** What the report needs of a Caravan or a trade ship. */
struct Trader {
  std::vector<const ::TradeStop*> stops;
  const short* rawQuantities;
  const short* productQuantities;
};

template<typename _7kaaTrader>
Trader traderOf(
  const _7kaaTrader* trader
) {
  Trader result = {
    .stops = {},
    .rawQuantities = trader->raw_qty_array,
    .productQuantities = trader->product_raw_qty_array,
  };
  for (auto i = 0; i < trader->stop_defined_num; i++) {
    result.stops.push_back(&trader->stop_array[i]);
  }
  return result;
}

/** Whether a sort of goods has a place among the pick-up settings of a stop. */
bool picksUp(
  const ::TradeStop* stop,
  const int firstPickUpType,
  const int index
) {
  return stop->pick_up_array[firstPickUpType + index - 1];
}

/** @return Where the icons end. */
int drawPickUpIcons(
  const ::TradeStop* stop,
  const int left,
  const int top
) {
  auto end = left;
  const auto draw = [&end, top](
    char* bitmap,
    const int width
  ) {
    vga_back.put_bitmap(end, top, bitmap);
    end += width;
  };

  if (stop->pick_up_type == AUTO_PICK_UP) {
    draw(image_icon.get_ptr("AUTOPICK"), 2 * GOODS_ICON_WIDTH);
    return end;
  }
  if (stop->pick_up_type == NO_PICK_UP) {
    draw(image_icon.get_ptr("NOPICK"), GOODS_ICON_WIDTH);
    return end;
  }

  for (auto i = 0; i < MAX_RAW; i++) {
    if (picksUp(stop, PICK_UP_RAW_FIRST, i)) {
      draw(raw_res.small_raw_icon(i + 1), GOODS_ICON_WIDTH);
    }
  }
  for (auto i = 0; i < MAX_PRODUCT; i++) {
    if (picksUp(stop, PICK_UP_PRODUCT_FIRST, i)) {
      draw(raw_res.small_product_icon(i + 1), GOODS_ICON_WIDTH);
    }
  }
  return end;
}

/**
 * Print a name with the number that tells it from others, cutting off the name
 * and not the number if there is no room for both.
 *
 * @return Where the text ends.
 */
int printNumberedName(
  const std::string& name,
  const std::string& number,
  const int left,
  const int top,
  const int right
) {
  const auto nameEnd = font_san.put(
    left,
    top,
    name.c_str(),
    0,
    right - font_san.text_width(number.c_str())
  );
  return font_san.put(nameEnd, top, number.c_str());
}

/**
 * Print the name of a firm, or if that is too long, only its Town and number.
 *
 * @return Whether the whole name has been printed.
 */
bool printFirmName(
  Firm* _7kaaFirm,
  const int left,
  const int top,
  const int right
) {
  const std::string name = _7kaaFirm->firm_name();
  if (font_san.text_width(name.c_str()) <= right - left
    || !_7kaaFirm->closest_town_name_id
  ) {
    font_san.put(left, top, name.c_str(), 0, right);
    return true;
  }

  printNumberedName(
    town_res.get_name(_7kaaFirm->closest_town_name_id),
    _7kaaFirm->firm_name_instance_id > 1
      ? format(" %d", _7kaaFirm->firm_name_instance_id)
      : std::string(),
    left,
    top,
    right
  );
  return false;
}

void printStop(
  const ::TradeStop* stop,
  const int left,
  const int top,
  const int right
) {
  if (firm_array.is_deleted(stop->firm_recno)) {
    return;
  }

  const auto firm = firm_array[stop->firm_recno];
  nation_array[firm->nation_recno]->disp_nation_color(left, top);

  const auto textLeft = left + COLOUR_WIDTH;
  if (!rowsHaveTwoLines()) {
    /* The icons are below each other, and all kinds of goods have room. */
    const auto iconsLeft
      = right - (MAX_RAW + MAX_PRODUCT) * GOODS_ICON_WIDTH;
    printFirmName(firm, textLeft, top, iconsLeft - COLUMN_GAP);
    drawPickUpIcons(stop, iconsLeft, top);
    return;
  }

  const auto hasWholeName = printFirmName(firm, textLeft, top, right);
  const auto lowerTop = top + LINE_HEIGHT;
  const auto iconsEnd = drawPickUpIcons(stop, textLeft, lowerTop);

  /* Most stops are at Markets, and all those of ships at Harbors. */
  if (!hasWholeName
    && (firm->firm_id == FIRM_MINE || firm->firm_id == FIRM_FACTORY)
  ) {
    font_san.put(
      iconsEnd + COLUMN_GAP,
      lowerTop,
      _(firm_res[firm->firm_id]->short_name),
      0,
      right
    );
  }
}

void printGoods(
  const Trader& trader,
  const int left,
  const int top,
  const int right
) {
  constexpr auto WIDTH = 36;
  constexpr auto QUANTITY_LEFT = 14;

  auto goodsLeft = left;
  auto goodsTop = top;
  const auto print = [&](
    char* bitmap,
    const int quantity
  ) {
    if (goodsLeft + WIDTH > right) {
      goodsLeft = left;
      goodsTop += LINE_HEIGHT;
    }
    vga_back.put_bitmap(goodsLeft, goodsTop, bitmap);
    font_san.put(goodsLeft + QUANTITY_LEFT, goodsTop - 1, quantity);
    goodsLeft += WIDTH;
  };

  for (auto i = 0; i < MAX_RAW; i++) {
    if (trader.rawQuantities[i] > 0) {
      print(raw_res.small_raw_icon(i + 1), trader.rawQuantities[i]);
    }
  }
  for (auto i = 0; i < MAX_PRODUCT; i++) {
    if (trader.productQuantities[i] > 0) {
      print(raw_res.small_product_icon(i + 1), trader.productQuantities[i]);
    }
  }
}

void drawEmptyLabel(
  const int left,
  const int top
) {
  constexpr auto PADDING = 3;
  constexpr auto HEIGHT = 13;
  /** The gold of a stock bar. */
  constexpr auto COLOUR = VGA_YELLOW + 1;

  // TRANSLATORS: Marks a Caravan that has been travelling without loading or
  // unloading any goods.  Space is limited.
  const auto text = pgettext("Caravan", "Empty");
  vga_back.bar(
    left,
    top - 1,
    left + font_san.text_width(text) + 2 * PADDING,
    top - 1 + HEIGHT,
    COLOUR
  );
  font_san.put(left + PADDING, top, text);
}

} // namespace


void printReportHeadings(
  const bool ofShips,
  const int top
) {
  const auto print = [top](
    const int column,
    const Report::Order firstOrder,
    const int left,
    const int right,
    const char* text
  ) {
    Report::printHeading(
      Report::ReportType::TradeTraders,
      column,
      firstOrder,
      left,
      top,
      right,
      text
    );
  };

  using Report::Order;
  namespace Column = Report::TraderColumn;

  print(
    Column::Name,
    Order::Ascending,
    nameLeft(),
    hitPointsLeft(),
    ofShips ? _("Ship") : _("Caravan")
  );
  print(
    Column::HitPoints,
    Order::Ascending,
    hitPointsLeft(),
    stopLeft(0),
    _("Hit Points")
  );
  print(Column::Stop1, Order::Ascending, stopLeft(0), stopLeft(1), _("Stop 1"));
  print(Column::Stop2, Order::Ascending, stopLeft(1), stopLeft(2), _("Stop 2"));
  print(Column::Stop3, Order::Ascending, stopLeft(2), stopLeft(3), _("Stop 3"));
  print(
    Column::Goods,
    Order::Descending,
    goodsLeft(),
    rowsRight(),
    _("Goods Carried")
  );
}

void printReportRow(
  ::Unit* _7kaaTrader,
  const bool idle,
  const int top
) {
  const auto caravan = _7kaaTrader->unit_id == UNIT_CARAVAN
    ? static_cast<UnitCaravan*>(_7kaaTrader)
    : nullptr;
  const auto trader = caravan
    ? traderOf(caravan)
    : traderOf(static_cast<UnitMarine*>(_7kaaTrader));

  const auto name = std::string(idle ? "*" : "") + _7kaaTrader->unit_name();
  const auto numberStart = std::min(name.rfind(' '), name.size());
  const auto nameEnd = printNumberedName(
    name.substr(0, numberStart),
    name.substr(numberStart),
    nameLeft(),
    top,
    hitPointsLeft() - COLUMN_GAP
  );
  if (caravan && isCaravanEmpty(caravan)) {
    if (rowsHaveTwoLines()) {
      drawEmptyLabel(nameLeft(), top + LINE_HEIGHT);
    } else {
      drawEmptyLabel(nameEnd + 2 * COLUMN_GAP, top);
    }
  }

  font_san.put(
    hitPointsLeft(),
    top,
    format(
      "%d/%d",
      static_cast<int>(_7kaaTrader->hit_points),
      static_cast<int>(_7kaaTrader->max_hit_points)
    ).c_str()
  );

  for (auto i = 0; i < static_cast<int>(trader.stops.size()); i++) {
    printStop(trader.stops[i], stopLeft(i), top, stopLeft(i + 1) - COLUMN_GAP);
  }

  printGoods(trader, goodsLeft(), top, rowsRight());
}

void printReportEmptyCaravanTotal(
  const int top
) {
  if (info.viewing_nation_recno != nation_array.player_recno) {
    return;
  }

  font_san.put(
    UserInterface::Report::textLeft() + VideoLayout::reportColumn(380),
    top,
    format(_("Empty Caravans: %d"), emptyCaravanCount()).c_str()
  );
}

} // namespace Ambition::Trade
