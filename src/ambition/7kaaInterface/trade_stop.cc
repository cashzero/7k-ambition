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
 * Implementation file for _7kaaAmbitionInterface::TradeStops.
 *
 * Each stop is a card: its nation colour and name with small Set Stop, View
 * Stop and Delete Stop buttons, then the buttons that choose what to pick up
 * there. Below the stops is the cargo. In 1080p the cards grow with what they
 * hold and the pick-up buttons show the stock at the stop; in 800x600 the
 * cards keep their 60 pixel pitch.
 *
 * Which goods have a pick-up button is unchanged: those that
 * CaravanStop::update_pick_up() and ShipStop::update_pick_up() offer.
 */

#define _AMBITION_IMPLEMENTATION
#include "7kaaInterface/trade_stop.hh"
#include "7kaaInterface/polity.hh"

#include <algorithm>
#include <array>
#include <string>
#include <vector>

#include "pragma_silence_7kaa_warnings.hh"
#include "COLOR.h"
#include "OBUTTON.h"
#include "OF_FACT.h"
#include "OF_MARK.h"
#include "OF_MINE.h"
#include "OFIRMA.h"
#include "OFONT.h"
#include "OHELP.h"
#include "OIMGRES.h"
#include "OINFO.h"
#include "ONATION.h"
#include "OPOWER.h"
#include "OSE.h"
#include "OU_CARA.h"
#include "OU_MARI.h"
#include "OVGA.h"
#include "OWORLD.h"
#include "VideoLayout.h"
#include "gettext.h"
#include "vga_util.h"
#pragma GCC diagnostic pop

#include "Ambition_goods.hh"
#include "Ambition_tooltip.hh"
#include "Ambition_user_interface.hh"
#include "format.hh"


