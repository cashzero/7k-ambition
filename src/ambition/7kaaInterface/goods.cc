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
 * Implementation file for _7kaaAmbitionInterface::Goods.
 */

#define _AMBITION_IMPLEMENTATION
#include "7kaaInterface/goods.hh"

#include "Ambition_goods.hh"


namespace _7kaaAmbitionInterface::Goods {

std::vector<int> stockedMarketSlots(
  const FirmMarket* _7kaaMarket
) {
  return Ambition::Goods::stockedSlots(_7kaaMarket);
}

} // namespace _7kaaAmbitionInterface::Goods
