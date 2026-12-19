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
 * Implementation file for Ambition::QualityOfLife.
 */

#include "Ambition_quality_of_life.hh"

#include <algorithm>

#define _AMBITION_IMPLEMENTATION
#include "pragma_silence_7kaa_warnings.hh"
#include "ConfigAdv.h"
#include "GAMEDEF.h"
#include "OF_MARK.h"
#include "OFIRM.h"
#include "OFIRMA.h"
#include "OFIRMID.h"
#include "ORAWRES.h"
#include "OTOWN.h"
#pragma GCC diagnostic pop

#include "format.hh"
#include "gettext.h"


namespace Ambition::QualityOfLife {

using UserInterface::Tooltip::Content;
using UserInterface::Tooltip::Tone;

namespace {

/** Town::update_target_loyalty() only applies quality of life above this. */
constexpr auto QUALITY_OF_LIFE_LOYALTY_FLOOR = 30;

int percentOfDemand(
  const float purchase,
  const float demand
) {
  return static_cast<int>(100 * purchase / (demand * MAX_PRODUCT) + 0.5f);
}

} // namespace

Breakdown of(
  Town* _7kaaTown
) {
  Breakdown breakdown;
  breakdown.joblessPopulation = _7kaaTown->jobless_population;
  breakdown.workerPopulation = _7kaaTown->worker_population();

  /* The arithmetic below is written exactly as in
   * Town::update_quality_of_life(), so that the result rounds the same. */
  const float townDemand
    = (float) _7kaaTown->jobless_population * (float) PEASANT_GOODS_MONTH_DEMAND
    + (float) _7kaaTown->worker_population() * (float) WORKER_GOODS_MONTH_DEMAND;
  breakdown.demand = townDemand;

  std::vector<float> productPurchase(MAX_PRODUCT, (float) 0);

  for (auto i = 0; i < _7kaaTown->linked_firm_count; i++) {
    if (_7kaaTown->linked_firm_enable_array[i] != LINK_EE) {
      continue;
    }

    const auto firm = firm_array[_7kaaTown->linked_firm_array[i]];
    if (firm->firm_id != FIRM_MARKET) {
      continue;
    }

    const auto market = static_cast<FirmMarket*>(firm);
    const std::string marketName = market->firm_name();

    auto marketGoods = market->market_goods_array;
    for (auto j = 0; j < MAX_MARKET_GOODS; j++, marketGoods++) {
      if (!marketGoods->product_raw_id || marketGoods->month_demand == 0) {
        continue;
      }

      float monthSaleQty = marketGoods->sale_qty_30days();

      /* Added to the kind's purchase directly, not through purchase: built
       * with x87 floating point, the sum must see the same intermediate
       * precision as in the game. */
      float& kindPurchase = productPurchase[marketGoods->product_raw_id - 1];
      float purchase;
      if (monthSaleQty > marketGoods->month_demand) {
        kindPurchase += townDemand;
        purchase = townDemand;
      } else if (marketGoods->month_demand > townDemand) {
        kindPurchase += monthSaleQty * townDemand / marketGoods->month_demand;
        purchase = monthSaleQty * townDemand / marketGoods->month_demand;
      } else {
        kindPurchase += monthSaleQty;
        purchase = monthSaleQty;
      }

      breakdown.sources.push_back({
        .market = marketName,
        .product = raw_res.product_name(marketGoods->product_raw_id),
        .productRawId = marketGoods->product_raw_id,
        .purchase = purchase,
      });
    }
  }

  /* A Town buys no more of a kind of goods than it wants, however many
   * Markets sell it. */
  float totalPurchase = (float) 0;
  for (auto i = 0; i < MAX_PRODUCT; i++) {
    const float counted = std::min(productPurchase[i], townDemand);
    breakdown.productPurchase.push_back(counted);
    totalPurchase += counted;
  }

  /* A Town always has people, but avoid dividing by nothing all the same. */
  breakdown.value = townDemand > 0
    ? int( (float)100 * totalPurchase / (townDemand * MAX_PRODUCT) )
    : _7kaaTown->quality_of_life;

  return breakdown;
}

Content tooltip(
  Town* _7kaaTown
) {
  const auto breakdown = of(_7kaaTown);
  const int qualityOfLife = _7kaaTown->quality_of_life;

  Content content;
  content.title(format(_("Goods supplied: %d%%"), qualityOfLife));
  content.text(
    format(
      _("How much of the goods this Town buys each month its linked Markets can sell to it.  There are %d kinds of goods, so each kind fully supplied gives about %d%%."),
      MAX_PRODUCT,
      100 / MAX_PRODUCT
    ),
    Tone::Subdued
  );

  content.separator();
  if (breakdown.joblessPopulation) {
    content.value(
      format(
        _("Peasants (%d x %.1f)"),
        breakdown.joblessPopulation,
        static_cast<double>(PEASANT_GOODS_MONTH_DEMAND)
      ),
      format("%.1f", breakdown.joblessPopulation * PEASANT_GOODS_MONTH_DEMAND)
    );
  }
  if (breakdown.workerPopulation) {
    content.value(
      format(
        _("Workers (%d x %d)"),
        breakdown.workerPopulation,
        WORKER_GOODS_MONTH_DEMAND
      ),
      format("%.1f", breakdown.workerPopulation * 1.0 * WORKER_GOODS_MONTH_DEMAND)
    );
  }
  content.value(
    _("Goods wanted each month"),
    format("%.1f", static_cast<double>(breakdown.demand))
  );

  content.separator();
  if (breakdown.sources.empty()) {
    content.text(_("No linked Market sells goods to this Town."), Tone::Negative);
  }
  /* Kind by kind, so that the Markets selling the same kind are together. */
  auto sources = breakdown.sources;
  std::stable_sort(
    sources.begin(),
    sources.end(),
    [](const Source& a, const Source& b) {
      return a.productRawId < b.productRawId;
    }
  );
  for (std::size_t i = 0; i < sources.size(); i++) {
    const auto& source = sources[i];
    const auto percent = breakdown.demand > 0
      ? percentOfDemand(source.purchase, breakdown.demand)
      : 0;
    content.value(
      format(_("%s from %s"), source.product.c_str(), source.market.c_str()),
      format("+%d%%", percent),
      percent > 0 ? Tone::Positive : Tone::Subdued
    );

    /* A kind sold by several Markets counts only once.  Shown whenever
     * several Markets sell it, not only when the limit is reached, so that
     * the tooltip does not change height as sales go up and down. */
    const auto firstOfKind
      = i == 0 || sources[i - 1].productRawId != source.productRawId;
    const auto lastOfKind = i + 1 == sources.size()
      || sources[i + 1].productRawId != source.productRawId;
    if (lastOfKind && !firstOfKind) {
      const auto kindPercent = breakdown.demand > 0
        ? percentOfDemand(
            breakdown.productPurchase[source.productRawId - 1],
            breakdown.demand
          )
        : 0;
      content.value(
        format(
          _("%s in total (at most %d%%)"),
          source.product.c_str(),
          100 / MAX_PRODUCT
        ),
        format("+%d%%", kindPercent),
        kindPercent > 0 ? Tone::Positive : Tone::Subdued
      );
    }
  }

  std::string missing;
  for (auto rawId = 1; rawId <= MAX_PRODUCT; rawId++) {
    const auto supplied = std::any_of(
      breakdown.sources.begin(),
      breakdown.sources.end(),
      [rawId](const Source& source) { return source.productRawId == rawId; }
    );
    if (!supplied) {
      if (!missing.empty()) {
        missing += ", ";
      }
      missing += raw_res.product_name(rawId);
    }
  }
  if (!missing.empty() && !breakdown.sources.empty()) {
    content.text(format(_("Not supplied: %s"), missing.c_str()), Tone::Negative);
  }
  /* Always shown: sales go on all day, so showing it only when the value
   * differs would make it keep appearing and disappearing.  The changing
   * number is on a short line of its own, so that its width can never make
   * the text wrap onto another line and the tooltip change height. */
  content.text(_("The Town updates this every day."), Tone::Subdued);
  content.text(
    format(_("With today's sales it will be %d%%."), breakdown.value),
    Tone::Subdued
  );

  content.separator();
  if (config_adv.town_loyalty_qol) {
    const auto loyaltyEffect = (qualityOfLife - 50) / 3;
    content.modifier(
      format(
        _("Loyalty target of each race above %d"),
        QUALITY_OF_LIFE_LOYALTY_FLOOR
      ),
      loyaltyEffect
    );
    if (loyaltyEffect == 0) {
      content.text(
        _("Less than half supplied lowers loyalty, more than half raises it."),
        Tone::Subdued
      );
    }
  }
  if (qualityOfLife > 0) {
    content.value(
      _("Population growth"),
      format("+%d%%", qualityOfLife),
      Tone::Positive
    );
  }

  return content;
}

} // namespace Ambition::QualityOfLife