namespace _7kaaAmbitionInterface::TradeStops {

namespace {

using Ambition::Goods::Kind;
using Ambition::Goods::Type;
using Ambition::UserInterface::Rectangle;
using Tooltip = Ambition::UserInterface::Tooltip::Content;

static_assert(MAX_STOP_FOR_SHIP == MAX_STOP_FOR_CARAVAN);
constexpr auto STOP_COUNT = MAX_STOP_FOR_CARAVAN;

// The pick-up id of a kind of goods is its place in the goods order plus one.
static_assert(PICK_UP_RAW_FIRST == 1);
static_assert(PICK_UP_PRODUCT_FIRST == MAX_RAW + 1);
static_assert(MAX_PICK_UP_GOODS == MAX_RAW + MAX_PRODUCT);

constexpr auto PANE_WIDTH = 205;
/** Text and buttons end here, inside the right border of a panel. */
constexpr auto CONTENT_RIGHT = 200;
constexpr auto ICON_SIZE = 10;

/** The Set Stop, View Stop and Delete Stop buttons on the name line. */
constexpr auto ICON_BUTTON_SIZE = 17;
constexpr auto SET_ICON_LEFT = 147;
constexpr auto VIEW_ICON_LEFT = 165;
constexpr auto DELETE_ICON_LEFT = 183;
/** The name of a stop, between its nation colour and the stop buttons. */
constexpr auto NAME_LEFT = 20;
constexpr auto NAME_RIGHT = 141;

/** In 1080p, where the stock starts on a pick-up button, after the goods icon. */
constexpr auto CHIP_STOCK_LEFT = 16;

/** The fill of a pressed pick-up button: the gold of a stock bar. */
constexpr auto PUSHED_COLOUR = VGA_YELLOW + 1;

/**
 * The pictures on the stop buttons, 11 pixels square. '#' is black, 'r' red,
 * 'd' dark red, 'w' white and '.' leaves the button showing.
 */
constexpr auto PICTURE_SIZE = 11;
using Picture = std::array<const char*, PICTURE_SIZE>;

/** A flag on a pole. */
constexpr Picture SET_STOP_PICTURE = {
  ".#.........",
  ".#rrrrrrrr.",
  ".#rrrrrrr..",
  ".#rrrrrr...",
  ".#rrrrrrr..",
  ".#dddddddd.",
  ".#.........",
  ".#.........",
  ".#.........",
  ".#.........",
  "###........",
};

/** A magnifying glass. */
constexpr Picture VIEW_STOP_PICTURE = {
  "..####.....",
  ".#wwww#....",
  "#wwwwww#...",
  "#wwwwww#...",
  "#wwwwww#...",
  "#wwwwww#...",
  ".#wwww##...",
  "..####.##..",
  ".......###.",
  "........###",
  ".........##",
};

/** A cross. */
constexpr Picture DELETE_STOP_PICTURE = {
  "#.........#",
  "##.......##",
  ".##.....##.",
  "..##...##..",
  "...##.##...",
  "....###....",
  "...##.##...",
  "..##...##..",
  ".##.....##.",
  "##.......##",
  "#.........#",
};

/** What the panel needs of a Caravan or a trade ship. */
struct Trader {
  UnitCaravan* caravan = nullptr;
  UnitMarine* ship = nullptr;
  ::Unit* unit = nullptr;
  std::array<::TradeStop*, STOP_COUNT> stops = {};
  int definedStops = 0;
  const short* rawQuantities = nullptr;
  const short* productQuantities = nullptr;
  int capacity = 0;
  int setStopCommand = 0;
  const char* setStopHelp = "";
  const char* viewStopHelp = "";
  const char* deleteStopHelp = "";
};

Trader traderOf(
  UnitCaravan* _7kaaCaravan
) {
  Trader trader;
  trader.caravan = _7kaaCaravan;
  trader.unit = _7kaaCaravan;
  for (auto i = 0; i < STOP_COUNT; i++) {
    trader.stops[i] = &_7kaaCaravan->stop_array[i];
  }
  trader.definedStops = _7kaaCaravan->stop_defined_num;
  trader.rawQuantities = _7kaaCaravan->raw_qty_array;
  trader.productQuantities = _7kaaCaravan->product_raw_qty_array;
  trader.capacity = MAX_CARAVAN_CARRY_QTY;
  trader.setStopCommand = COMMAND_SET_CARAVAN_STOP;
  trader.setStopHelp = "CSETSTOP";
  trader.viewStopHelp = "CGOSTOP";
  trader.deleteStopHelp = "CDELSTOP";
  return trader;
}

Trader traderOf(
  UnitMarine* _7kaaShip
) {
  Trader trader;
  trader.ship = _7kaaShip;
  trader.unit = _7kaaShip;
  for (auto i = 0; i < STOP_COUNT; i++) {
    trader.stops[i] = &_7kaaShip->stop_array[i];
  }
  trader.definedStops = _7kaaShip->stop_defined_num;
  trader.rawQuantities = _7kaaShip->raw_qty_array;
  trader.productQuantities = _7kaaShip->product_raw_qty_array;
  trader.capacity = _7kaaShip->carry_goods_capacity;
  trader.setStopCommand = COMMAND_SET_SHIP_STOP;
  trader.setStopHelp = "SSETSTOP";
  trader.viewStopHelp = "SGOSTOP";
  trader.deleteStopHelp = "SDELSTOP";
  return trader;
}

void setPickUp(
  const Trader& trader,
  const int stopId,
  const int pickUpId
) {
  if (trader.caravan) {
    trader.caravan->set_stop_pick_up(stopId, pickUpId, COMMAND_PLAYER);
    Polity::caravanRouteChanged(trader.caravan);
  } else {
    trader.ship->set_stop_pick_up(stopId, pickUpId, COMMAND_PLAYER);
  }
}

void deleteStop(
  const Trader& trader,
  const int stopId
) {
  if (trader.caravan) {
    trader.caravan->del_stop(stopId, COMMAND_PLAYER);
    Polity::caravanRouteChanged(trader.caravan);
  } else {
    trader.ship->del_stop(stopId, COMMAND_PLAYER);
  }
}

bool isDefined(
  const ::TradeStop& stop
) {
  return stop.firm_recno && !firm_array.is_deleted(stop.firm_recno);
}

int pickUpId(
  const Type type
) {
  return Ambition::Goods::orderOf(type) + 1;
}

Type goodsOf(
  const int pickUpId
) {
  return Ambition::Goods::at(pickUpId - 1);
}

bool isGoods(
  const int pickUpId
) {
  return pickUpId != AUTO_PICK_UP && pickUpId != NO_PICK_UP;
}

/** The stock of each kind of goods, in the goods order; -1 where none is kept. */
using Stocks = std::array<int, MAX_RAW + MAX_PRODUCT>;

void addStock(
  Stocks& stocks,
  const Type type,
  const float quantity
) {
  auto& stock = stocks[Ambition::Goods::orderOf(type)];
  stock = std::max(stock, 0) + static_cast<int>(quantity);
}

/**
 * The most of any one kind of goods that a firm can hold: what the stock at a
 * stop can reach, adding up the firms linked to a Harbor.
 */
int maximumStock(
  Firm* _7kaaFirm
) {
  if (const auto market = _7kaaFirm->cast_to_FirmMarket()) {
    return static_cast<int>(market->max_stock_qty);
  }
  if (const auto mine = _7kaaFirm->cast_to_FirmMine()) {
    return static_cast<int>(mine->max_stock_qty);
  }
  if (const auto factory = _7kaaFirm->cast_to_FirmFactory()) {
    return static_cast<int>(factory->max_stock_qty);
  }
  return 0;
}

/**
 * Add what a firm offers for pick-up, as the update_pick_up() of the stops
 * finds it: a Mine's raw material, a Factory's product and the goods that a
 * Market has a slot for.
 */
void addFirmStocks(
  Stocks& stocks,
  Firm* _7kaaFirm
) {
  if (const auto market = _7kaaFirm->cast_to_FirmMarket()) {
    for (const auto& goods : market->market_goods_array) {
      if (const auto type = Ambition::Goods::of(goods)) {
        addStock(stocks, *type, goods.stock_qty);
      }
    }
  } else if (const auto mine = _7kaaFirm->cast_to_FirmMine()) {
    if (mine->raw_id) {
      addStock(stocks, { .kind = Kind::Raw, .rawId = mine->raw_id }, mine->stock_qty);
    }
  } else if (const auto factory = _7kaaFirm->cast_to_FirmFactory()) {
    if (factory->product_raw_id) {
      addStock(
        stocks,
        { .kind = Kind::Product, .rawId = factory->product_raw_id },
        factory->stock_qty
      );
    }
  }
}

/** The goods at a defined stop. A Harbor offers those of the firms linked to it. */
Stocks stocksAt(
  const Trader& trader,
  const ::TradeStop& stop
) {
  Stocks stocks;
  stocks.fill(-1);

  const auto firm = firm_array[stop.firm_recno];
  if (!trader.ship) {
    addFirmStocks(stocks, firm);
    return stocks;
  }

  for (auto i = 0; i < firm->linked_firm_count; i++) {
    const auto linkedRecno = firm->linked_firm_array[i];
    if (!firm_array.is_deleted(linkedRecno)) {
      addFirmStocks(stocks, firm_array[linkedRecno]);
    }
  }
  return stocks;
}

/** The most stock that a pick-up button at a defined stop may have to show. */
int maximumStockAt(
  const Trader& trader,
  const ::TradeStop& stop
) {
  const auto firm = firm_array[stop.firm_recno];
  if (!trader.ship) {
    return maximumStock(firm);
  }

  auto maximum = 0;
  for (auto i = 0; i < firm->linked_firm_count; i++) {
    const auto linkedRecno = firm->linked_firm_array[i];
    if (!firm_array.is_deleted(linkedRecno)) {
      maximum += maximumStock(firm_array[linkedRecno]);
    }
  }
  return maximum;
}

std::vector<Type> goodsAt(
  const Trader& trader,
  const ::TradeStop& stop
) {
  const auto stocks = stocksAt(trader, stop);

  std::vector<Type> goods;
  for (auto order = 0; order < Ambition::Goods::count(); order++) {
    if (stocks[order] >= 0) {
      goods.push_back(Ambition::Goods::at(order));
    }
  }
  return goods;
}

int carried(
  const Trader& trader,
  const Type type
) {
  return type.kind == Kind::Raw
    ? trader.rawQuantities[type.rawId - 1]
    : trader.productQuantities[type.rawId - 1];
}

std::vector<Type> cargoOf(
  const Trader& trader
) {
  std::vector<Type> cargo;
  for (auto order = 0; order < Ambition::Goods::count(); order++) {
    const auto type = Ambition::Goods::at(order);
    if (carried(trader, type) > 0) {
      cargo.push_back(type);
    }
  }
  return cargo;
}

/** How many kinds of goods a stop picks up by choice: 0 unless it is selective. */
int selectedCount(
  const ::TradeStop& stop
) {
  if (stop.pick_up_type == AUTO_PICK_UP || stop.pick_up_type == NO_PICK_UP) {
    return 0;
  }

  auto selected = 0;
  for (const auto chosen : stop.pick_up_array) {
    selected += chosen ? 1 : 0;
  }
  return selected;
}

/**
 * Whether a stop picks up nothing: set to Nothing, or choosing goods with
 * none chosen, as when the goods that were chosen are no longer there.
 */
bool picksUpNothing(
  const ::TradeStop& stop
) {
  return stop.pick_up_type != AUTO_PICK_UP && selectedCount(stop) == 0;
}

bool isPushed(
  const ::TradeStop& stop,
  const int pickUpId
) {
  if (pickUpId == AUTO_PICK_UP) {
    return stop.pick_up_type == AUTO_PICK_UP;
  }
  if (pickUpId == NO_PICK_UP) {
    return picksUpNothing(stop);
  }
  return stop.pick_up_array[pickUpId - 1];
}

/** What a stop picks up, for the line beside its Automatic and Nothing buttons. */
std::string pickUpStatus(
  const ::TradeStop& stop
) {
  if (stop.pick_up_type == AUTO_PICK_UP) {
    return _("Automatic");
  }
  if (picksUpNothing(stop)) {
    return _("Nothing");
  }

  const auto selected = selectedCount(stop);
  return format(ngettext("%d selected", "%d selected", selected), selected);
}

int textTop(
  const int top,
  const int height
) {
  return top + (height - font_san.height() + 1) / 2;
}

int textWidth(
  const std::string& text
) {
  return font_san.text_width(text.c_str());
}

/**
 * Put text, cut off after the column right if given. Font::put() only puts a
 * character that ends before its x2, so x2 is one past the last column.
 */
void putText(
  const int left,
  const int top,
  const std::string& text,
  const int right = -1
) {
  font_san.put(left, top, text.c_str(), 0, right < 0 ? -1 : right + 1);
}

/**
 * Text shortened to fit a width, ending in "..." when it had to be cut. Cuts
 * fall between UTF-8 characters.
 */
std::string fitted(
  const std::string& text,
  const int width
) {
  if (textWidth(text) <= width) {
    return text;
  }

  const std::string ellipsis = "...";
  auto length = text.size();
  while (length > 0) {
    do {
      length--;
    } while (length > 0 && (static_cast<unsigned char>(text[length]) & 0xC0) == 0x80);

    auto shortened = text.substr(0, length);
    while (!shortened.empty() && shortened.back() == ' ') {
      shortened.pop_back();
    }
    if (textWidth(shortened + ellipsis) <= width) {
      return shortened + ellipsis;
    }
  }
  return ellipsis;
}

/** Put text between left and right, shortened with fitted() if too wide. */
void putFittedText(
  const int left,
  const int top,
  const std::string& text,
  const int right
) {
  putText(left, top, fitted(text, right - left + 1), right);
}

/** Copy the back buffer, which holds the panels without their text, to the front. */
void clearToPanel(
  const Rectangle& area
) {
  vga_util.blt_buf(area.start.left, area.start.top, area.end.left, area.end.top, 0);
}

int paneLeft() {
  return Ambition::UserInterface::infoPaneLeft();
}

Rectangle iconButton(
  const int left,
  const int top
) {
  return Rectangle::fromPixel({ left, top }, ICON_BUTTON_SIZE, ICON_BUTTON_SIZE);
}

/** A button that chooses what to pick up at a stop. */
struct PickUpButton {
  Rectangle area;
  /** AUTO_PICK_UP, NO_PICK_UP or a kind of goods. */
  int pickUpId = AUTO_PICK_UP;
  /** Show the stock at the stop after the goods icon, in 1080p. */
  bool showsStock = false;
  /** What the button shows now, to draw it again only when that changes. */
  int drawnPushed = -1;
  int drawnStock = -1;
};

struct Card {
  int stop = 0;
  bool defined = false;
  Rectangle area;
  /** A stop that is not set has one wide Set Stop button. */
  Rectangle setStopButton;
  Rectangle setIcon;
  Rectangle viewIcon;
  Rectangle deleteIcon;
  /** The name of the stop's firm, and whether it had to be shortened to fit. */
  std::string name;
  Rectangle nameArea;
  bool nameShortened = false;
  /** The "Pick up:" label, when there is room for it. */
  bool label = false;
  int labelTop = 0;
  /** In 1080p, what is picked up, beside the Automatic and Nothing buttons. */
  bool showsStatus = false;
  Rectangle status;
  std::string drawnStatus;
  std::vector<PickUpButton> buttons;
  /**
   * In 1080p, the line that says why a stop with no goods has no pick-up
   * buttons, when it has none.
   */
  bool showsNoGoods = false;
  int noGoodsTop = 0;
};

struct CargoItem {
  Type type;
  Rectangle cell;
  /** The name in 1080p and the quantity. */
  Rectangle text;
  bool showsName = false;
  /**
   * In 800x600, when there are more kinds of goods than fit, the last one
   * that fits counts itself and the rest.
   */
  int more = 0;
  int drawnQuantity = -1;
};

struct Layout {
  /** What decides where things go. When it changes, the pane is repainted. */
  std::vector<int> key;
  std::vector<Card> cards;
  Rectangle cargo;
  std::vector<CargoItem> cargoItems;
};

Layout layout;
Button setStopButtons[STOP_COUNT];

std::vector<int> layoutKey(
  const Trader& trader,
  const int top
) {
  std::vector<int> key = {
    trader.unit->sprite_recno,
    top,
    VideoLayout::fullHDEnabled() ? 1 : 0,
  };

  for (const auto stop : trader.stops) {
    if (!isDefined(*stop)) {
      key.push_back(0);
      continue;
    }

    key.push_back(stop->firm_recno);
    auto goods = 0;
    for (const auto type : goodsAt(trader, *stop)) {
      goods |= 1 << Ambition::Goods::orderOf(type);
    }
    key.push_back(goods);
    // The width of the 1080p pick-up buttons, which changes at a Harbor as
    // firms are linked to it.
    key.push_back(maximumStockAt(trader, *stop));
  }

  auto cargo = 0;
  for (const auto type : cargoOf(trader)) {
    cargo |= 1 << Ambition::Goods::orderOf(type);
  }
  key.push_back(cargo);

  return key;
}

void layOutNameLine(
  Card& card,
  const Trader& trader,
  const int left,
  const int top
) {
  const auto firm = firm_array[trader.stops[card.stop]->firm_recno];
  card.name = firm->firm_name();
  card.nameShortened = textWidth(card.name) > NAME_RIGHT - NAME_LEFT + 1;
  card.setIcon = iconButton(left + SET_ICON_LEFT, top);
  card.viewIcon = iconButton(left + VIEW_ICON_LEFT, top);
  card.deleteIcon = iconButton(left + DELETE_ICON_LEFT, top);
  card.nameArea = {
    .start = { left + NAME_LEFT, textTop(top, ICON_BUTTON_SIZE) },
    .end = { left + NAME_RIGHT, textTop(top, ICON_BUTTON_SIZE) + font_san.height() - 1 },
  };
}

/**
 * 1080p: the name line, then the "Pick up:" label with the Automatic and
 * Nothing buttons and what is picked up, when there is more than one kind of
 * goods to choose from, then a button for each kind of goods with its stock
 * at the stop: raw materials on one line and products on the next.
 */
Card layOutFullHDCard(
  const Trader& trader,
  const int stopIndex,
  const int left,
  const int top
) {
  constexpr auto UNSET_HEIGHT = 26;
  constexpr auto MODE_LINE = 23;
  constexpr auto FIRST_GOODS_LINE = 24;
  constexpr auto GOODS_LINE_AFTER_MODES = 46;
  constexpr auto CHIP_HEIGHT = 18;
  constexpr auto CHIP_GAP = 1;
  /** Chips may reach one pixel further right than text, as in the mockup. */
  constexpr auto CHIPS_RIGHT = CONTENT_RIGHT + 1;
  constexpr auto CHIP_LINE_PITCH = 20;
  constexpr auto BOTTOM_PADDING = 3;

  Card card;
  card.stop = stopIndex;
  card.defined = isDefined(*trader.stops[stopIndex]);

  if (!card.defined) {
    card.area = Rectangle::fromPixel({ left, top }, PANE_WIDTH, UNSET_HEIGHT);
    card.setStopButton = {
      .start = { left + 4, top + 3 },
      .end = { left + CONTENT_RIGHT, top + 22 },
    };
    return card;
  }

  layOutNameLine(card, trader, left, top + 2);

  const auto goods = goodsAt(trader, *trader.stops[stopIndex]);
  auto lineTop = top + FIRST_GOODS_LINE;

  if (goods.empty()) {
    card.showsNoGoods = true;
    card.noGoodsTop = textTop(lineTop, CHIP_HEIGHT);
    lineTop += CHIP_LINE_PITCH;
  }

  if (goods.size() > 1) {
    const auto modesLeft = left + std::max(36, 4 + textWidth(_("Pick up:")) + 8);
    const auto modesTop = top + MODE_LINE;
    card.label = true;
    card.labelTop = textTop(modesTop, ICON_BUTTON_SIZE);
    card.buttons.push_back({
      .area = iconButton(modesLeft, modesTop),
      .pickUpId = AUTO_PICK_UP,
    });
    card.buttons.push_back({
      .area = iconButton(modesLeft + 19, modesTop),
      .pickUpId = NO_PICK_UP,
    });
    card.showsStatus = true;
    card.status = {
      .start = { modesLeft + 42, modesTop },
      .end = { left + CONTENT_RIGHT - 1, modesTop + ICON_BUTTON_SIZE - 1 },
    };
    lineTop = top + GOODS_LINE_AFTER_MODES;
  }

  // Wide enough for the biggest stock the stop can have, in the digits of
  // the language's font: five to a line in English.
  const auto digits = std::to_string(std::max(maximumStockAt(trader, *trader.stops[stopIndex]), 1)).size();
  const auto digitsWidth = std::max(
    textWidth(std::string(digits, '0')),
    textWidth(std::string(digits, '8'))
  );
  const auto chipWidth = std::max(39, CHIP_STOCK_LEFT + digitsWidth + 3);
  const auto chipPitch = chipWidth + CHIP_GAP;
  const auto chipsPerLine = std::max(1, (CHIPS_RIGHT - 3 + 1 + CHIP_GAP) / chipPitch);

  for (const auto kind : { Kind::Raw, Kind::Product }) {
    auto column = 0;
    for (const auto type : goods) {
      if (type.kind != kind) {
        continue;
      }
      if (column == chipsPerLine) {
        column = 0;
        lineTop += CHIP_LINE_PITCH;
      }
      card.buttons.push_back({
        .area = Rectangle::fromPixel(
          { left + 3 + column * chipPitch, lineTop },
          chipWidth,
          CHIP_HEIGHT
        ),
        .pickUpId = pickUpId(type),
        .showsStock = true,
      });
      column++;
    }
    if (column) {
      lineTop += CHIP_LINE_PITCH;
    }
  }

  card.area = Rectangle::fromPixel(
    { left, top },
    PANE_WIDTH,
    lineTop - top + BOTTOM_PADDING
  );
  return card;
}

/**
 * 800x600: the name line, then the pick-up buttons after the "Pick up:"
 * label on up to two lines. When two lines are not enough the label goes and
 * the buttons start at the left.
 */
Card layOutClassicCard(
  const Trader& trader,
  const int stopIndex,
  const int left,
  const int top
) {
  constexpr auto HEIGHT = 59;
  constexpr auto FIRST_LINE = 17;
  constexpr auto LINE_PITCH = 19;
  constexpr auto BUTTON_WIDTH = 16;
  constexpr auto BUTTON_HEIGHT = 17;
  constexpr auto BUTTONS_RIGHT = 201;

  Card card;
  card.stop = stopIndex;
  card.defined = isDefined(*trader.stops[stopIndex]);
  card.area = Rectangle::fromPixel({ left, top }, PANE_WIDTH, HEIGHT);

  if (!card.defined) {
    card.setStopButton = {
      .start = { left + 4, top + 20 },
      .end = { left + CONTENT_RIGHT, top + 39 },
    };
    return card;
  }

  layOutNameLine(card, trader, left, top + 1);

  std::vector<int> pickUpIds;
  const auto goods = goodsAt(trader, *trader.stops[stopIndex]);
  const auto modes = goods.size() > 1;
  if (modes) {
    pickUpIds.push_back(AUTO_PICK_UP);
  }
  for (const auto type : goods) {
    pickUpIds.push_back(pickUpId(type));
  }
  if (modes) {
    pickUpIds.push_back(NO_PICK_UP);
  }

  auto buttonsLeft = std::max(34, 4 + textWidth(_("Pick up:")) + 6);
  auto perLine = (BUTTONS_RIGHT - buttonsLeft) / BUTTON_WIDTH;
  card.label = static_cast<int>(pickUpIds.size()) <= perLine * 2;
  if (!card.label) {
    buttonsLeft = 4;
    perLine = (BUTTONS_RIGHT - buttonsLeft) / BUTTON_WIDTH;
  }
  card.labelTop = textTop(top + FIRST_LINE, BUTTON_HEIGHT);

  const auto shown = std::min(static_cast<int>(pickUpIds.size()), perLine * 2);
  for (auto n = 0; n < shown; n++) {
    card.buttons.push_back({
      .area = Rectangle::fromPixel(
        {
          left + buttonsLeft + (n % perLine) * BUTTON_WIDTH,
          top + FIRST_LINE + (n / perLine) * LINE_PITCH,
        },
        BUTTON_WIDTH,
        BUTTON_HEIGHT
      ),
      .pickUpId = pickUpIds[n],
    });
  }

  return card;
}

/**
 * 1080p: a heading and a line for each kind of goods carried, with its name
 * and quantity. 800x600: the goods carried, three to a line, with their
 * quantities.
 */
void layOutCargo(
  Layout& panel,
  const Trader& trader,
  const int top
) {
  const auto left = paneLeft();
  const auto cargo = cargoOf(trader);
  constexpr auto CELL_SIZE = 16;

  if (VideoLayout::fullHDEnabled()) {
    constexpr auto HEADING_HEIGHT = 22;
    constexpr auto LINE_PITCH = 18;
    const auto lines = std::max(1, static_cast<int>(cargo.size()));
    panel.cargo = Rectangle::fromPixel(
      { left, top },
      PANE_WIDTH,
      HEADING_HEIGHT + lines * LINE_PITCH + 2
    );

    for (auto n = 0; n < static_cast<int>(cargo.size()); n++) {
      const auto lineTop = top + HEADING_HEIGHT + n * LINE_PITCH;
      panel.cargoItems.push_back({
        .type = cargo[n],
        .cell = Rectangle::fromPixel({ left + 4, lineTop }, CELL_SIZE, CELL_SIZE),
        .text = {
          .start = { left + 24, lineTop },
          .end = { left + CONTENT_RIGHT, lineTop + CELL_SIZE - 1 },
        },
        .showsName = true,
      });
    }
    return;
  }

  constexpr auto HEIGHT = 43;
  constexpr auto SHOWN = 6;
  constexpr auto PER_LINE = 3;
  constexpr auto PITCH = 66;
  constexpr auto LINE_PITCH = 19;
  panel.cargo = Rectangle::fromPixel({ left, top }, PANE_WIDTH, HEIGHT);

  const auto count = static_cast<int>(cargo.size());
  for (auto n = 0; n < count && n < SHOWN; n++) {
    const auto itemLeft = left + 4 + (n % PER_LINE) * PITCH;
    const auto itemTop = top + 4 + (n / PER_LINE) * LINE_PITCH;
    panel.cargoItems.push_back({
      .type = cargo[n],
      .cell = Rectangle::fromPixel({ itemLeft, itemTop }, CELL_SIZE, CELL_SIZE),
      .text = {
        .start = { itemLeft + 20, itemTop },
        .end = { itemLeft + PITCH - 3, itemTop + CELL_SIZE - 1 },
      },
      .more = n == SHOWN - 1 && count > SHOWN ? count - n : 0,
    });
  }
}

Layout layOut(
  const Trader& trader,
  const int top
) {
  Layout panel;
  panel.key = layoutKey(trader, top);

  const auto left = paneLeft();
  const auto fullHD = VideoLayout::fullHDEnabled();
  const auto cardGap = fullHD ? 3 : 1;

  auto cardTop = top;
  for (auto i = 0; i < STOP_COUNT; i++) {
    auto card = fullHD
      ? layOutFullHDCard(trader, i, left, cardTop)
      : layOutClassicCard(trader, i, left, cardTop);
    cardTop = card.area.end.top + 1 + cardGap;
    panel.cards.push_back(std::move(card));
  }

  layOutCargo(panel, trader, cardTop);
  return panel;
}

void drawPicture(
  const int left,
  const int top,
  const Picture& picture
) {
  for (auto row = 0; row < PICTURE_SIZE; row++) {
    for (auto column = 0; column < PICTURE_SIZE; column++) {
      int colour;
      switch (picture[row][column]) {
        case '#': colour = V_BLACK; break;
        case 'r': colour = VGA_RED; break;
        case 'd': colour = VGA_RED + 2; break;
        case 'w': colour = V_WHITE; break;
        default: continue;
      }
      vga_front.draw_pixel(left + column, top + row, colour);
    }
  }
}

/** A raised button with a picture, drawn on repaint. */
void drawIconButton(
  const Rectangle& area,
  const Picture& picture
) {
  vga_util.d3_panel_up(area.start.left, area.start.top, area.end.left, area.end.top);
  drawPicture(
    area.start.left + (area.width() - PICTURE_SIZE) / 2,
    area.start.top + (area.height() - PICTURE_SIZE) / 2,
    picture
  );
}

/**
 * A pick-up button: raised, or sunken and gold while chosen. Drawn on the
 * front buffer over a copy of the panel, so that it can be drawn again
 * whenever what it shows changes.
 */
void drawPickUpButton(
  PickUpButton& button,
  const bool pushed,
  const int stock
) {
  const auto& area = button.area;
  clearToPanel(area);
  if (pushed) {
    vga_front.bar(
      area.start.left + 1,
      area.start.top + 1,
      area.end.left - 1,
      area.end.top - 1,
      PUSHED_COLOUR
    );
    vga_util.d3_panel_down(area.start.left, area.start.top, area.end.left, area.end.top, 1, 1);
  } else {
    vga_util.d3_panel_up(area.start.left, area.start.top, area.end.left, area.end.top, 1);
  }

  char* icon;
  if (button.pickUpId == AUTO_PICK_UP) {
    icon = image_icon.get_ptr("AUTOPICK");
  } else if (button.pickUpId == NO_PICK_UP) {
    icon = image_icon.get_ptr("NOPICK");
  } else {
    icon = Ambition::Goods::smallIcon(goodsOf(button.pickUpId));
  }
  vga_front.put_bitmap_trans(
    area.start.left + 3,
    area.start.top + (area.height() - ICON_SIZE) / 2,
    icon
  );

  if (button.showsStock) {
    putText(
      area.start.left + CHIP_STOCK_LEFT,
      textTop(area.start.top, area.height()),
      format("%d", stock),
      area.end.left - 2
    );
  }

  button.drawnPushed = pushed;
  button.drawnStock = stock;
}

/** The parts of a card that stay as they are until the pane is repainted. */
void drawCard(
  const Card& card,
  const Trader& trader
) {
  const auto& area = card.area;
  vga_util.d3_panel_up(area.start.left, area.start.top, area.end.left, area.end.top);

  if (!card.defined) {
    auto& button = setStopButtons[card.stop];
    button.paint_text(
      card.setStopButton.start.left,
      card.setStopButton.start.top,
      card.setStopButton.end.left,
      card.setStopButton.end.top,
      _("Set Stop")
    );
    button.set_help_code(trader.setStopHelp);
    return;
  }

  const auto firm = firm_array[trader.stops[card.stop]->firm_recno];
  if (firm->nation_recno) {
    // The colour box reaches 2 pixels above the given top.
    nation_array[firm->nation_recno]->disp_nation_color(
      area.start.left + 4,
      card.setIcon.start.top + 4
    );
  }
  putFittedText(
    card.nameArea.start.left,
    card.nameArea.start.top,
    card.name,
    card.nameArea.end.left
  );

  drawIconButton(card.setIcon, SET_STOP_PICTURE);
  drawIconButton(card.viewIcon, VIEW_STOP_PICTURE);
  drawIconButton(card.deleteIcon, DELETE_STOP_PICTURE);

  if (card.label) {
    putText(area.start.left + 4, card.labelTop, _("Pick up:"));
  }
  if (card.showsNoGoods) {
    putFittedText(area.start.left + 4, card.noGoodsTop, _("No goods in stock"), area.start.left + CONTENT_RIGHT);
  }
}

/** The parts of a card that change while it is shown. */
void drawCardState(
  Card& card,
  const Trader& trader
) {
  if (!card.defined) {
    return;
  }

  if (card.nameShortened) {
    const auto name = card.name;
    Ambition::UserInterface::Tooltip::attach(card.nameArea, [=]() {
      return Tooltip().title(name);
    });
  }

  const auto& stop = *trader.stops[card.stop];
  const auto stocks = stocksAt(trader, stop);

  for (auto& button : card.buttons) {
    const auto pushed = isPushed(stop, button.pickUpId);
    const auto stock = isGoods(button.pickUpId)
      ? std::max(stocks[button.pickUpId - 1], 0)
      : 0;
    if (pushed != button.drawnPushed || stock != button.drawnStock) {
      drawPickUpButton(button, pushed, stock);
    }

    if (isGoods(button.pickUpId)) {
      const auto type = goodsOf(button.pickUpId);
      Ambition::UserInterface::Tooltip::attach(button.area, [=]() {
        return Tooltip()
          .title(Ambition::Goods::name(type))
          .value(_("Stock here"), format("%d", stock));
      });
    }
  }

  if (card.showsStatus) {
    const auto status = pickUpStatus(stop);
    if (status != card.drawnStatus) {
      clearToPanel(card.status);
      putFittedText(
        card.status.start.left,
        textTop(card.status.start.top, card.status.height()),
        status,
        card.status.end.left
      );
      card.drawnStatus = status;
    }
  }
}

void drawCargo(
  const Trader& trader
) {
  const auto& area = layout.cargo;
  vga_util.d3_panel_up(area.start.left, area.start.top, area.end.left, area.end.top);

  const auto left = area.start.left;
  const auto fullHD = VideoLayout::fullHDEnabled();

  if (fullHD) {
    const std::string heading = _("Cargo");
    const auto top = area.start.top + 4;
    putText(left + 4, top, heading);

    const auto limit = format(_("Max %d each"), trader.capacity);
    const auto limitLeft = std::max(
      left + 4 + textWidth(heading) + 12,
      left + CONTENT_RIGHT - textWidth(limit) + 1
    );
    putFittedText(limitLeft, top, limit, left + CONTENT_RIGHT);
  }

  if (layout.cargoItems.empty()) {
    const auto top = fullHD ? area.start.top + 22 : area.start.top + 4;
    putText(left + (fullHD ? 4 : 6), textTop(top, 16), _("Empty"));
  }

  for (const auto& item : layout.cargoItems) {
    const auto& cell = item.cell;
    vga_util.d3_panel_up(cell.start.left, cell.start.top, cell.end.left, cell.end.top);
    vga_front.put_bitmap_trans(
      cell.start.left + 3,
      cell.start.top + 3,
      Ambition::Goods::smallIcon(item.type)
    );
  }
}

void drawCargoQuantity(
  CargoItem& item,
  const Trader& trader
) {
  const auto quantity = carried(trader, item.type);
  if (quantity == item.drawnQuantity) {
    return;
  }

  const auto& area = item.text;
  clearToPanel(area);

  const auto top = textTop(area.start.top, area.height());
  const auto text = item.more ? format("+%d", item.more) : format("%d", quantity);
  if (item.showsName) {
    const auto quantityLeft = area.end.left - textWidth(text) + 1;
    putFittedText(area.start.left, top, Ambition::Goods::name(item.type), quantityLeft - 8);
    putText(quantityLeft, top, text, area.end.left);
  } else {
    putText(area.start.left, top, text, area.end.left);
  }

  item.drawnQuantity = quantity;
}

void drawPanel(
  const Trader& trader,
  const int top,
  const int refreshFlag
) {
  if (refreshFlag != INFO_REPAINT && refreshFlag != INFO_UPDATE) {
    return;
  }

  // A stop was set or deleted, a stop has new goods or the cargo has a new
  // kind of goods: things move, which needs the panels drawn afresh.
  if (refreshFlag == INFO_UPDATE && layoutKey(trader, top) != layout.key) {
    info.disp();
    return;
  }

  if (refreshFlag == INFO_REPAINT) {
    layout = layOut(trader, top);
    for (const auto& card : layout.cards) {
      drawCard(card, trader);
    }
    drawCargo(trader);
  }

  for (auto& card : layout.cards) {
    drawCardState(card, trader);
  }
  for (auto& item : layout.cargoItems) {
    drawCargoQuantity(item, trader);
  }
}

bool detectPanel(
  const Trader& trader
) {
  if (layout.key.empty() || layout.key.front() != trader.unit->sprite_recno) {
    return false;
  }

  const auto own = trader.unit->is_own();
  const auto setHelp = [](const Rectangle& area, const char* helpCode) {
    help.set_help(area.start.left, area.start.top, area.end.left, area.end.top, helpCode);
  };

  for (const auto& card : layout.cards) {
    const auto stopId = card.stop + 1;

    if (!card.defined) {
      if (setStopButtons[card.stop].detect() && own) {
        power.issue_command(trader.setStopCommand, trader.unit->sprite_recno, stopId);
        return true;
      }
      continue;
    }

    setHelp(card.setIcon, trader.setStopHelp);
    setHelp(card.viewIcon, trader.viewStopHelp);
    setHelp(card.deleteIcon, trader.deleteStopHelp);

    if (Ambition::UserInterface::detectMouseClick(card.setIcon)) {
      if (own) {
        power.issue_command(trader.setStopCommand, trader.unit->sprite_recno, stopId);
      }
      return true;
    }

    const auto& stop = *trader.stops[card.stop];
    if (card.stop >= trader.definedStops || !isDefined(stop)) {
      continue;
    }

    if (Ambition::UserInterface::detectMouseClick(card.deleteIcon)) {
      if (trader.unit->is_visible()) {
        deleteStop(trader, stopId);
        se_ctrl.immediate_sound("TURN_OFF");
      }
      return true;
    }

    for (const auto& button : card.buttons) {
      if (button.pickUpId == AUTO_PICK_UP) {
        setHelp(button.area, "AUTOPICK");
      } else if (button.pickUpId == NO_PICK_UP) {
        setHelp(button.area, "NOPICK");
      }

      if (Ambition::UserInterface::detectMouseClick(button.area)) {
        const auto turnsOff = isGoods(button.pickUpId)
          && isPushed(stop, button.pickUpId);
        se_ctrl.immediate_sound(turnsOff ? "TURN_OFF" : "TURN_ON");
        setPickUp(trader, stopId, button.pickUpId);
        return true;
      }
    }

    if (Ambition::UserInterface::detectMouseClick(card.viewIcon)) {
      const auto firm = firm_array[stop.firm_recno];
      world.go_loc(firm->center_x, firm->center_y);
      return true;
    }
  }

  return false;
}

} // namespace


void drawCaravanPanel(
  UnitCaravan* _7kaaCaravan,
  const int refreshFlag
) {
  constexpr auto BASIC_INFORMATION_HEIGHT = 54;
  drawPanel(
    traderOf(_7kaaCaravan),
    Ambition::UserInterface::infoPaneContents().start.top + BASIC_INFORMATION_HEIGHT,
    refreshFlag
  );
}

bool detectCaravanPanel(
  UnitCaravan* _7kaaCaravan
) {
  return detectPanel(traderOf(_7kaaCaravan));
}

void drawShipPanel(
  UnitMarine* _7kaaShip,
  const int top,
  const int refreshFlag
) {
  drawPanel(traderOf(_7kaaShip), top, refreshFlag);
}

bool detectShipPanel(
  UnitMarine* _7kaaShip
) {
  return detectPanel(traderOf(_7kaaShip));
}

} // namespace _7kaaAmbitionInterface::TradeStops
