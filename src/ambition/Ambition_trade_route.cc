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
 * Implementation file for setting the best route of a caravan, and for the
 * caravans that have nothing to trade, in Ambition::Trade.
 */

#include "Ambition_trade_route.hh"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>

#define _AMBITION_IMPLEMENTATION
#include "pragma_silence_7kaa_warnings.hh"
#include "gettext.h"
#include "OBUTTON.h"
#include "OF_FACT.h"
#include "OF_MARK.h"
#include "OF_MINE.h"
#include "OFIRMA.h"
#include "OINFO.h"
#include "ONATIONA.h"
#include "OPOWER.h"
#include "OREMOTE.h"
#include "OSE.h"
#include "OSYS.h"
#include "OTOWN.h"
#include "OUNITRES.h"
#include "OU_CARA.h"
#include "OWORLD.h"
#include "VideoLayout.h"
#pragma GCC diagnostic pop

#include "Ambition_goods.hh"
#include "Ambition_polity.hh"
#include "Ambition_tooltip.hh"
#include "Ambition_trade.hh"
#include "Ambition_user_interface.hh"
#include "Ambition_walking_distance.hh"
#include "format.hh"


namespace Ambition::Trade {

namespace {

constexpr auto GOODS_COUNT = MAX_RAW + MAX_PRODUCT;
constexpr auto DAYS_PER_MONTH = 30.0;

/** Goods in stock are taken to be used up over this many months. */
constexpr auto MONTHS_TO_USE_STOCK = 12.0;

/** Quantities in a month of each kind of goods, in the goods order. */
using Quantities = std::array<double, GOODS_COUNT>;

struct MarketTrade {
  FirmMarket* market;
  /** Goods can be bought at a foreign Market, but not brought there. */
  bool foreign {false};
  /** What the Market's own suppliers bring. */
  Quantities supply {};
  /** What the Towns and Factories around the Market use. */
  Quantities use {};
  /** What the suppliers bring that is not used around the Market. */
  Quantities spare {};
  /** What is used around the Market that is not brought by the suppliers. */
  Quantities needed {};
  /** The raw materials that caravans bring. */
  Quantities brought {};
};

using Trades = std::vector<MarketTrade>;

/**
 * What can still be taken in a month from the stops that are not in the trades,
 * by the record numbers of their firms.
 */
using OtherSources = std::map<short, Quantities>;

struct Route {
  FirmMarket* from {nullptr};
  FirmMarket* to {nullptr};
  std::array<bool, GOODS_COUNT> pickUpsFrom {};
  std::array<bool, GOODS_COUNT> pickUpsTo {};
  /** How long it takes there and back. */
  double days {0};
  /** How many goods it moves in a month. */
  double moved {0};
  /** What they are worth. */
  double value {0};
  /** What is paid to another nation for them. */
  double price {0};
  /** What the caravan costs in a month. */
  double upkeep {0};

