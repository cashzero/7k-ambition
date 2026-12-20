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
 * Header file for Ambition::Goods.
 *
 * The kinds of goods that Markets stock and caravans carry, in one fixed
 * order: every raw material, then every product, each in the order of its
 * id. Lists of goods follow this order, so a kind of goods keeps its place
 * whichever Market slot it happens to be stored in.
 */

#pragma once

#include <optional>
#include <vector>

class FirmMarket;
struct MarketGoods;


namespace Ambition::Goods {

enum class Kind {
  Raw,
  Product,
};

/**
 * A kind of goods.
 *
 * 7kaa identifies a product by the raw material it is made from
 * (MarketGoods::product_raw_id, the PICK_UP_PRODUCT_* ids), so for a product
 * rawId is that raw material.
 */
struct Type {
  Kind kind;
  int rawId;

  bool operator==(const Type&) const = default;
};

/** How many kinds of goods there are. */
int count();

/** The kind of goods at a place in the goods order, counted from 0. */
Type at(
  const int order
);

/** The place of a kind of goods in the goods order, counted from 0. */
int orderOf(
  const Type type
);

/** What a Market slot holds, if anything. */
std::optional<Type> of(
  const MarketGoods& _7kaaMarketGoods
);

/** The translated name. */
const char* name(
  const Type type
);

/** The 10x10 icon, for Vga's put_bitmap_trans(). */
char* smallIcon(
  const Type type
);

/**
 * The indices into market_goods_array of the slots that hold goods, in the
 * goods order. A slot holds goods from the day they first arrive until it is
 * cleared, even while its stock is 0.
 */
std::vector<int> stockedSlots(
  const FirmMarket* _7kaaMarket
);

} // namespace Ambition::Goods
