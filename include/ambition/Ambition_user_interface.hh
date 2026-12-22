/*
 * Seven Kingdoms: Ambition
 *
 * Copyright 2025–2026 Tim Sviridov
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
 * Header file for Ambition::UserInterface.
 */

#pragma once

#include "COLOR.h"
#include "OFONT.h"
#include "OVGA.h"

#include <vector>

#include "Ambition_coordinates.hh"

class Button3D;
class Font;
class GetA;
class SlideVBar;


namespace Ambition::UserInterface {

enum class BuildingMenu {
  _7kaa,

  AssassinationConfirmation,
  StealReportConfirmation,
};

enum class Clear {
  None,
  TextArea,
  EntireArea,
};

enum class HorizontalAlignment {
  Left,
  Centre,
  Right,
};
enum class VerticalAlignment {
  Top,
  Centre,
  Bottom,
};


extern int rankReportComparison7kaaNationRecordNumber;

extern BuildingMenu buildingMenu;
extern int reportType;
extern short selected7kaaFirmOrTownRecordNumber;


struct Pixel {
  int left;
  int top;

  constexpr bool operator==(const Pixel rhs) const noexcept {
    return left == rhs.left && top == rhs.top;
  }
};

struct Size {
  int width = 0;
  int height = 0;
};

struct Rectangle {
  Pixel start;
  Pixel end;

  constexpr static Rectangle fromPixel(
    const Pixel start,
    const int width,
    const int height
  ) {
    return fromPixel(start, { width, height });
  }
  constexpr static Rectangle fromPixel(
    const Pixel start,
    Size size
  ) {
    return {
      .start = start,
      .end = {
        .left = start.left + size.width - 1,
        .top = start.top + size.height - 1,
      },
    };
  }
  static Rectangle fromWorldRectangle(
    const Coordinates::Rectangle& coordinateRectangle
  );

  inline bool operator==(const Rectangle& rhs) const noexcept {
    return start == rhs.start && end == rhs.end;
  }

  constexpr Size size(
  ) const {
    return {
      .width = width(),
      .height = height(),
    };
  }

  constexpr int width(
  ) const {
    return end.left - start.left + 1;
  }
  constexpr int height(
  ) const {
    return end.top - start.top + 1;
  }

  bool contains(
    const Pixel pixel
  ) const;
  bool contains(
    const Rectangle& rectangle
  ) const;

  struct Space {
    unsigned int left = 0;
    unsigned int right = 0;
    unsigned int top = 0;
    unsigned int bottom = 0;
  };

  Rectangle inner(
    const Space& padding
  ) const;
  Rectangle inner(
    int paddingLeft,
    int paddingTop = -1,
    int paddingRight = -1,
    int paddingBottom = -1
  ) const;

  Rectangle outer(
    const Space& margin
  ) const;
  Rectangle outer(
    const int marginLeft,
    int marginTop = -1,
    int marginRight = -1,
    int marginBottom = -1
  ) const;

  Rectangle internal(
    const Size size,
    const HorizontalAlignment horizontalAlignment = HorizontalAlignment::Left,
    const VerticalAlignment verticalAlignment = VerticalAlignment::Top
  ) const;

  Rectangle intersection(
    const Rectangle with
  ) const;

