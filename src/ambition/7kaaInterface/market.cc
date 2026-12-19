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
 * Implementation file for _7kaaAmbitionInterface::Market.
 */

#define _AMBITION_IMPLEMENTATION
#include "7kaaInterface/market.hh"

#include <algorithm>
#include <string>
#include <vector>

#include "pragma_silence_7kaa_warnings.hh"
#include "COLOR.h"
#include "OBUTT3D.h"
#include "OCONFIG.h"
#include "GAMEDEF.h"
#include "OF_MARK.h"
#include "OFONT.h"
#include "OHELP.h"
#include "OINFO.h"
#include "OMISC.h"
#include "OMOUSE.h"
#include "ONATION.h"
#include "OREMOTE.h"
#include "OSE.h"
#include "OVGA.h"
#include "VideoLayout.h"
#include "gettext.h"
#include "vga_util.h"
#pragma GCC diagnostic pop

#include "7kaaInterface/building.hh"
#include "7kaaInterface/draw.hh"
#include "Ambition_combobox.hh"
#include "Ambition_goods.hh"
#include "Ambition_tooltip.hh"
#include "Ambition_user_interface.hh"
#include "format.hh"


namespace _7kaaAmbitionInterface::Market {

namespace {

using Ambition::Goods::Kind;
using Ambition::UserInterface::Combobox;
using Ambition::UserInterface::Rectangle;
using Tooltip = Ambition::UserInterface::Tooltip::Content;

const char* RESTOCK_OPTIONS[] = {
  N_("Any"),
  N_("Factory"),
  N_("Mine"),
  N_("None"),
};

/** Sizes that differ between the 800x600 and the stretched 1080p sidebar. */
struct Metrics {
  /** A group heading ("Raw Materials", "Products") and the gap below it. */
  int headingHeight;
  int headingPitch;
  /** A goods row and the gap below it. */
  int rowHeight;
  int rowPitch;
  /** A line of the income and restock box and the distance between lines. */
  int lineHeight;
  int linePitch;
  int footerPadding;
};

/** 1080p: two-line rows with a stock bar across the second line. */
constexpr Metrics FULL_HD = {
  .headingHeight = 18,
  .headingPitch = 20,
  .rowHeight = 32,
  .rowPitch = 34,
  .lineHeight = 18,
  .linePitch = 22,
  .footerPadding = 5,
};

/** 800x600: one-line rows with the stock bar behind the stock number. */
constexpr Metrics CLASSIC = {
  .headingHeight = 14,
  .headingPitch = 15,
  .rowHeight = 17,
  .rowPitch = 18,
  .lineHeight = 17,
  .linePitch = 20,
  .footerPadding = 4,
};

const Metrics& metrics() {
  return VideoLayout::fullHDEnabled() ? FULL_HD : CLASSIC;
}

/** Text inside the panels starts this far from the left of the pane. */
constexpr auto TEXT_LEFT = 5;
/** Values end this far from the right of the pane. */
constexpr auto TEXT_RIGHT = 5;
constexpr auto ICON_SIZE = 10;
/** Room for the icon before a goods name. */
constexpr auto NAME_LEFT = 21;
constexpr auto GAP = 8;

/**
 * The fill of a stock bar: a body colour with a darker bottom line from the
 * same palette ramp, as 7kaa draws hit point bars.
 */
struct BarColours {
  int body;
  int shade;
};
/** Gold, the ramp of the hit point bar of a 100-hit-point unit. */
constexpr BarColours BAR_NORMAL = { VGA_YELLOW + 1, VGA_YELLOW + 3 };
/** Brick orange: a product that Towns want and that is running out. */
constexpr BarColours BAR_LOW = { VGA_ORANGE + 1, VGA_ORANGE + 3 };

/** INFO_X1 and INFO_X2. */
int paneLeft() { return Ambition::UserInterface::infoPaneLeft(); }
int paneRight() { return paneLeft() + 204; }
/** The right edge of values and column headings. */
int valueRight() {
  return VideoLayout::fullHDEnabled() ? paneRight() - TEXT_RIGHT : paneRight() - 18;
}

int listTop() {
  return Ambition::UserInterface::infoPaneContents().start.top + 52;
}

/**
 * The top of the Hire Caravan button: the lower button row of the pane, as
 * for the Caravan's Clone button, or near the bottom of the stretched pane in
 * 1080p.
 */
int hireButtonTop() {
  if (VideoLayout::fullHDEnabled()) {
    return INFO_EXTENDED_Y2
      - Ambition::UserInterface::BUTTON_SIZE_WITH_SHADOW.height
      - 5;
  }

  return Ambition::UserInterface::lowerButtonRow().start.top;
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

/** Copy the back buffer, which holds the panels without their text, to the front. */
void clearToPanel(
  const Rectangle& area
) {
  vga_util.blt_buf(
    area.start.left,
    area.start.top,
    area.end.left,
    area.end.top,
    0
  );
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
 * Put text ending at the right of an area, after clearing the area. Text too
 * wide for the area starts at its left and is cut off at its right.
 */
void putRightAligned(
  const Rectangle& area,
  const int top,
  const std::string& text
) {
  clearToPanel(area);
  const auto left = std::max(area.start.left, area.end.left - textWidth(text) + 1);
  putText(left, top, text, area.end.left);
}

bool canTrade(
  const FirmMarket* _7kaaMarket
) {
  if (::config.show_ai_info || !nation_array.player_recno) {
    return true;
  }

  return nation_array[_7kaaMarket->nation_recno]
    ->get_relation(nation_array.player_recno)->trade_treaty;
}

bool isOwn(
  const FirmMarket* _7kaaMarket
) {
  return _7kaaMarket->nation_recno == nation_array.player_recno;
}

bool showsControls(
  const FirmMarket* _7kaaMarket
) {
  return isOwn(_7kaaMarket) || ::config.show_ai_info;
}

std::vector<std::string> restockOptions() {
  std::vector<std::string> options;
  for (const auto option : RESTOCK_OPTIONS) {
    options.push_back(_(option));
  }
  return options;
}

std::string stockText(
  const FirmMarket* _7kaaMarket,
  const MarketGoods& goods
) {
  return format(
    "%d/%d",
    static_cast<int>(goods.stock_qty),
    static_cast<int>(_7kaaMarket->max_stock_qty)
  );
}

/** The number at the right of a goods row: deliveries, or sales and demand. */
std::string flowText(
  MarketGoods& goods,
  const Kind kind
) {
  if (kind == Kind::Raw) {
    return format("%d", static_cast<int>(goods.supply_30days()));
  }
  if (!VideoLayout::fullHDEnabled()) {
    return format("%d", static_cast<int>(goods.sale_qty_30days()));
  }
  return format(
    "%d / %d",
    static_cast<int>(goods.sale_qty_30days()),
    static_cast<int>(goods.month_demand)
  );
}

BarColours barColours(
  const FirmMarket* _7kaaMarket,
  const MarketGoods& goods,
  const Kind kind
) {
  if (kind == Kind::Product
    && goods.month_demand > 0
    && goods.stock_qty < _7kaaMarket->max_stock_qty / 10
  ) {
    return BAR_LOW;
  }
  return BAR_NORMAL;
}

/**
 * Fill the inside of a stock bar's sunken box in proportion to the stock, on
 * the front buffer. The box itself is in the back buffer, drawn on repaint.
 */
void drawBar(
  const Rectangle& area,
  const FirmMarket* _7kaaMarket,
  const MarketGoods& goods,
  const Kind kind
) {
  clearToPanel(area);

  const auto fraction = std::clamp(
    goods.stock_qty / std::max(_7kaaMarket->max_stock_qty, 1.0f),
    0.0f,
    1.0f
  );
  const auto filled = static_cast<int>(area.width() * fraction + 0.5f);
  if (filled <= 0) {
    return;
  }

  const auto colours = barColours(_7kaaMarket, goods, kind);
  const auto right = area.start.left + filled - 1;
  vga_front.bar(area.start.left, area.start.top, right, area.end.top - 1, colours.body);
  vga_front.bar(area.start.left, area.end.top, right, area.end.top, colours.shade);
}

/** A small raised button with a cross, to clear a row's goods. */
void drawClearButton(
  const Rectangle& area
) {
  vga_util.d3_panel_up(
    area.start.left,
    area.start.top,
    area.end.left,
    area.end.top
  );

  const auto size = std::min(area.width(), area.height()) - 8;
  const auto left = area.start.left + (area.width() - size) / 2;
  const auto top = area.start.top + (area.height() - size) / 2;
  for (auto thickness = 0; thickness < 2; thickness++) {
    vga_front.line(left + thickness, top, left + size - 1 + thickness, top + size - 1, V_BLACK);
    vga_front.line(left + size - 1 + thickness, top, left + thickness, top + size - 1, V_BLACK);
  }
}

Tooltip goodsTooltip(
  const FirmMarket* _7kaaMarket,
  MarketGoods& goods,
  const Ambition::Goods::Type type
) {
  auto tooltip = Tooltip()
    .title(Ambition::Goods::name(type))
    .value(_("Stock"), stockText(_7kaaMarket, goods));

  if (type.kind == Kind::Raw) {
    return tooltip
      .value(
        _("Delivered in 30 days"),
        format("%d", static_cast<int>(goods.supply_30days()))
      )
      .separator()
      .text(
        _("Towns do not buy raw materials. Caravans take them from here to factories. Only deliveries from linked mines and factories count as delivered."),
        Ambition::UserInterface::Tooltip::Tone::Subdued
      );
  }

  return tooltip
    .value(
      _("Sold in 30 days"),
      format("%d", static_cast<int>(goods.sale_qty_30days()))
    )
    .value(
      _("Monthly demand"),
      format("%d", static_cast<int>(goods.month_demand))
    )
    .value(
      _("Sales in 365 days"),
      misc.format(static_cast<int>(goods.sales_365days()), 2)
    )
    .separator()
    .value(_("Made from"), _(raw_res[type.rawId]->name));
}

//----------------------------- Layout -----------------------------//

struct Heading {
  Rectangle area;
  Kind kind;
};

struct Row {
  Rectangle area;
  int slot;
  Ambition::Goods::Type type;
  /** Where the name ends; the flow takes the rest of the first line. */
  int nameRight;
  /** The number at the right of the first line. */
  Rectangle flow;
  /** The stock bar, and in 800x600 the box it shares with the stock number. */
  Rectangle bar;
  Rectangle stock;
  Rectangle clearButton;
};

struct Footer {
  Rectangle area;
  int incomeTop;
  Rectangle incomeValue;
  int restockTop;
  Rectangle restockField;
};

struct Layout {
  short marketRecno = 0;
  bool showsControls = false;
  std::vector<Heading> headings;
  std::vector<Row> rows;
  Footer footer;
  Rectangle hireButton;
  Rectangle hireCount;
};

/**
 * The income line, then "Restock From" and its drop-down list. Both values end
 * at the same right edge. The income value moves under its label and the
 * drop-down list under "Restock From" when a line is too narrow for both.
 */
Footer layOutFooter(
  FirmMarket* _7kaaMarket,
  const int bottom
) {
  const auto& m = metrics();
  const auto left = paneLeft() + TEXT_LEFT;
  const auto right = paneRight() - TEXT_RIGHT;
  const auto income = std::string(
    misc.format(static_cast<int>(_7kaaMarket->income_365days()), 2)
  );

  auto line = 1 + m.footerPadding;
  Footer footer;
  footer.incomeTop = line;
  auto incomeValueLeft = left + textWidth(_("Yearly Income")) + GAP;
  if (incomeValueLeft + textWidth(income) > right) {
    line += m.lineHeight - 1;
    incomeValueLeft = left;
  }
  const auto incomeValueTop = line;

  line += m.linePitch;
  footer.restockTop = line;
  const auto fieldWidth = Combobox::width(restockOptions());
  const auto fieldLeft = right - fieldWidth + 1;
  if (left + textWidth(_("Restock From")) + GAP > fieldLeft) {
    line += m.linePitch;
  }
  const auto fieldTop = line;

  const auto height = line + m.lineHeight + m.footerPadding + 1;
  const auto top = bottom - height + 1;

  footer.area = Rectangle::fromPixel({ paneLeft(), top }, paneRight() - paneLeft() + 1, height);
  footer.incomeTop += top;
  footer.restockTop += top;
  footer.incomeValue = Rectangle::fromPixel(
    { incomeValueLeft, top + incomeValueTop },
    right - incomeValueLeft + 1,
    m.lineHeight
  );
  footer.restockField = Rectangle::fromPixel(
    { fieldLeft, top + fieldTop },
    fieldWidth,
    m.lineHeight
  );
  return footer;
}

Layout layOut(
  FirmMarket* _7kaaMarket
) {
  const auto& m = metrics();
  const auto fullHD = VideoLayout::fullHDEnabled();
  const auto left = paneLeft();
  const auto right = paneRight();
  const auto width = right - left + 1;

  Layout layout;
  layout.marketRecno = _7kaaMarket->firm_recno;
  layout.showsControls = showsControls(_7kaaMarket);

  auto y = listTop();
  const auto slots = Ambition::Goods::stockedSlots(_7kaaMarket);
  for (const auto kind : { Kind::Raw, Kind::Product }) {
    auto headingAdded = false;
    for (const auto slot : slots) {
      const auto type = *Ambition::Goods::of(_7kaaMarket->market_goods_array[slot]);
      if (type.kind != kind) {
        continue;
      }

      if (!headingAdded) {
        layout.headings.push_back({
          .area = Rectangle::fromPixel({ left, y }, width, m.headingHeight),
          .kind = kind,
        });
        y += m.headingPitch;
        headingAdded = true;
      }

      Row row;
      row.area = Rectangle::fromPixel({ left, y }, width, m.rowHeight);
      row.slot = slot;
      row.type = type;
      if (fullHD) {
        // Line 1: icon, name, flow. Line 2: stock bar, stock, clear button.
        // A name too long to leave MIN_FLOW_WIDTH for the flow is cut off.
        constexpr auto MIN_FLOW_WIDTH = 40;
        row.nameRight = std::min(
          left + NAME_LEFT + textWidth(Ambition::Goods::name(type)) - 1,
          valueRight() - MIN_FLOW_WIDTH - GAP
        );
        const auto flowLeft = row.nameRight + GAP + 1;
        row.flow = Rectangle::fromPixel({ flowLeft, y + 1 }, valueRight() - flowLeft + 1, 16);
        row.bar = Rectangle::fromPixel({ left + TEXT_LEFT, y + 19 }, 118, 10);
        row.stock = Rectangle::fromPixel({ left + 128, y + 16 }, 52, 15);
        row.clearButton = Rectangle::fromPixel({ right - 20, y + 16 }, 17, 15);
      } else {
        // One line: icon, short name, stock bar with the stock on it, flow,
        // clear button.
        row.clearButton = Rectangle::fromPixel({ right - 16, y + 1 }, 15, m.rowHeight - 2);
        row.flow = Rectangle::fromPixel({ valueRight() - 24, y + 1 }, 25, m.rowHeight - 2);
        row.bar = Rectangle::fromPixel({ right - 74, y + 2 }, 30, m.rowHeight - 4);
        row.stock = row.bar.inner(1);
        row.nameRight = row.bar.start.left - 4;
      }
      layout.rows.push_back(row);
      y += m.rowPitch;
    }
  }

  layout.hireButton = Rectangle::fromPixel(
    { left, hireButtonTop() },
    Ambition::UserInterface::BUTTON_SIZE
  );
  const auto hireTextLeft = left + Ambition::UserInterface::BUTTON_SIZE_WITH_SHADOW.width + 7;
  layout.hireCount = Rectangle::fromPixel(
    {
      hireTextLeft,
      fullHD
        ? layout.hireButton.start.top + 21
        : textTop(layout.hireButton.start.top, Ambition::UserInterface::BUTTON_SIZE.height),
    },
    right - hireTextLeft + 1,
    font_san.height()
  );
  layout.footer = layOutFooter(_7kaaMarket, layout.hireButton.start.top - 4);

  return layout;
}

//----------------------------- State -----------------------------//

Layout layout;
Combobox restockCombobox;
Button3D hireButton;
char lastNoTrade = -1;

void drawHeading(
  const Heading& heading
) {
  const auto& area = heading.area;
  vga_util.d3_panel_down(area.start.left, area.start.top, area.end.left, area.end.top);

  const auto fullHD = VideoLayout::fullHDEnabled();
  const auto label = std::string(heading.kind == Kind::Raw ? _("Raw Materials") : _("Products"));
  const auto column = std::string(
    heading.kind == Kind::Raw
      ? _("Supply")
      : fullHD ? _("Sold / Demand") : _("Sold")
  );
  const auto top = textTop(area.start.top, area.height());
  putText(area.start.left + TEXT_LEFT, top, label);

  // The column heading ends where the numbers below it end.
  putText(valueRight() - textWidth(column) + 1, top, column, valueRight());
}

void drawRow(
  FirmMarket* _7kaaMarket,
  const Row& row,
  const int refreshFlag
) {
  auto& goods = _7kaaMarket->market_goods_array[row.slot];
  const auto fullHD = VideoLayout::fullHDEnabled();
  const auto& area = row.area;
  const auto lineTop = textTop(area.start.top, fullHD ? 18 : area.height());

  if (refreshFlag == INFO_REPAINT) {
    vga_util.d3_panel_up(area.start.left, area.start.top, area.end.left, area.end.top);

    vga_front.put_bitmap_trans(
      area.start.left + TEXT_LEFT,
      lineTop + (font_san.height() - ICON_SIZE) / 2,
      Ambition::Goods::smallIcon(row.type)
    );

    const auto name = fullHD
      ? Ambition::Goods::name(row.type)
      : _(raw_res[row.type.rawId]->name);
    putText(area.start.left + NAME_LEFT, lineTop, name, row.nameRight);

    vga_util.d3_panel_down(row.bar.start.left, row.bar.start.top, row.bar.end.left, row.bar.end.top);
    if (isOwn(_7kaaMarket)) {
      drawClearButton(row.clearButton);
    }
  }

  putRightAligned(row.flow, lineTop, flowText(goods, row.type.kind));

  if (fullHD) {
    drawBar(row.bar.inner(1), _7kaaMarket, goods, row.type.kind);
    clearToPanel(row.stock);
    putText(row.stock.start.left, textTop(row.stock.start.top, row.stock.height()), stockText(_7kaaMarket, goods), row.stock.end.left);
  } else {
    // The bar fills the sunken stock box, with the stock number over it.
    drawBar(row.stock, _7kaaMarket, goods, row.type.kind);
    const auto stock = format("%d", static_cast<int>(goods.stock_qty));
    putText(row.stock.end.left - 1 - textWidth(stock) + 1, lineTop, stock, row.stock.end.left);
  }
}

void drawFooter(
  FirmMarket* _7kaaMarket,
  const int refreshFlag
) {
  const auto& footer = layout.footer;
  const auto& m = metrics();
  const auto income = std::string(
    misc.format(static_cast<int>(_7kaaMarket->income_365days()), 2)
  );

  if (refreshFlag == INFO_REPAINT) {
    vga_util.d3_panel_up(
      footer.area.start.left,
      footer.area.start.top,
      footer.area.end.left,
      footer.area.end.top
    );
    const auto left = footer.area.start.left + TEXT_LEFT;
    putText(left, textTop(footer.incomeTop, m.lineHeight), _("Yearly Income"));
    putText(left, textTop(footer.restockTop, m.lineHeight), _("Restock From"));
  }

  // The open restock list covers the income value: leave it until the list
  // closes, as the goods rows are.
  const auto& value = footer.incomeValue;
  if (refreshFlag == INFO_REPAINT || !restockCombobox.isOpen()) {
    putRightAligned(value, textTop(value.start.top, value.height()), income);
  }

  restockCombobox.draw(
    footer.restockField,
    restockOptions(),
    _7kaaMarket->restock_type,
    isOwn(_7kaaMarket),
    refreshFlag
  );
}

void drawHireButton(
  FirmMarket* _7kaaMarket,
  const int refreshFlag
) {
  const auto canHire = _7kaaMarket->can_hire_caravan();

  if (refreshFlag == INFO_REPAINT) {
    hireButton.paint(layout.hireButton.start.left, layout.hireButton.start.top, 'A', "HIRECARA");
    Draw::buttonKeybind(GETKEY(KEYEVENT_FIRM_PATROL), hireButton);

    if (VideoLayout::fullHDEnabled()) {
      putText(layout.hireCount.start.left, layout.hireButton.start.top + 3, _("Hire Caravan"));
    }
  }

  if (canHire) {
    hireButton.enable();
  } else {
    hireButton.disable();
  }

  const auto& count = layout.hireCount;
  clearToPanel(count);
  putText(count.start.left, count.start.top, format(_("Can hire %d more"), canHire), count.end.left);
}

void sendRestock(
  FirmMarket* _7kaaMarket,
  const int restockType
) {
  if (!remote.is_enable()) {
    _7kaaMarket->set_restock(restockType);
    return;
  }

  // message structure : <firm recno> <restock type>
  auto shortPtr = reinterpret_cast<short*>(
    remote.new_send_queue_msg(MSG_F_MARKET_SET_RESTOCK, 2 * sizeof(short))
  );
  shortPtr[0] = _7kaaMarket->firm_recno;
  shortPtr[1] = restockType;
}

void sendClear(
  FirmMarket* _7kaaMarket,
  const int slot
) {
  if (!remote.is_enable()) {
    _7kaaMarket->clear_market_goods(slot + 1);
    info.disp();
    return;
  }

  // message structure : <firm recno> <zero-based goods index>
  auto shortPtr = reinterpret_cast<short*>(
    remote.new_send_queue_msg(MSG_F_MARKET_SCRAP, 2 * sizeof(short))
  );
  shortPtr[0] = _7kaaMarket->firm_recno;
  shortPtr[1] = slot;
}

} // namespace


void drawPanel(
  FirmMarket* _7kaaMarket,
  const int refreshFlag
) {
  const char noTrade = !canTrade(_7kaaMarket);
  if (lastNoTrade != noTrade) {
    lastNoTrade = noTrade;
    if (refreshFlag == INFO_UPDATE) {
      info.disp();
      return;
    }
  }

  if (refreshFlag == INFO_REPAINT) {
    if (layout.marketRecno != _7kaaMarket->firm_recno) {
      restockCombobox.close();
    }
    layout = layOut(_7kaaMarket);
  }

  if (noTrade) {
    if (refreshFlag == INFO_REPAINT) {
      const auto top = listTop();
      vga_util.d3_panel_up(paneLeft(), top, paneRight(), top + 51);
      font_san.put_paragraph(
        paneLeft(),
        top + 8,
        paneRight(),
        top + 51,
        _("You're not permitted to trade with this market."),
        4,
        1,
        1,
        Font::CENTER_JUSTIFY
      );
    }
    return;
  }

  // While the restock list is open it covers part of the goods list, which
  // is left as it was until the list closes and the pane is repainted.
  const auto listOpen = restockCombobox.isOpen() && layout.showsControls;
  if (!listOpen || refreshFlag == INFO_REPAINT) {
    for (const auto& heading : layout.headings) {
      if (refreshFlag == INFO_REPAINT) {
        drawHeading(heading);
      }
    }
    for (const auto& row : layout.rows) {
      drawRow(_7kaaMarket, row, refreshFlag);
    }
  }

  if (layout.rows.empty() && refreshFlag == INFO_REPAINT) {
    putText(paneLeft() + TEXT_LEFT, listTop() + 2, _("No goods in stock"));
  }

  if (!listOpen) {
    for (const auto& row : layout.rows) {
      // The clear button has its own help text (MK_CLEAR).
      if (isOwn(_7kaaMarket)
        && Ambition::UserInterface::mouseCursorInArea(row.clearButton)
      ) {
        continue;
      }
      Ambition::UserInterface::Tooltip::attach(row.area, [=]() {
        return goodsTooltip(
          _7kaaMarket,
          _7kaaMarket->market_goods_array[row.slot],
          row.type
        );
      });
    }
  }

  if (!layout.showsControls) {
    return;
  }

  drawHireButton(_7kaaMarket, refreshFlag);
  // Last, so that the open restock list covers what is above it.
  drawFooter(_7kaaMarket, refreshFlag);
}

bool detectPanel(
  FirmMarket* _7kaaMarket
) {
  if (!isOwn(_7kaaMarket) || !canTrade(_7kaaMarket)) {
    return false;
  }

  help.set_help(
    layout.footer.area.start.left,
    layout.footer.incomeTop,
    layout.footer.area.end.left,
    layout.footer.restockTop - 1,
    "MK_INCOM"
  );
  help.set_help(
    layout.footer.restockField.start.left,
    layout.footer.restockField.start.top,
    layout.footer.restockField.end.left,
    layout.footer.restockField.end.top,
    "MK_RSTKS"
  );

  const auto restock = restockCombobox.detect();
  if (restock.toggled) {
    if (restock.chosen >= 0 && restock.chosen != _7kaaMarket->restock_type) {
      sendRestock(_7kaaMarket, restock.chosen);
      se_ctrl.immediate_sound("TURN_OFF");
    }
    info.disp();
  }
  // A click that closes the list does nothing else, so that it cannot clear the
  // stock of a row that the list was covering.
  if (restock.clicked || restock.toggled) {
    return true;
  }

  for (const auto& row : layout.rows) {
    const auto& button = row.clearButton;
    help.set_help(button.start.left, button.start.top, button.end.left, button.end.top, "MK_CLEAR");
    if (Ambition::UserInterface::detectMouseClick(button)) {
      sendClear(_7kaaMarket, row.slot);
      se_ctrl.immediate_sound("TURN_OFF");
      return true;
    }
  }

  if (hireButton.detect(GETKEY(KEYEVENT_FIRM_PATROL))) {
    _7kaaMarket->hire_caravan(COMMAND_PLAYER);
    Building::playCaravanHireSound(_7kaaMarket);
    return true;
  }

  return false;
}

} // namespace _7kaaAmbitionInterface::Market
