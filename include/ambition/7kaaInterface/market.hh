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
 * Header file for _7kaaAmbitionInterface::Market.
 *
 * The part of a Market's info pane below its name and hit points: the goods
 * it holds, grouped into raw materials and products, then its yearly income,
 * where it restocks from, and the Hire Caravan button. Every stocked kind of
 * goods is listed at once, so nothing needs paging. The income, restock and
 * hire controls sit at the bottom of the pane, which in 1080p is the bottom
 * of the stretched sidebar.
 */

#pragma once

class FirmMarket;


namespace _7kaaAmbitionInterface::Market {

/** Draw the panel, for FirmMarket::put_info(). */
void drawPanel(
  FirmMarket* _7kaaMarket,
  const int refreshFlag
);

/**
 * Handle a click on the panel, for FirmMarket::detect_info().
 *
 * \returns Whether the click was used.
 */
bool detectPanel(
  FirmMarket* _7kaaMarket
);

} // namespace _7kaaAmbitionInterface::Market

#ifndef _AMBITION_IMPLEMENTATION
/** Allow 7kaa to call using Ambition::*. */
namespace Ambition = _7kaaAmbitionInterface;
#endif