  double profit(
  ) const {
    return value - price - upkeep;
  }
};

/**
 * What a unit of goods is worth where it is needed: a product is sold to
 * consumers, while a raw material is only made into a product.
 */
double unitValue(
  const Goods::Type type
) {
  return type.kind == Goods::Kind::Product ? CONSUMER_PRICE : PRODUCT_PRICE;
}

/** What another nation is paid for a unit of goods. */
double unitPrice(
  const Goods::Type type
) {
  return type.kind == Goods::Kind::Product ? PRODUCT_PRICE : RAW_PRICE;
}

const MarketGoods* slotOf(
  const FirmMarket* market,
  const Goods::Type type
) {
  return type.kind == Goods::Kind::Raw
    ? market->market_raw_array[type.rawId - 1]
    : market->market_product_array[type.rawId - 1];
}

double monthlySupply(
  const MarketGoods* goods
) {
  return goods ? const_cast<MarketGoods*>(goods)->supply_30days() : 0;
}

/** Whether a firm gets a raw material straight from a Mine that has any left. */
bool hasMine(
  const Firm* firm,
  const int rawId
) {
  for (auto i = 0; i < firm->linked_firm_count; i++) {
    if (firm->linked_firm_enable_array[i] != LINK_EE) {
      continue;
    }
    const auto mine
      = firm_array[firm->linked_firm_array[i]]->cast_to_FirmMine();
    if (mine && mine->raw_id == rawId && mine->reserve_qty > 0) {
      return true;
    }
  }
  return false;
}

/** How much of a raw material the Factories linked to a Market can work up. */
double monthlyRawCapacity(
  const FirmMarket* market,
  const int rawId
) {
  /* As in FirmFactory::production(). */
  constexpr auto FULL_PRODUCTION = 20.0 * DAYS_PER_MONTH / PROCESS_GOODS_INTERVAL;

  auto capacity = 0.0;
  for (auto i = 0; i < market->linked_firm_count; i++) {
    if (market->linked_firm_enable_array[i] != LINK_EE) {
      continue;
    }
    const auto factory
      = firm_array[market->linked_firm_array[i]]->cast_to_FirmFactory();
    if (!factory
      || factory->nation_recno != market->nation_recno
      || factory->product_raw_id != rawId
      || hasMine(factory, rawId)
    ) {
      continue;
    }
    capacity += FULL_PRODUCTION * factory->productivity / 100;
  }
  return capacity;
}

/** Whether a Town can already buy a product at some Market. */
bool isSupplied(
  const Town* town,
  const Goods::Type type
) {
  for (auto i = 0; i < town->linked_firm_count; i++) {
    if (town->linked_firm_enable_array[i] != LINK_EE) {
      continue;
    }
    const auto market
      = firm_array[town->linked_firm_array[i]]->cast_to_FirmMarket();
    if (!market) {
      continue;
    }
    const auto goods = slotOf(market, type);
    if (goods && (goods->stock_qty > 0 || monthlySupply(goods) > 0)) {
      return true;
    }
  }
  return false;
}

/** How much of a product the Towns linked to a Market would buy there. */
double monthlyProductUse(
  const FirmMarket* market,
  const Goods::Type type
) {
  /* 7kaa shares out the demand between the Markets that have had the product. */
  if (const auto goods = slotOf(market, type)) {
    return goods->month_demand;
  }

  auto use = 0.0;
  for (auto i = 0; i < market->linked_town_count; i++) {
    if (market->linked_town_enable_array[i] != LINK_EE) {
      continue;
    }
    const auto town = town_array[market->linked_town_array[i]];
    if (isSupplied(town, type)) {
      continue;
    }
    use += town->jobless_population * PEASANT_GOODS_MONTH_DEMAND
      + town->worker_population() * WORKER_GOODS_MONTH_DEMAND;
  }
  return use;
}

/** The place in the goods order of the product made of a raw material. */
int productOrder(
  const int rawOrder
) {
  return MAX_RAW + rawOrder;
}

/** Whether a caravan can buy goods at a foreign Market. */
bool canBuyAt(
  UnitCaravan* caravan,
  const FirmMarket* market
) {
  return caravan->can_set_stop(market->firm_recno)
    && world.get_loc(market->center_x, market->center_y)->explored();
}

/**
 * The trade at the Markets on the caravan's land where it can go, without what
 * the player's caravans move between them.
 */
Trades tradesFor(
  UnitCaravan* caravan,
  const int regionId
) {
  Trades trades;
  for (auto i = 1; i <= firm_array.size(); i++) {
    if (firm_array.is_deleted(i)) {
      continue;
    }
    const auto market = firm_array[i]->cast_to_FirmMarket();
    if (!market
      || market->region_id != regionId
      || market->under_construction
    ) {
      continue;
    }
    const auto foreign = market->nation_recno != caravan->nation_recno;
    if (!foreign || canBuyAt(caravan, market)) {
      trades.push_back({.market = market, .foreign = foreign});
    }
  }

  /* What the player's Markets on this land use and are supplied with. */
  Quantities totalUse {};
  Quantities totalSupply {};
  for (auto& trade : trades) {
    for (auto order = 0; order < GOODS_COUNT; order++) {
      const auto type = Goods::at(order);
      /* An exhausted Mine still delivers what it has in stock, but that is not
       * worth a route. */
      if (trade.foreign
        || type.kind == Goods::Kind::Product
        || hasMine(trade.market, type.rawId)
      ) {
        trade.supply[order] = monthlySupply(slotOf(trade.market, type));
      }
      if (type.kind == Goods::Kind::Product) {
        trade.use[order] = monthlyProductUse(trade.market, type);
      }
      if (!trade.foreign) {
        totalUse[order] += trade.use[order];
        totalSupply[order] += trade.supply[order];
      }
    }
  }

  for (auto& trade : trades) {
    /* More raw material than for the products that can be sold is no use, even
     * though the Factory would take it until the products pile up. */
    for (auto order = 0; order < MAX_RAW; order++) {
      const auto capacity
        = monthlyRawCapacity(trade.market, Goods::at(order).rawId);
      if (trade.foreign) {
        trade.use[order] = capacity;
        continue;
      }
      const auto product = productOrder(order);
      const auto sellable = totalUse[product]
        - (totalSupply[product] - trade.supply[product]);
      trade.use[order] = std::clamp(sellable, 0.0, capacity);
    }

    for (auto order = 0; order < GOODS_COUNT; order++) {
      const auto goods = slotOf(trade.market, Goods::at(order));
      const auto stock = goods ? goods->stock_qty : 0;

      /* Goods that nobody brings any more are not worth a route, and what
       * another caravan has brought should stay. The stock counts too because
       * a full Market takes in hardly anything from its suppliers. */
      if (trade.supply[order] > 0) {
        trade.spare[order]
          = std::max(0.0, trade.supply[order] + stock - trade.use[order]);
      }
      if (!trade.foreign) {
        trade.needed[order] = std::max(
          0.0,
          trade.use[order] - trade.supply[order] - stock / MONTHS_TO_USE_STOCK
        );
      }
    }
  }

  return trades;
}

/** What a caravan costs in a month, wherever it goes. */
double monthlyUpkeep(
) {
  return unit_res[UNIT_CARAVAN]->year_cost * DAYS_PER_MONTH / 365;
}

/**
 * How many days a caravan takes to go to all stops and back to the first.
 *
 * This is without rain and snow, as the route stays when the weather changes.
 */
double cycleDays(
  const UnitCaravan* caravan,
  const std::vector<const Firm*>& stops
) {
  auto distance = 0.0;
  for (auto i = 0u; i < stops.size(); i++) {
    distance += WalkingDistance::between(
      stops[i],
      stops[(i + 1) % stops.size()],
      caravan->nation_recno
    );
  }

  const auto locationsPerDay = std::max(
    static_cast<double>(caravan->sprite_info->max_speed)
      * FRAMES_PER_DAY / ZOOM_LOC_WIDTH,
    0.1
  );
  return distance / locationsPerDay + static_cast<double>(stops.size())
    * MAX_CARAVAN_WAIT_TERM / FRAMES_PER_DAY;
}

/** How much of each kind of goods a caravan can bring to a stop in a month. */
double monthlyCapacity(
  const double cycleDays
) {
  return MAX_CARAVAN_CARRY_QTY * DAYS_PER_MONTH / cycleDays;
}

bool picksUp(
  const CaravanStop& stop,
  const int order
) {
  return stop.pick_up_type == AUTO_PICK_UP
    || (stop.pick_up_type != NO_PICK_UP && stop.pick_up_array[order]);
}

MarketTrade* find(
  Trades& trades,
  const Firm* firm
) {
  const auto found = std::ranges::find(trades, firm, &MarketTrade::market);
  return found == trades.end() ? nullptr : &*found;
}

/**
 * What caravans can take in a month from a stop that is not in the trades.
 *
 * The stock counts too, as a firm with a full stock does not produce anything.
 */
Quantities monthlyOutput(
  Firm* firm
) {
  Quantities output {};
  for (auto order = 0; order < GOODS_COUNT; order++) {
    const auto type = Goods::at(order);
    if (const auto mine = firm->cast_to_FirmMine()) {
      if (type == Goods::Type{Goods::Kind::Raw, mine->raw_id}) {
        output[order] = mine->production_30days() + mine->stock_qty;
      }
    } else if (const auto factory = firm->cast_to_FirmFactory()) {
      if (type == Goods::Type{Goods::Kind::Product, factory->product_raw_id}) {
        output[order] = factory->production_30days() + factory->stock_qty;
      }
    } else if (const auto market = firm->cast_to_FirmMarket()) {
      if (const auto goods = slotOf(market, type)) {
        output[order] = monthlySupply(goods) + goods->stock_qty;
      }
    }
  }
  return output;
}

/**
 * Take what a caravan moves on its present route out of the trades.
 *
 * @param kind Only take out goods of this kind.
 * @param sources Is filled in for the stops that are not in the trades.
 */
void takeOut(
  const UnitCaravan* caravan,
  const Goods::Kind kind,
  Trades& trades,
  OtherSources& sources
) {
  std::vector<const CaravanStop*> stops;
  std::vector<const Firm*> firms;
  for (auto i = 0; i < caravan->stop_defined_num; i++) {
    const auto& stop = caravan->stop_array[i];
    if (stop.firm_recno && !firm_array.is_deleted(stop.firm_recno)) {
      stops.push_back(&stop);
      firms.push_back(firm_array[stop.firm_recno]);
    }
  }
  if (stops.size() < 2) {
    return;
  }

  const auto capacity = monthlyCapacity(cycleDays(caravan, firms));

  for (const auto fromStop : stops) {
    const auto fromFirm = firm_array[fromStop->firm_recno];
    const auto from = find(trades, fromFirm);
    if (!from && !sources.contains(fromFirm->firm_recno)) {
      sources[fromFirm->firm_recno] = monthlyOutput(fromFirm);
    }
    /* What one caravan takes is not there for the next. */
    auto& available = from ? from->spare : sources[fromFirm->firm_recno];

    for (auto order = 0; order < GOODS_COUNT; order++) {
      const auto type = Goods::at(order);
      if (type.kind != kind || !picksUp(*fromStop, order)) {
        continue;
      }

      auto left = std::min(capacity, available[order]);

      for (const auto toStop : stops) {
        if (toStop == fromStop) {
          continue;
        }

        auto moved = 0.0;
        const auto toFirm = firm_array[toStop->firm_recno];
        if (const auto to = find(trades, toFirm)) {
          moved = std::min(left, to->needed[order]);
          to->needed[order] -= moved;
          to->brought[order] += moved;
        } else if (const auto factory = toFirm->cast_to_FirmFactory()) {
          if (type == Goods::Type{Goods::Kind::Raw, factory->product_raw_id}) {
            moved = left;
          }
        }

        left -= moved;
        available[order] -= moved;
      }
    }
  }
}

/** The region of a caravan that is on the map. */
int regionOf(
  UnitCaravan* caravan
) {
  return world.get_region_id(caravan->next_x_loc(), caravan->next_y_loc());
}

/** What is left to trade after all of the player's other caravans. */
Trades openTradesFor(
  UnitCaravan* caravan
) {
  std::vector<const UnitCaravan*> others;
  const auto polity = Polity::getBy7kaaRecordNumber(caravan->nation_recno);
  for (auto i = 1; i <= unit_array.size(); i++) {
    if (i == caravan->sprite_recno || unit_array.is_deleted(i)) {
      continue;
    }
    const auto unit = unit_array[i];
    if (unit->unit_id == UNIT_CARAVAN
      && unit->nation_recno == caravan->nation_recno
      && !polity->caravanRetiring(i)
    ) {
      others.push_back(static_cast<const UnitCaravan*>(unit));
    }
  }

  auto trades = tradesFor(caravan, regionOf(caravan));
  OtherSources sources;
  for (const auto other : others) {
    takeOut(other, Goods::Kind::Raw, trades, sources);
  }

  /* The products of the raw materials that are brought will need a caravan too,
   * even if none are made at the moment. 7kaa takes back the order to pick up a
   * product that the Market has not had yet. */
  for (auto& trade : trades) {
    for (auto order = 0; order < MAX_RAW; order++) {
      const auto product = productOrder(order);
      if (!slotOf(trade.market, Goods::at(product))) {
        continue;
      }
      trade.spare[product] = std::max(
        trade.spare[product],
        trade.brought[order] - trade.use[product]
      );
    }
  }

  for (const auto other : others) {
    takeOut(other, Goods::Kind::Product, trades, sources);
  }
  return trades;
}

/**
 * Choose the goods to bring from one Market to another.
 *
 * @param pickUps Is set to these goods.
 * @param route The amount, value, and price of the goods are added to it.
 *
 * @return The profit.
 */
double pickUp(
  const MarketTrade& from,
  const MarketTrade& to,
  const double capacity,
  std::array<bool, GOODS_COUNT>& pickUps,
  Route& route
) {
  const auto profitBefore = route.profit();
  for (auto order = 0; order < GOODS_COUNT; order++) {
    const auto type = Goods::at(order);
    const auto moved
      = std::min({capacity, from.spare[order], to.needed[order]});
    pickUps[order] = moved >= 1;
    if (pickUps[order]) {
      route.moved += moved;
      route.value += moved * unitValue(type);
      route.price += from.foreign ? moved * unitPrice(type) : 0;
    }
  }
  return route.profit() - profitBefore;
}

/** The route on which a caravan makes the most profit. */
Route bestRoute(
  UnitCaravan* caravan
) {
  const auto trades = openTradesFor(caravan);
  Route best;

  for (auto a = 0u; a < trades.size(); a++) {
    for (auto b = a + 1; b < trades.size(); b++) {
      Route route {
        .from = trades[a].market,
        .to = trades[b].market,
        .days = cycleDays(caravan, {trades[a].market, trades[b].market}),
        .upkeep = monthlyUpkeep(),
      };
      const auto capacity = monthlyCapacity(route.days);
      const auto profitFromA
        = pickUp(trades[a], trades[b], capacity, route.pickUpsFrom, route);
      const auto profitFromB
        = pickUp(trades[b], trades[a], capacity, route.pickUpsTo, route);
      if (route.profit() <= best.profit()) {
        continue;
      }

      /* Go where there is the most to pick up first. */
      if (profitFromB > profitFromA) {
        std::swap(route.from, route.to);
        std::swap(route.pickUpsFrom, route.pickUpsTo);
      }
      best = route;
    }
  }

  return best;
}

void setStop(
  UnitCaravan* caravan,
  const int stopId,
  const FirmMarket* market,
  const std::array<bool, GOODS_COUNT>& pickUps
) {
  caravan->set_stop(stopId, market->loc_x1, market->loc_y1, COMMAND_PLAYER);

  /* The pick-ups that a new stop starts with depend on the Market, and in
   * multiplayer games the stop is not set yet, so start from none. */
  caravan->set_stop_pick_up(stopId, NO_PICK_UP, COMMAND_PLAYER);
  for (auto order = 0; order < GOODS_COUNT; order++) {
    if (pickUps[order]) {
      caravan->set_stop_pick_up(stopId, order + 1, COMMAND_PLAYER);
    }
  }
}

void setRoute(
  UnitCaravan* caravan,
  const Route& route
) {
  const auto stopCount = static_cast<int>(caravan->stop_defined_num);
  for (auto i = 0; i < stopCount; i++) {
    caravan->del_stop(1, COMMAND_PLAYER);
  }

  setStop(caravan, 1, route.from, route.pickUpsFrom);
  setStop(caravan, 2, route.to, route.pickUpsTo);
}

bool isPlayers(
  const UnitCaravan* caravan
) {
  return nation_array.player_recno
    && caravan->nation_recno == nation_array.player_recno;
}


Button bestRouteButton;

struct {
  short caravanRecordNumber {0};
  int date {0};
  /** Whether there is a route to set. */
  bool available {true};
  UserInterface::Rectangle area {};
} drawnButton;

/**
 * Next to the Clone Caravan button, or under the message that takes its place
 * for an idle caravan. In 1080p there is room for a line of its own above.
 */
UserInterface::Rectangle buttonArea(
  const UnitCaravan* caravan
) {
  constexpr auto HEIGHT = 21;
  const auto row = UserInterface::bottomButtonRow();

  if (VideoLayout::fullHDEnabled()) {
    return UserInterface::Rectangle::fromPixel(
      { row.start.left, row.start.top - HEIGHT - 6 },
      row.width() - 1,
      HEIGHT
    );
  }

  if (isCaravanIdle(caravan)) {
    return UserInterface::Rectangle::fromPixel(
      { row.start.left, row.start.top + 23 },
      row.width() - 1,
      HEIGHT
    );
  }

  const auto left = UserInterface::BUTTON_SIZE_WITH_SHADOW.width + 4;
  return UserInterface::Rectangle::fromPixel(
    { row.start.left + left, row.start.top + 9 },
    row.width() - 1 - left,
    HEIGHT
  );
}

UserInterface::Tooltip::Content buttonTooltip(
  UnitCaravan* caravan
) {
  using UserInterface::Tooltip::Content;
  using UserInterface::Tooltip::Tone;

  Content content;
  content.title(_("Auto Route"));
  content.text(_("Sets the stops and goods of the most valuable route between two Markets. One of them can be foreign, if you have a trade treaty."));

  if (!caravan->is_visible()) {
    return content;
  }

  const auto route = bestRoute(caravan);
  if (route.from) {
    content.separator();
    for (const auto market : {route.from, route.to}) {
      if (market->nation_recno == caravan->nation_recno) {
        content.text(market->firm_name());
      } else {
        content.value(
          market->firm_name(),
          nation_array[market->nation_recno]->nation_name()
        );
      }
    }
    content.value(
      _("There and back"),
      format(_("%d days"), static_cast<int>(std::lround(route.days)))
    );
    content.value(
      _("Goods moved in a month"),
      format("$%d", static_cast<int>(route.value))
    );
    if (route.price > 0) {
      content.value(
        _("Paid for foreign goods"),
        format("-$%d", static_cast<int>(route.price))
      );
    }
    content.value(
      // TRANSLATORS: %.2f is the caravan's upkeep in a month, divided by the
      // number of goods that it moves.
      format(_("Transport, $%.2f for each"), route.upkeep / route.moved),
      format("-$%.2f", route.upkeep)
    );
    content.value(
      _("Net value in a month"),
      format("$%d", static_cast<int>(route.profit()))
    );
  } else {
    content.text(
      _("No Market has goods to spare that another one of yours needs."),
      Tone::Negative
    );
  }
  return content;
}

} // namespace


void caravanHired(
  const UnitCaravan* _7kaaCaravan
) {
  if (!isPlayers(_7kaaCaravan)) {
    return;
  }

  Polity::getBy7kaaRecordNumber(_7kaaCaravan->nation_recno)
    ->caravanHired(_7kaaCaravan->sprite_recno);
}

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

void drawBestRouteButton(
  UnitCaravan* _7kaaCaravan,
  const int refreshFlag
) {
  if (!isPlayers(_7kaaCaravan)) {
    return;
  }

  auto repaint = refreshFlag == INFO_REPAINT;
  if (repaint) {
    drawnButton.area = buttonArea(_7kaaCaravan);
  }

  /* What there is to trade changes slowly. While the caravan is inside a stop,
   * nothing on its panel can be used. */
  if ((repaint || drawnButton.date != info.game_date)
    && _7kaaCaravan->is_visible()
  ) {
    const auto available = bestRoute(_7kaaCaravan).from != nullptr;
    repaint = repaint || available != drawnButton.available;
    drawnButton.caravanRecordNumber = _7kaaCaravan->sprite_recno;
    drawnButton.date = info.game_date;
    drawnButton.available = available;
  }

  if (repaint) {
    bestRouteButton.paint_text(
      drawnButton.area.start.left,
      drawnButton.area.start.top,
      drawnButton.area.end.left,
      drawnButton.area.end.top,
      drawnButton.available ? _("Auto Route") : _("No Goods to Trade")
    );
    if (!drawnButton.available) {
      bestRouteButton.disable();
    }
  }

  UserInterface::Tooltip::attach(drawnButton.area, [&]() {
    return buttonTooltip(_7kaaCaravan);
  });
}

bool detectBestRouteButton(
  UnitCaravan* _7kaaCaravan
) {
  if (!isPlayers(_7kaaCaravan)
    || drawnButton.caravanRecordNumber != _7kaaCaravan->sprite_recno
    || !bestRouteButton.detect()
  ) {
    return false;
  }

  WalkingDistance::forget();

  /* In replays the orders are part of the recording. */
  const auto route = bestRoute(_7kaaCaravan);
  if (!route.from || remote.is_replay()) {
    return true;
  }

  setRoute(_7kaaCaravan, route);
  caravanRouteChanged(_7kaaCaravan);
  se_ctrl.immediate_sound("TURN_ON");
  info.disp();
  return true;
}

bool isCaravanEmpty(
  const UnitCaravan* _7kaaCaravan
) {
  return isPlayers(_7kaaCaravan)
    && Polity::getBy7kaaRecordNumber(_7kaaCaravan->nation_recno)
      ->caravanEmpty(_7kaaCaravan->sprite_recno);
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
