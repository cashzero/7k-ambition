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
 * Implementation file for Ambition::Goods.
 */

#include "Ambition_goods.hh"

#include <algorithm>

#define _AMBITION_IMPLEMENTATION
#include "pragma_silence_7kaa_warnings.hh"
#include "OF_MARK.h"
#include "ORAWRES.h"
#pragma GCC diagnostic pop

#include "gettext.h"


namespace Ambition::Goods {

int count() {
  return MAX_RAW + MAX_PRODUCT;
}

Type at(
  const int order
) {
  if (order < MAX_RAW) {
    return { .kind = Kind::Raw, .rawId = order + 1 };
  }

  return { .kind = Kind::Product, .rawId = order - MAX_RAW + 1 };
}

int orderOf(
  const Type type
) {
  return (type.kind == Kind::Raw ? 0 : MAX_RAW) + type.rawId - 1;
}

std::optional<Type> of(
  const MarketGoods& _7kaaMarketGoods
) {
  if (_7kaaMarketGoods.raw_id) {
    return Type{ .kind = Kind::Raw, .rawId = _7kaaMarketGoods.raw_id };
  }
  if (_7kaaMarketGoods.product_raw_id) {
    return Type{
      .kind = Kind::Product,
      .rawId = _7kaaMarketGoods.product_raw_id,
    };
  }

  return std::nullopt;
}

const char* name(
  const Type type
) {
  if (type.kind == Kind::Raw) {
    return _(raw_res[type.rawId]->name);
  }

  return raw_res.product_name(type.rawId);
}

char* smallIcon(
  const Type type
) {
  if (type.kind == Kind::Raw) {
    return raw_res.small_raw_icon(type.rawId);
  }

  return raw_res.small_product_icon(type.rawId);
}

std::vector<int> stockedSlots(
  const FirmMarket* _7kaaMarket
) {
  const auto slotOrder = [&](const int slot) {
    return orderOf(*of(_7kaaMarket->market_goods_array[slot]));
  };

  std::vector<int> slots;
  for (auto slot = 0; slot < MAX_MARKET_GOODS; slot++) {
    if (of(_7kaaMarket->market_goods_array[slot])) {
      slots.push_back(slot);
    }
  }

  std::sort(
    slots.begin(),
    slots.end(),
    [&](const int a, const int b) { return slotOrder(a) < slotOrder(b); }
  );

  return slots;
}

} // namespace Ambition::Goods
