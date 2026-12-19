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
 * Header file for Ambition::QualityOfLife.
 *
 * Explains a Town's quality of life (shown as "Goods supplied") by repeating
 * Town::update_quality_of_life() one Market and product at a time, which this
 * must be kept in step with.  As there, each kind of goods counts at most the
 * Town's whole demand, however many Markets sell it.
 *
 * Nothing here changes any game state, so it is safe to call from the
 * interface, including in multiplayer.
 */

#pragma once

#include <string>
#include <vector>

#include "Ambition_tooltip.hh"

class Town;


namespace Ambition::QualityOfLife {

/** Goods of one kind that one linked Market sells to the Town. */
struct Source {
  std::string market;
  std::string product;
  int productRawId;
  /** The goods counted as bought by the Town each month. */
  float purchase;
};

struct Breakdown {
  int joblessPopulation = 0;
  int workerPopulation = 0;
  /** The goods the Town wants to buy each month. */
  float demand = 0;
  std::vector<Source> sources;
  /**
   * The goods of each kind counted as bought each month, from all Markets
   * together and at most the demand.  Indexed by the product's raw id - 1.
   */
  std::vector<float> productPurchase;
  /** The quality of life as the game would work it out now. */
  int value = 0;
};

/** Work out the quality of life of a Town, recording where it comes from. */
Breakdown of(
  Town* _7kaaTown
);

/** Explain the "Goods supplied" quality of life of a Town. */
UserInterface::Tooltip::Content tooltip(
  Town* _7kaaTown
);

} // namespace Ambition::QualityOfLife