  bool intersects(
    const Rectangle& with
  ) const;
};

struct Scrollbar;


constexpr Size BUTTON_SIZE = {
  .width = 46,
  .height = 38,
};

constexpr Size BUTTON_SIZE_WITH_SHADOW = {
  .width = BUTTON_SIZE.width + 4,
  .height = BUTTON_SIZE.height + 6,
};

// Fixed-size menu and report artwork uses the classic layout.
constexpr auto BOUNDS = Rectangle::fromPixel(
  {
    .left = 0,
    .top = 0,
  },
  {
    .width = VideoLayout::classic.width,
    .height = VideoLayout::classic.height,
  }
);

inline Rectangle bufferBounds(VgaBuf& buffer) {
  return Rectangle::fromPixel({ 0, 0 }, buffer.buf_width(), buffer.buf_height());
}

inline Rectangle worldViewport() {
  return Rectangle::fromPixel(
    { 0, VideoLayout::headerHeight },
    VideoLayout::game.width - VideoLayout::sidebarWidth,
    VideoLayout::game.height - VideoLayout::headerHeight
  );
}

constexpr auto TEXT_BOX_PADDING = 13;

extern const Size SCROLL_BUTTON_SIZE;

namespace Singleplayer {

namespace GameSetup {

extern const Rectangle POLITY_COUNT_BUTTON;
extern const Rectangle RANDOM_CIVILISATION_BUTTON;

} // namespace Singleplayer::GameSetup

} // namespace Singleplayer

namespace Multiplayer {

namespace GameSetup {

namespace Chat {

extern Font& FONT;

extern const Rectangle AREA;
extern const Rectangle DRAFT_AREA;
extern const Rectangle DRAFT_TEXT_AREA;
extern const Rectangle HISTORY_AREA;
extern const Rectangle HISTORY_TEXT_AREA;
extern const unsigned int HISTORY_TEXT_LINE_SPACING;
extern const Rectangle HISTORY_SCROLLBAR_AREA;

} // namespace Multiplayer::GameSetup::Chat

extern const Rectangle POLITY_COUNT_BUTTON;
extern const Rectangle RANDOM_CIVILISATION_BUTTON;

} // namespace Multiplayer::GameSetup

} // namespace Multiplayer

namespace SelectionListScreen {

namespace Heading {

extern const Rectangle SECTION;
extern const Rectangle TEXT;

} // namespace SelectionListScreen::Heading

namespace ShortHeading {

extern const Rectangle SECTION;
extern const Rectangle TEXT;

} // namespace SelectionListScreen::ShortHeading

namespace Description {

extern const Rectangle SECTION;
extern const Rectangle TEXT_BOX;
extern const Rectangle TEXT;
extern const Rectangle SCROLLBAR;

} // namespace SelectionListScreen::Description

namespace List {

extern const Rectangle SECTION;
extern const Rectangle SLOT_AREA;
extern const Rectangle SLOTS;
extern const Rectangle SCROLLBAR;

} // namespace SelectionListScreen::List

namespace LongList {

extern const Rectangle SECTION;
extern const Rectangle SLOT_AREA;
extern const Rectangle SLOTS;
extern const Rectangle SCROLLBAR;

} // namespace SelectionListScreen::LongList

namespace Buttons {

extern const Rectangle SECTION;
extern const Rectangle BUTTON_ROW;
extern const Rectangle START_BUTTON;
extern const Rectangle BACK_BUTTON;

} // namespace SelectionListScreen::Buttons

} // namespace SelectionListScreen

namespace ScenarioList {

const auto HEADING_AREA = BOUNDS.internal(
  {
    .width = BOUNDS.width(),
    .height = 172,
  }
);

const auto DESCRIPTION_AREA
  = BOUNDS
  .inner(0, HEADING_AREA.height(), 0, 0)
  .internal({ .width = BOUNDS.width(), .height = 148 });

const auto LIST_AREA
  = BOUNDS
  .inner(0, HEADING_AREA.height() + DESCRIPTION_AREA.height(), 0, 0)
  .internal({ .width = BOUNDS.width(), .height = 280 });

} // namespace ScenarioList

namespace TutorialList {

const auto HEADING_AREA = BOUNDS.internal(
  { .width = BOUNDS.width(), .height = 172 }
);

const auto DESCRIPTION_AREA
  = BOUNDS
  .inner(0, HEADING_AREA.height(), 0, 0)
  .internal({ .width = BOUNDS.width(), .height = 104 });

const auto LIST_AREA
  = BOUNDS
  .inner(0, HEADING_AREA.height() + DESCRIPTION_AREA.height(), 0, 0)
  .internal({ .width = BOUNDS.width(), .height = 324 });

} // namespace TutorialList

namespace Report {

// Reports fill the world view. The sizes below come from the classic
// 800x600 layout and are stretched by VideoLayout::reportRow() and
// reportColumn() in the same way as the 7kaa report code (OR_*.cpp).
inline Rectangle area() {
  return worldViewport().inner(6);
}

// 7kaa report text starts 9 pixels into a panel, and its column offsets are
// measured from there.
inline int textLeft() {
  return area().start.left + 9;
}

namespace Villages {

namespace Towns {

// The town list and the population totals below it (OR_TOWN.cpp).
inline Rectangle area() {
  return Report::area().internal(
    {
      .width = Report::area().width(),
      .height = VideoLayout::reportRow(280) + 21,
    }
  );
}

// Where the columns start.  The last one is where the rows end.
inline int nameLeft() {
  return textLeft();
}
inline int villagersLeft() {
  return textLeft() + VideoLayout::reportColumn(125);
}
inline int peasantsLeft() {
  return textLeft() + VideoLayout::reportColumn(202);
}
inline int loyaltyLeft() {
  return textLeft() + VideoLayout::reportColumn(272);
}
inline int goodsLeft() {
  return textLeft() + VideoLayout::reportColumn(333);
}
inline int racesLeft() {
  return textLeft() + VideoLayout::reportColumn(407);
}
inline int rowsRight() {
  return textLeft() + VideoLayout::reportColumn(534);
}

// Number columns end under the "Villagers" and "Peasants" headings, so they
// keep their place relative to those headings.
inline Rectangle villagersColumn() {
  return Rectangle::fromPixel(
    { .left = villagersLeft() + 14, .top = area().start.top },
    { .width = 14, .height = area().height() }
  );
}

inline Rectangle peasantsColumn() {
  return Rectangle::fromPixel(
    { .left = peasantsLeft() + 16, .top = area().start.top },
    { .width = 14, .height = area().height() }
  );
}

inline Rectangle upperTotalArea() {
  return area()
    .inner(0, 0, 0, 20)
    .internal(
      {
        .width = area().width(),
        .height = 19,
      },
      HorizontalAlignment::Centre,
      VerticalAlignment::Bottom
    );
}

inline Rectangle upperTotalTextArea() {
  return upperTotalArea()
    .inner(2, 2, 3, 3)
    .inner(7, 0);
}

inline Rectangle surplusTextArea() {
  return upperTotalTextArea()
    .inner(VideoLayout::reportColumn(360), 0, 0, 0)
    .internal({ .width = 200, .height = 16 });
}

} // namespace Report::Villages::Towns

} // namespace Report::Villages

namespace Trade {

namespace Traders {

// The list of Caravans or ships (OR_TRADE.cpp).  In 800x600 there is no room for
// the names of the stops beside the goods, so each row has two lines.
constexpr auto LINE_HEIGHT = 14;

inline bool rowsHaveTwoLines() {
  return !VideoLayout::fullHDEnabled();
}
inline int rowHeight() {
  return rowsHaveTwoLines() ? LINE_HEIGHT + 16 : 16;
}

// Where the columns start.  The last one is where the rows end.
inline int nameLeft() {
  return textLeft();
}
inline int hitPointsLeft() {
  return textLeft() + VideoLayout::reportColumn(84);
}
inline int stopLeft(const int index) {
  return textLeft() + VideoLayout::reportColumn(150 + 91 * index);
}
inline int goodsLeft() {
  return stopLeft(3);
}
inline int rowsRight() {
  return textLeft() + VideoLayout::reportColumn(534);
}

} // namespace Report::Trade::Traders

} // namespace Report::Trade

namespace Rank {

namespace Scores {

// The score panel below the kingdom list (OR_RANK.cpp).
inline Rectangle area() {
  return Report::area()
    .inner(0, VideoLayout::reportRow(220) + 6, 0, 0)
    .internal(
      {
        .width = Report::area().width(),
        .height = VideoLayout::reportRow(150) + 1,
      }
    );
}

// To the right of the score list, whose text starts 6 pixels into the panel.
inline Rectangle comparisonArea() {
  return area().inner(6 + VideoLayout::reportColumn(366), 0, 0, 0);
}

inline Rectangle comparisonTextArea() {
  return comparisonArea().inner(6);
}

constexpr auto COLUMN_GAP = 8;

inline Rectangle comparisonScoreColumn() {
  return comparisonTextArea().internal(
    { .width = 40, .height = comparisonTextArea().height() }
  );
}

inline Rectangle comparisonScoreDifferenceColumn() {
  return comparisonTextArea()
    .inner(comparisonScoreColumn().width() + COLUMN_GAP, 0, 0, 0)
    .internal({ .width = 56, .height = comparisonTextArea().height() });
}

inline Rectangle comparisonButtonArea() {
  return comparisonTextArea()
    .outer(0, 0, 0, 4)
    .internal(
      { .width = comparisonTextArea().width(), .height = 40 },
      HorizontalAlignment::Centre,
      VerticalAlignment::Bottom
    );
}

} // namespace Report::Rank::Scores

} // namespace Report::Rank

} // namespace Report

namespace MilitaryReport {

namespace UnitList {

// The unit type list below the commander list (OR_MIL.cpp).
inline Rectangle area() {
  return Report::area().inner(0, VideoLayout::reportRow(240) + 6, 0, 0);
}

// A column of the given width centred where the classic layout centred it.
inline Rectangle centredColumn(
  const int classicCentre,
  const int width
) {
  return Rectangle::fromPixel(
    {
      .left = Report::textLeft()
        + VideoLayout::reportColumn(classicCentre)
        - width / 2,
      .top = area().start.top,
    },
    { .width = width, .height = area().height() }
  );
}

namespace UnitCost {

inline Rectangle column() {
  return centredColumn(221, 100);
}
inline Rectangle columnContents() {
  return column().internal(
    { .width = 40, .height = area().height() },
    HorizontalAlignment::Centre
  );
}

} // namespace MilitaryReport::UnitList::UnitCost

namespace TotalCost {

inline Rectangle column() {
  return centredColumn(456, 150);
}
inline Rectangle columnContents() {
  return column().inner(12, 0);
}
inline Rectangle value() {
  return columnContents().internal(
    { .width = 70, .height = area().height() },
    HorizontalAlignment::Left
  );
}
inline Rectangle percentage() {
  return columnContents().internal(
    { .width = 50, .height = area().height() },
    HorizontalAlignment::Right
  );
}

} // namespace MilitaryReport::UnitList::TotalCost

} // namespace MilitaryReport::UnitList

} // namespace MilitaryReport

constexpr Ambition::UserInterface::Size SAVE_SLOT_SIZE = {
  .width = 538,
  .height = 62,
};
constexpr Ambition::UserInterface::Size SAVE_INFORMATION_TEXT_AREA_SIZE = {
  .width = 190,
  .height = 17,
};

inline Rectangle infoPaneContents() {
  return Rectangle::fromPixel({ VideoLayout::sidebarOffset() + 585, 265 }, 205, 325);
}

/**
 * The left of the info pane where 7kaa draws it (INFO_X1), which in Classic
 * mode is one pixel right of infoPaneContents(). The info pane's saved
 * texture (Info::info_background_bitmap) starts here.
 */
int infoPaneLeft(
);

inline Rectangle lowerButtonRow() {
  const auto pane = infoPaneContents();
  return pane.outer(0, 1).internal(
    { pane.width(), BUTTON_SIZE_WITH_SHADOW.height },
    HorizontalAlignment::Left,
    VerticalAlignment::Bottom
  );
}

/**
 * The row for a button at the bottom of the info pane: the lower button row,
 * or near the bottom of the pane where 1080p stretches it down the sidebar.
 */
inline Rectangle bottomButtonRow() {
  const auto row = lowerButtonRow();
  if (!VideoLayout::fullHDEnabled()) {
    return row;
  }

  const auto stretchedPaneBottom = infoPaneContents().end.top
    + VideoLayout::game.height
    - VideoLayout::classic.height;
  return Rectangle::fromPixel(
    {
      row.start.left,
      stretchedPaneBottom - BUTTON_SIZE_WITH_SHADOW.height - 5,
    },
    row.size()
  );
}

inline Rectangle assassinationButton() {
  return lowerButtonRow().internal(
    BUTTON_SIZE_WITH_SHADOW,
    HorizontalAlignment::Left,
    VerticalAlignment::Bottom
  );
}

inline Rectangle cancelButton() {
  return lowerButtonRow().internal(
    BUTTON_SIZE_WITH_SHADOW,
    HorizontalAlignment::Right,
    VerticalAlignment::Bottom
  );
}

inline Rectangle rallyPointButton() {
  const auto origin = infoPaneContents().start;
  return Rectangle::fromPixel({ origin.left + 29, origin.top }, 24, 20);
}

namespace TitleScreen {

extern const Rectangle FEEDBACK_LINK;
extern const Rectangle FEEDBACK_LINK_CLICK_AREA;

} // namespace TitleScreen

extern const Rectangle LOCALE_BUTTON;
extern const Rectangle LOCALE_BUTTON_CLICK_AREA;

const auto DISCORD_BUTTON = BOUNDS
  .inner(4)
  .internal(
    { .width = 132, .height = 20 },
    HorizontalAlignment::Left,
    VerticalAlignment::Bottom
  );
const auto DISCORD_BUTTON_CLICK_AREA = DISCORD_BUTTON.outer(4, 2, 4, 4);


Size bitmapSize(
  const char* bitmap
);

Scrollbar& createScrollbar(
  const Rectangle& scrollbarArea,
  const Rectangle& detectionArea,
  const int windowSize,
  const int itemCount
);

void destroyScrollbar(
  Scrollbar& scrollbar
);

bool detectMouseClick(
  const Rectangle area
);

bool detectScrollbar(
  Scrollbar& scrollbar
);

void displayScrollbar(
  Scrollbar& scrollbar
);

void draw7kaaScrollbar(
  SlideVBar *scrollbar,
  const int _UNUSED
);

bool drawInformationPanel(
  const Rectangle& bounds,
  const Rectangle& buildingArea,
  const std::vector<std::string>& lines,
  const HorizontalAlignment alignment = HorizontalAlignment::Centre,
  Font& font = font_san,
  const int lineSpacing = 2
);

void drawRectangle(
  const Rectangle& rectangle,
  const int colourIndex = V_BLACK
);

void drawPanel(
  const Rectangle rectangle
);

std::string keyString(
  const unsigned int keyCode
);

Pixel fromWorldPoint(
  Ambition::Coordinates::Point worldPoint,
  Ambition::Coordinates::Rectangle viewport = Ambition::Coordinates::viewport()
);

enum ScrollButtonDirection { Up, Down };
void initScrollButton(
  Button3D& scrollButton,
  const UserInterface::Rectangle& scrollButtonLocation,
  const ScrollButtonDirection direction
);

int lineCount(
  Font& font,
  std::string_view text,
  const Rectangle area,
  const int lineSpacing = 2
);

unsigned int linesOfTextWithin(
  const Font& font,
  const Rectangle& area,
  const int lineSpacing = 2
);

bool mouseCursorInArea(
  const Rectangle area
);

void moveScrollbar(
  Scrollbar& scrollbar,
  const Rectangle& scrollbarArea,
  const Rectangle& detectionArea,
  const int windowSize,
  const int itemCount
);

HorizontalAlignment oppositeAlignment(
  const HorizontalAlignment alignment
);

void printFieldText(
  GetA& _7kaaField,
  Font& font,
  const Rectangle& area,
  const HorizontalAlignment textAlignment = HorizontalAlignment::Left
);

void printParagraph(
  Font& font,
  const std::string text,
  const Rectangle area,
  const int lineSpacing = 2,
  const Clear clear = Clear::None,
  const HorizontalAlignment horizontalAlignment = HorizontalAlignment::Left,
  const VerticalAlignment verticalAlignment = VerticalAlignment::Top,
  const int linesToSkip = 0
);

void printText(
  Font& font,
  const std::string text,
  const Rectangle area,
  const Clear clear = Clear::None,
  const HorizontalAlignment horizontalAlignment = HorizontalAlignment::Left,
  const VerticalAlignment verticalAlignment = VerticalAlignment::Top,
  const Rectangle& bounds = bufferBounds(*vga.active_buf),
  char* const destination = vga.active_buf->buf_ptr(),
  const int destinationPitch = vga.active_buf->buf_pitch()
);

void resetState(
);

int scrollbarPosition(
  const Scrollbar& scrollbar
);

void updateScrollbar(
  Scrollbar& scrollbar,
  const int itemCount
);

} // namespace Ambition::UserInterface
