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
 * Implementation file for Ambition::UserInterface.
 */

#include "Ambition_user_interface.hh"

#include <ranges>

#define _AMBITION_IMPLEMENTATION
#include "pragma_silence_7kaa_warnings.hh"
#include "COLCODE.h"
#include "KEY.h"
#include "OBUTT3D.h"
#include "OGETA.h"
#include "OIMGRES.h"
#include "OMOUSE.h"
#include "ONATIONA.h"
#include "OSLIDCUS.h"
#include "OSYS.h"
#include "OVGA.h"
#include "OWORLD.h"
#include "vga_util.h"
#pragma GCC diagnostic pop

#include "Ambition_config.hh"
#include "Ambition_coordinates.hh"
#include "Ambition_input.hh"
#include "Ambition_tooltip.hh"
#include "Ambition_vga.hh"


namespace Ambition::UserInterface {

constexpr auto PIXELS_PER_DISTANCE = 32.0 / Coordinates::SCALING_FACTOR;


struct Scrollbar {
  Rectangle detectionArea;
  SlideVBar _7kaaScrollObject;
  Button3D scrollUpButton;
  Button3D scrollDownButton;
};

struct Section {
  std::string text;
  char* bitmap;
};


int rankReportComparison7kaaNationRecordNumber = 0;

BuildingMenu buildingMenu = BuildingMenu::_7kaa;
int reportType = -1;
short selected7kaaFirmOrTownRecordNumber = 0;


const Size RANDOM_CIVILISATION_BUTTON_SIZE = { 35, 32 };
const Size POLITY_COUNT_BUTTON_SIZE = { 36, 32 };

namespace Singleplayer {

namespace GameSetup {

const Rectangle POLITY_COUNT_BUTTON = Rectangle::fromPixel(
  { 559, 287 },
  POLITY_COUNT_BUTTON_SIZE
);
const Rectangle RANDOM_CIVILISATION_BUTTON = Rectangle::fromPixel(
  { 629, 219 },
  RANDOM_CIVILISATION_BUTTON_SIZE
);

} // namespace Singleplayer::GameSetup

} // namespace Singleplayer

namespace Multiplayer {

namespace GameSetup {

namespace Chat {

constexpr auto PADDING = 9;
constexpr auto SCROLL_MARGIN = 4;
constexpr auto DRAFT_AREA_HEIGHT = 18;

Font& FONT = font_san;

const Rectangle AREA = Rectangle::fromPixel({ 90, 107 }, { 620, 105 });
const Rectangle DRAFT_AREA
  = AREA
  .inner(PADDING)
  .internal({ .height = DRAFT_AREA_HEIGHT });
const Rectangle DRAFT_TEXT_AREA = DRAFT_AREA.inner({ .left = 65 });
const Rectangle HISTORY_AREA
  = AREA
  .inner(PADDING)
  .inner({ .top = static_cast<unsigned int>(DRAFT_AREA.height()) });
const Rectangle HISTORY_TEXT_AREA = HISTORY_AREA.inner(
  { .right = static_cast<unsigned int>(SCROLL_BUTTON_SIZE.width + SCROLL_MARGIN) }
);
const unsigned int HISTORY_TEXT_LINE_SPACING = 2;
const Rectangle HISTORY_SCROLLBAR_AREA = HISTORY_AREA.internal(
  { .width = SCROLL_BUTTON_SIZE.width },
  Ambition::UserInterface::HorizontalAlignment::Right
);

} // namespace Multiplayer::GameSetup::Chat

const Rectangle POLITY_COUNT_BUTTON = Rectangle::fromPixel(
  { 557, 364 },
  POLITY_COUNT_BUTTON_SIZE
);
const Rectangle RANDOM_CIVILISATION_BUTTON = Rectangle::fromPixel(
  { 627, 298 },
  RANDOM_CIVILISATION_BUTTON_SIZE
);

} // namespace Multiplayer::GameSetup

} // namespace Multiplayer

namespace TitleScreen {

const Rectangle FEEDBACK_LINK = BOUNDS
  .inner(
    { bottom: static_cast<unsigned int>(DISCORD_BUTTON_CLICK_AREA.height()) }
  ).inner({ left: 12, bottom: 2 })
  .internal(
    { .width = 160, .height = 20 },
    HorizontalAlignment::Left,
    VerticalAlignment::Bottom
  );
const Rectangle FEEDBACK_LINK_CLICK_AREA = FEEDBACK_LINK.outer(
  { left: 4, right: 4, top: 4, bottom: 2 }
);

} // namespace TitleScreen

constexpr UserInterface::Size LOCALE_BUTTON_SIZE = {
  .width = 34,
  .height = 40,
};
const Rectangle LOCALE_BUTTON
  = UserInterface::BOUNDS
  .inner(10)
  .internal(LOCALE_BUTTON_SIZE);
constexpr auto ICON_CLICK_OUTSIDE_CLEARANCE = 4;
const Rectangle LOCALE_BUTTON_CLICK_AREA = LOCALE_BUTTON.outer(
  ICON_CLICK_OUTSIDE_CLEARANCE
);

constexpr auto BORDER_WIDTH = 1;

const Size SCROLL_BUTTON_SIZE = { .width = 14, .height = 17 };

namespace SelectionListScreen {

namespace Heading {

const Rectangle SECTION = BOUNDS.internal({ .height = 172 });

const Rectangle TEXT
  = SECTION
  .inner({ left: 90, right: 90, top: 32, bottom: 84 })
  .inner(TEXT_BOX_PADDING);

} // namespace SelectionListScreen::Heading

namespace ShortHeading {

const Rectangle SECTION = BOUNDS.internal({ .height = 101 });

const Rectangle TEXT
  = SECTION
  .inner({ left: 90, right: 90, top: 32, bottom: 13 })
  .inner(TEXT_BOX_PADDING);

} // namespace SelectionListScreen::ShortHeading

namespace Description {

extern const Rectangle SECTION
  = BOUNDS
  .inner({ top: static_cast<unsigned int>(Heading::SECTION.height()) })
  .internal({ .height = 148 });

const Rectangle TEXT_BOX
  = SECTION.inner({ left: 30, right: 29, top: 15, bottom: 13 });
const Rectangle TEXT
  = TEXT_BOX
  .inner(
    { right: static_cast<unsigned int>(SCROLL_BUTTON_SIZE.width + BORDER_WIDTH) }
  ).inner(TEXT_BOX_PADDING);

const Rectangle SCROLLBAR = TEXT_BOX.internal(
  { .width = SCROLL_BUTTON_SIZE.width },
  HorizontalAlignment::Right
);

} // namespace SelectionListScreen::Description

namespace List {

extern const Rectangle SECTION
  = BOUNDS
  .inner(
    {
      top: static_cast<unsigned int>(
        Heading::SECTION.height() + Description::SECTION.height()
      )
    }
  ).internal({ .height = 280 });

const Rectangle SLOT_AREA
  = SECTION.inner({ left: 30, right: 29, top: 15, bottom: 89 });
const Rectangle SLOTS = SLOT_AREA.inner(
  { right: static_cast<unsigned int>(SCROLL_BUTTON_SIZE.width + BORDER_WIDTH) }
);

const Rectangle SCROLLBAR = SLOT_AREA.internal(
  { .width = SCROLL_BUTTON_SIZE.width },
  HorizontalAlignment::Right
);

} // namespace SelectionListScreen::List

namespace LongList {

const Rectangle SECTION
  = BOUNDS.inner({ top: static_cast<unsigned int>(ShortHeading::SECTION.height()) });

const Rectangle SLOT_AREA
  = SECTION.inner({ left: 30, right: 29, top: 15, bottom: 89 });
const Rectangle SLOTS = SLOT_AREA.inner(
  { right: static_cast<unsigned int>(SCROLL_BUTTON_SIZE.width + BORDER_WIDTH) }
);

const Rectangle SCROLLBAR = SLOT_AREA.internal(
  { .width = SCROLL_BUTTON_SIZE.width },
  HorizontalAlignment::Right
);

} // namespace SelectionListScreen::LongList

namespace Buttons {

const Rectangle SECTION = BOUNDS.internal(
  { height: 85 },
  HorizontalAlignment::Centre,
  VerticalAlignment::Bottom
);

const Size BUTTON_SIZE = { .width = 166, .height = 46 };

const Rectangle BUTTON_ROW = SECTION.inner({ bottom: 25 });
const Rectangle START_BUTTON
  = BUTTON_ROW
  .inner({ left: 170 })
  .internal(BUTTON_SIZE, HorizontalAlignment::Left, VerticalAlignment::Bottom);
const Rectangle BACK_BUTTON
  = BUTTON_ROW
  .inner({ right: 170 })
  .internal(BUTTON_SIZE, HorizontalAlignment::Right, VerticalAlignment::Bottom);

} // namespace SelectionListScreen::Buttons

} // namespace SelectionListScreen


char _7kaaJustification(
  const HorizontalAlignment horizontalAlignment
);

std::vector<Section> processCodes(
  const std::string text
);


Rectangle Rectangle::fromWorldRectangle(
  const Coordinates::Rectangle& coordinateRectangle
) {
  return fromPixel(
    fromWorldPoint(coordinateRectangle.topLeft()),
    {
      .width = static_cast<int>(
        coordinateRectangle.width() * PIXELS_PER_DISTANCE
      ),
      .height = static_cast<int>(
        coordinateRectangle.height() * PIXELS_PER_DISTANCE
      ),
    }
  );
}


bool Rectangle::contains(
  const Pixel pixel
) const {
  return (
    pixel.left >= start.left && pixel.left <= end.left
    && pixel.top >= start.top && pixel.top <= end.top
  );
}
bool Rectangle::contains(
  const Rectangle& rectangle
) const {
  return intersection(rectangle) == rectangle;
}

Rectangle Rectangle::inner(
  const Space& padding
) const {
  return inner(padding.left, padding.top, padding.right, padding.bottom);
}
Rectangle Rectangle::inner(
  int paddingLeft,
  int paddingTop,
  int paddingRight,
  int paddingBottom
) const {
  if (paddingTop < 0) {
    paddingTop = paddingLeft;
  }
  if (paddingRight < 0) {
    paddingRight = paddingLeft;
  }
  if (paddingBottom < 0) {
    paddingBottom = paddingTop;
  }

  if (paddingLeft + paddingRight >= width()) {
    paddingLeft = std::min(paddingLeft, (width() - 1) / 2);
    paddingRight = std::min(paddingRight, (width() - 1) / 2);
  }
  if (paddingTop + paddingBottom >= height()) {
    paddingTop = std::min(paddingTop, (height() - 1) / 2);
    paddingBottom = std::min(paddingBottom, (height() - 1) / 2);
  }

  return {
    .start = {
      .left = start.left + paddingLeft,
      .top = start.top + paddingTop,
    },
    .end = {
      .left = end.left - paddingRight,
      .top = end.top - paddingBottom,
    },
  };
}

Rectangle Rectangle::outer(
  const Space& margin
) const {
  return outer(margin.left, margin.top, margin.right, margin.bottom);
}
Rectangle Rectangle::outer(
  const int marginLeft,
  int marginTop,
  int marginRight,
  int marginBottom
) const {
  if (marginTop < 0) {
    marginTop = marginLeft;
  }
  if (marginRight < 0) {
    marginRight = marginLeft;
  }
  if (marginBottom < 0) {
    marginBottom = marginTop;
  }

  return {
    .start = {
      .left = start.left - marginLeft,
      .top = start.top - marginTop,
    },
    .end = {
      .left = end.left + marginRight,
      .top = end.top + marginBottom,
    },
  };
}

Rectangle Rectangle::internal(
  const Size size,
  const HorizontalAlignment horizontalAlignment,
  const VerticalAlignment verticalAlignment
) const {
  const auto horizontalSpace = size.width == 0 ? 0 : width() - size.width;
  const auto verticalSpace = size.height == 0 ? 0 : height() - size.height;

  int paddingLeft {};
  int paddingTop {};
  int paddingRight {};
  int paddingBottom {};

  if (horizontalAlignment == HorizontalAlignment::Left) {
    paddingLeft = 0;
    paddingRight = horizontalSpace;
  } else if (horizontalAlignment == HorizontalAlignment::Centre) {
    paddingLeft = horizontalSpace / 2;
    paddingRight = horizontalSpace / 2;
  } else if (horizontalAlignment == HorizontalAlignment::Right) {
    paddingLeft = horizontalSpace;
    paddingRight = 0;
  }

  if (verticalAlignment == VerticalAlignment::Top) {
    paddingTop = 0;
    paddingBottom = verticalSpace;
  } else if (verticalAlignment == VerticalAlignment::Centre) {
    paddingTop = verticalSpace / 2;
    paddingBottom = verticalSpace / 2;
  } else if (verticalAlignment == VerticalAlignment::Bottom) {
    paddingTop = verticalSpace;
    paddingBottom = 0;
  }

  return inner(paddingLeft, paddingTop, paddingRight, paddingBottom);
}

Rectangle Rectangle::intersection(
  const Rectangle with
) const {
  return {
    .start = {
      .left = std::max(start.left, with.start.left),
      .top = std::max(start.top, with.start.top),
    },
    .end = {
      .left = std::min(end.left, with.end.left),
      .top = std::min(end.top, with.end.top),
    },
  };
}

bool Rectangle::intersects(
  const Rectangle& with
) const {
  return (
    (((start.left >= with.start.left && start.left <= with.end.left)
       || (end.left >= with.start.left && end.left <= with.end.left))
      && ((start.top >= with.start.top && start.top <= with.end.top)
        || (end.top >= with.start.top && end.top <= with.end.top)))
    || (((with.start.left >= start.left && with.start.left <= end.left)
        || (with.end.left >= start.left && with.end.left <= end.left))
      && ((with.start.top >= start.top && with.start.top <= end.top)
        || (with.end.top >= start.top && with.end.top <= end.top)))
  );
}


Size bitmapSize(
  const char* bitmap
) {
  const auto bitmapHeader = reinterpret_cast<const unsigned char*>(bitmap);
  return {
    .width = bitmapHeader[0] + (bitmapHeader[1] << 8),
    .height = bitmapHeader[2] + (bitmapHeader[3] << 8),
  };
}

Scrollbar& createScrollbar(
  const Rectangle& scrollbarArea,
  const Rectangle& detectionArea,
  const int windowSize,
  const int itemCount
) {
  auto scrollbar = new Scrollbar{detectionArea};

  moveScrollbar(
    *scrollbar,
    scrollbarArea,
    detectionArea,
    windowSize,
    itemCount
  );

  return *scrollbar;
}

void destroyScrollbar(
  Scrollbar& scrollbar
) {
  delete &scrollbar;
}

bool detectMouseClick(
  const Rectangle area
) {
  return mouse.single_click(
    area.start.left,
    area.start.top,
    area.end.left,
    area.end.top
  );
}

bool detectScrollbar(
  Scrollbar& scrollbar
) {
  bool refreshFlag = false;
  const auto scroll = [
    &scrollbar,
    &refreshFlag
  ] (
    const int amount
  ) {
    scrollbar._7kaaScrollObject.set_view_recno(
      scrollbar._7kaaScrollObject.view_recno + amount
    );
    refreshFlag = true;
  };

  Input::detectScroll(
    true,
    scrollbar.detectionArea,
    Input::VERTICAL_ACTIVATIONS,
    {
      {
        Input::ScrollOrientation::Vertical,
        scroll
      }
    },
    [&scrollbar]() { return scrollbar._7kaaScrollObject.view_size - 1; }
  );

  if (scrollbar._7kaaScrollObject.detect() == 1) {
    refreshFlag = true;
  } else if (scrollbar.scrollUpButton.detect()) {
    refreshFlag = true;
    scroll(-1);
  } else if (scrollbar.scrollDownButton.detect()) {
    refreshFlag = true;
    scroll(1);
  }

  return refreshFlag;
}

void displayScrollbar(
  Scrollbar& scrollbar
) {
  const auto troughArea
    = Rectangle{
    .start = {
      scrollbar._7kaaScrollObject.scrn_x1,
      scrollbar._7kaaScrollObject.scrn_y1,
    },
    .end = {
      scrollbar._7kaaScrollObject.scrn_x2,
      scrollbar._7kaaScrollObject.scrn_y2,
    },
  }.inner({ .left = 2, .right = 2 });

  IMGbar(
    vga_back.buf_ptr(),
    vga_back.buf_pitch(),
    troughArea.start.left,
    troughArea.start.top,
    troughArea.end.left,
    troughArea.end.top,
    V_BLACK
  );

  scrollbar._7kaaScrollObject.paint();
  scrollbar.scrollUpButton.paint();
  scrollbar.scrollDownButton.paint();
}

void draw7kaaScrollbar(
  SlideVBar *scrollbar,
  const int _UNUSED
) {
  const Rectangle troughArea = {
    { scrollbar->scrn_x1, scrollbar->scrn_y1 },
    { scrollbar->scrn_x2, scrollbar->scrn_y2 },
  };
  copyBackBufferToFront(troughArea);

  const auto thumbArea = Rectangle {
    { scrollbar->scrn_x1, scrollbar->rect_top() },
    { scrollbar->scrn_x2, scrollbar->rect_bottom() }
  };
  drawRectangle(thumbArea, VGA_YELLOW + 1);

  if (thumbArea.height() > 7) {
    constexpr auto BORDER_THICKNESS = 2;
    constexpr auto DO_NOT_FILL = 0;
    /* ::VgaBuf::d3_panel_up() and ::VgaUtil::d3_panel_up() actually do
     * different things, so drawPanel() can't be used here. */
    vga_front.d3_panel_up(
      thumbArea.start.left,
      thumbArea.start.top,
      thumbArea.end.left,
      thumbArea.end.top,
      BORDER_THICKNESS,
      DO_NOT_FILL
    );
  }
}

bool drawInformationPanel(
  const Rectangle& bounds,
  const Rectangle& panelArea,
  const std::vector<std::string>& lines,
  const HorizontalAlignment alignment,
  Font& font,
  const int lineSpacing
) {
  if (!bounds.intersects(panelArea)) {
    return false;
  }

  const auto totalTextHeight
    = lines.size() * font.font_height
    + (lines.size() - 1) * lineSpacing;

  const auto textArea = panelArea.internal(
    { .width = panelArea.width(), .height = static_cast<int>(totalTextHeight) },
    HorizontalAlignment::Centre,
    VerticalAlignment::Centre
  );

  /* The panel interferes with the panels drawn by the reports. */
  if (sys.view_mode == MODE_NORMAL) {
    drawPanel(bounds.intersection(panelArea));
  }

  const auto restoreVgaFront = !vga.use_back_buf;
  vga.use_back();

  for (const auto i : std::views::iota(0U, lines.size())) {
    const auto lineArea = textArea.inner(
      0,
      i * (font.font_height + lineSpacing),
      0,
      0
    );

    printText(
      font,
      lines[i],
      lineArea,
      Clear::None,
      alignment,
      VerticalAlignment::Top,
      bounds
    );
  }

  if (restoreVgaFront) {
    vga.use_front();
  }

  return true;
}

void drawRectangle(
  const Rectangle& rectangle,
  const int colourIndex
) {
  vga.active_buf->bar(
    rectangle.start.left,
    rectangle.start.top,
    rectangle.end.left,
    rectangle.end.top,
    colourIndex
  );
}

void drawPanel(
  const Rectangle rectangle
) {
  vga_util.d3_panel_up(
    rectangle.start.left,
    rectangle.start.top,
    rectangle.end.left,
    rectangle.end.top
  );
}

std::string keyString(
  const unsigned int keyCode
) {
  if (keyCode >= 'a' && keyCode <= 'z') {
    // Use upper-case versions of letters.
    return { static_cast<char>(keyCode - 'a' + 'A') };
  }
  if (keyCode >= '!' && keyCode <= '~') { // Standard printable range.
    return { static_cast<char>(keyCode) };
  }

  if (keyCode == ' ') {
    return "Space";
  }
  if (keyCode == KEY_ESC) {
    return "Esc";
  }
  if (keyCode == KEY_RETURN) {
    return "Enter";
  }

  return "UNKNOWN";
}

Pixel fromWorldPoint(
  Ambition::Coordinates::Point worldPoint,
  Ambition::Coordinates::Rectangle viewport
) {
  const auto relative = (worldPoint - viewport.topLeft()) * PIXELS_PER_DISTANCE;

  return {
    .left = static_cast<int>(worldViewport().start.left + relative.x),
    .top = static_cast<int>(worldViewport().start.top - relative.y),
  };
}

void initScrollButton(
  Button3D& scrollButton,
  const UserInterface::Rectangle& scrollButtonLocation,
  const ScrollButtonDirection direction
) {
  constexpr auto UP_BUTTON_NORMAL_CODE = "SV-UP-U";
  constexpr auto UP_BUTTON_PUSHED_CODE = "SV-UP-D";
  constexpr auto DOWN_BUTTON_NORMAL_CODE = "SV-DW-U";
  constexpr auto DOWN_BUTTON_PUSHED_CODE = "SV-DW-D";

  constexpr auto ELASTIC = 1;
  constexpr auto IS_NOT_PUSHED = 0;

  scrollButton.create(
    scrollButtonLocation.start.left,
    scrollButtonLocation.start.top,
    direction == Up ? UP_BUTTON_NORMAL_CODE : DOWN_BUTTON_NORMAL_CODE,
    direction == Up ? UP_BUTTON_PUSHED_CODE : DOWN_BUTTON_PUSHED_CODE,
    ELASTIC,
    IS_NOT_PUSHED
  );
}

int infoPaneLeft(
) {
  // Mirrors INFO_X1 in OINFO.h.
  return infoPaneContents().start.left
    + (Ambition::config.enhancementsAvailable() ? 0 : 1);
}

int lineCount(
  Font& font,
  std::string_view text,
  const Rectangle area,
  const int lineSpacing
) {
  int totalLines;
  int _unused;

  font.count_line(
    area.start.left,
    area.start.top,
    area.end.left,
    area.end.top,
    text.data(),
    lineSpacing,
    _unused,
    totalLines
  );

  assume(totalLines >= 0);
  return totalLines;
}

unsigned int linesOfTextWithin(
  const Font& font,
  const Rectangle& area,
  const int lineSpacing
) {
  assume(lineSpacing >= 0);

  return (
    (area.height() + lineSpacing)
    / (font.font_height + lineSpacing)
  );
}

bool mouseCursorInArea(
  const Rectangle area
) {
  return mouse.in_area(
    area.start.left,
    area.start.top,
    area.end.left,
    area.end.top
  );
}

void moveScrollbar(
  Scrollbar& scrollbar,
  const Rectangle& scrollbarArea,
  const Rectangle& detectionArea,
  const int windowSize,
  const int itemCount
) {
  scrollbar.detectionArea = detectionArea;

  const auto scrollUpButtonLocation = scrollbarArea.internal(
    SCROLL_BUTTON_SIZE,
    HorizontalAlignment::Centre,
    VerticalAlignment::Top
  );
  const auto scrollDownButtonLocation = scrollbarArea.internal(
    SCROLL_BUTTON_SIZE,
    HorizontalAlignment::Centre,
    VerticalAlignment::Bottom
  );

  initScrollButton(
    scrollbar.scrollUpButton,
    scrollUpButtonLocation,
    ScrollButtonDirection::Up
  );
  initScrollButton(
    scrollbar.scrollDownButton,
    scrollDownButtonLocation,
    ScrollButtonDirection::Down
  );

  const auto troughLocation = scrollbarArea.inner(
    {
      .top = static_cast<unsigned int>(SCROLL_BUTTON_SIZE.height),
      .bottom = static_cast<unsigned int>(SCROLL_BUTTON_SIZE.height),
    }
  );

  scrollbar._7kaaScrollObject.init_scroll(
    troughLocation.start.left,
    troughLocation.start.top,
    troughLocation.end.left,
    troughLocation.end.top,
    windowSize,
    draw7kaaScrollbar
  );
  const auto maximum = std::max(0, itemCount - 1);
  scrollbar._7kaaScrollObject.set(
    0,
    maximum,
    scrollbar._7kaaScrollObject.view_recno
      == scrollbar._7kaaScrollObject.max_view_recno()
      ? std::clamp(
        maximum - windowSize + scrollbar._7kaaScrollObject.scroll_type,
        0,
        maximum
      ) : scrollbar._7kaaScrollObject.view_recno
  );

  updateScrollbar(scrollbar, itemCount);
}

HorizontalAlignment oppositeAlignment(
  const HorizontalAlignment alignment
) {
  switch (alignment) {
  case HorizontalAlignment::Centre:
    return HorizontalAlignment::Centre;
  case HorizontalAlignment::Left:
    return HorizontalAlignment::Right;
  case HorizontalAlignment::Right:
    return HorizontalAlignment::Left;
  }

  assume(
    false,
    std::format("Invalid alignment: {}", static_cast<int>(alignment))
  );
}

void printFieldText(
  GetA& _7kaaField,
  Font& font,
  const Rectangle& area,
  const HorizontalAlignment textAlignment
) {
  const auto entireTextArea = Rectangle::fromPixel(
    { 0, 0 },
    {
      .width = font.text_width(_7kaaField.disp_field) + 1,
      .height = font.max_font_height,
    }
  );
  constexpr auto BITMAP_HEADER_SIZE = 4;
  assume(
    (BITMAP_HEADER_SIZE
      + entireTextArea.width() * entireTextArea.height())
    <= COMMON_DATA_BUF_SIZE
  );

  const auto drawBuffer = Vga::prepareBitmapBuffer(
    sys.common_data_buf,
    entireTextArea.size()
  );

  printText(
    font,
    _7kaaField.disp_field,
    entireTextArea,
    Clear::None,
    textAlignment,
    VerticalAlignment::Top,
    entireTextArea,
    drawBuffer,
    entireTextArea.width()
  );

  /* Underline for the selected area. */
  const Rectangle underlineArea = {
    {
      .left = font.text_width(_7kaaField.disp_field, _7kaaField.mark_begin()),
      .top = font.font_height - 1,
    },
    {
      .left = font.text_width(_7kaaField.disp_field, _7kaaField.mark_end()),
      .top = font.font_height - 1,
    },
  };
  IMGbar(
    drawBuffer,
    entireTextArea.width(),
    underlineArea.start.left,
    underlineArea.start.top,
    underlineArea.end.left,
    underlineArea.end.top,
    V_BLACK
  );

  /* Vertical bar for the cursor. */
  const auto cursorArea = Rectangle::fromPixel(
    {
      .left = font.text_width(_7kaaField.disp_field, _7kaaField.cursor_pos),
      .top = 0
    },
    {
      .width = 1,
      .height = font.font_height
    }
  );
  IMGbar(
    drawBuffer,
    entireTextArea.width(),
    cursorArea.start.left,
    cursorArea.start.top,
    cursorArea.end.left,
    cursorArea.end.top,
    V_BLACK
  );

  if (!::Vga::use_back_buf) {
    mouse.hide_area(
      area.start.left,
      area.start.top,
      area.end.left,
      area.end.top
    );

    copyBackBufferToFront(area);
  }

  auto window = entireTextArea.internal(
    {
      .width = std::min(area.width(), entireTextArea.width()),
      .height = area.height()
    },
    oppositeAlignment(textAlignment),
    VerticalAlignment::Top
  );
  auto& previousWindowLeft = _7kaaField.x_limit;
  if (window.start.left > previousWindowLeft) {
    const auto distance = window.start.left - previousWindowLeft;
    window.start.left -= distance;
    window.end.left -= distance;
  }
  if (window.start.left > cursorArea.start.left) {
    previousWindowLeft = cursorArea.start.left;
    const auto distance = window.start.left - cursorArea.start.left;
    window.start.left -= distance;
    window.end.left -= distance;
  }
  if (window.end.left < cursorArea.start.left) {
    const auto distance = cursorArea.start.left - window.end.left;
    window.start.left += distance;
    window.end.left += distance;
  }
  previousWindowLeft = window.start.left;

  const auto sourceBufferStart
    = sys.common_data_buf
    + window.start.top * entireTextArea.width()
    + window.start.left;
  memcpy(sourceBufferStart, sys.common_data_buf, BITMAP_HEADER_SIZE);

  vga.active_buf->put_bitmap_area_trans(
    area.start.left,
    area.start.top,
    sourceBufferStart,
    0,
    0,
    window.width() - 1,
    window.height() - 1
  );

  if (!::Vga::use_back_buf) {
    mouse.show_area();
  }
}

void printParagraph(
  Font& font,
  const std::string text,
  const Rectangle area,
  const int lineSpacing,
  const Clear clear,
  const HorizontalAlignment horizontalAlignment,
  const VerticalAlignment verticalAlignment,
  const int linesToSkip
) {
  assume(linesToSkip >= 0);

  const auto justification = _7kaaJustification(horizontalAlignment);

  font.put_paragraph(
    area.start.left,
    area.start.top,
    area.end.left,
    area.end.top,
    text.c_str(),
    lineSpacing,
    linesToSkip + 1,
    0,
    justification
  );
  const auto textHeight
    = font.next_text_y - font.font_height - lineSpacing - area.start.top;

  const auto textArea = area.internal(
    {
      .width = area.width(),
      .height = textHeight + 1,
    },
    horizontalAlignment,
    verticalAlignment
  );

  if (clear != Clear::None) {
    const auto clearArea = clear == Clear::EntireArea ? area : textArea;
    vga_util.blt_buf(
      clearArea.start.left,
      clearArea.start.top,
      clearArea.end.left,
      clearArea.end.top,
      0
    );
  }

  font.put_paragraph(
    textArea.start.left,
    textArea.start.top,
    textArea.end.left,
    textArea.end.top,
    text.c_str(),
    lineSpacing,
    linesToSkip + 1,
    1,
    justification
  );
}

void printText(
  Font& font,
  const std::string text,
  const UserInterface::Rectangle area,
  const Clear clear,
  const HorizontalAlignment horizontalAlignment,
  const VerticalAlignment verticalAlignment,
  const Rectangle& bounds,
  char* const destination,
  const int destinationPitch
) {
  const auto sections = processCodes(text);

  constexpr auto BITMAP_MARGIN_LEFT = 1;
  constexpr auto BITMAP_MARGIN_RIGHT = 2;
  constexpr auto TOTAL_BITMAP_MARGIN = BITMAP_MARGIN_LEFT + BITMAP_MARGIN_RIGHT;

  int textWidth = 0;
  int textHeight = 0;
  for (const auto& section : sections) {
    if (section.bitmap) {
      const auto iconSize = bitmapSize(section.bitmap);
      textWidth += iconSize.width + TOTAL_BITMAP_MARGIN;
      textHeight = std::max(textHeight, iconSize.height);
    } else {
      textWidth += font.text_width(section.text.c_str());
      textHeight = std::max(textHeight, font.text_height());
    }
  }

  const auto textArea = area.internal(
    {
      .width = textWidth + 1,
      .height = textHeight + 1,
    },
    horizontalAlignment,
    verticalAlignment
  );

  if (clear != Clear::None) {
    const auto clearArea
      = (clear == Clear::EntireArea ? area : textArea)
      .intersection(bounds);
    vga_util.blt_buf(
      clearArea.start.left,
      clearArea.start.top,
      clearArea.end.left,
      clearArea.end.top,
      0
    );
  }

  const auto drawArea = textArea.outer(
    0,
    0,
    0,
    font.max_font_height - font.font_height
  );
  const auto withinBounds = bounds.contains(drawArea);
  const auto drawBuffer
    = withinBounds
    ? (destination + destinationPitch * drawArea.start.top + drawArea.start.left)
    : Vga::prepareBitmapBuffer(sys.common_data_buf, drawArea.size());
  const auto bufferPitch
    = withinBounds ? destinationPitch : drawArea.width();

  auto printArea = Rectangle::fromPixel(
    { .left = 0, .top = 0 },
    drawArea.size()
  );

  const auto inside = bounds.intersection(drawArea);
  if (!::Vga::use_back_buf) {
    mouse.hide_area(
      inside.start.left,
      inside.start.top,
      inside.end.left,
      inside.end.top
    );
  }

  for (const auto& section : sections) {
    if (section.bitmap) {
      const auto iconArea
        = printArea
        .inner(BITMAP_MARGIN_LEFT, 0, 0, font.max_font_height - font.font_height)
        .internal(
          bitmapSize(section.bitmap),
          HorizontalAlignment::Left,
          VerticalAlignment::Centre
        );
      IMGbltTrans(
        drawBuffer,
        bufferPitch,
        iconArea.start.left,
        iconArea.start.top,
        section.bitmap
      );
      printArea = printArea.inner(iconArea.width() + TOTAL_BITMAP_MARGIN, 0, 0);
    } else {
      font.put_to_buffer(
        drawBuffer,
        bufferPitch,
        printArea.start.left,
        printArea.start.top,
        section.text.c_str()
      );
      printArea = printArea.inner(font.text_width(section.text.c_str()), 0, 0);
    }
  }

  if (!withinBounds) {
    const auto sourceArea = Rectangle::fromPixel(
      {
        .left = inside.start.left - drawArea.start.left,
        .top = inside.start.top - drawArea.start.top,
      },
      inside.size()
    );

    IMGbltAreaTrans(
      destination,
      destinationPitch,
      drawArea.start.left,
      drawArea.start.top,
      sys.common_data_buf,
      sourceArea.start.left,
      sourceArea.start.top,
      sourceArea.end.left,
      sourceArea.end.top
    );
  }

  if (!::Vga::use_back_buf) {
    mouse.show_area();
  }
}

void resetState(
) {
  rankReportComparison7kaaNationRecordNumber = nation_array.player_recno;

  buildingMenu = BuildingMenu::_7kaa;
  reportType = -1;
  selected7kaaFirmOrTownRecordNumber = 0;

  Tooltip::reset();
}

int scrollbarPosition(
  const Scrollbar& scrollbar
) {
  return scrollbar._7kaaScrollObject.view_recno;
}

void updateScrollbar(
  Scrollbar& scrollbar,
  const int itemCount
) {
  const auto maximum = std::max(0, itemCount - 1);
  scrollbar._7kaaScrollObject.set(
    0,
    maximum,
    scrollbar._7kaaScrollObject.view_recno
      == scrollbar._7kaaScrollObject.max_view_recno()
      ? std::clamp(
        (maximum
          - scrollbar._7kaaScrollObject.view_size
          + scrollbar._7kaaScrollObject.scroll_type),
        0,
        maximum
      ) : scrollbar._7kaaScrollObject.view_recno
  );
}


/* Private functions. */

char _7kaaJustification(
  const HorizontalAlignment horizontalAlignment
) {
  if (horizontalAlignment == HorizontalAlignment::Left) {
    return Font::LEFT_JUSTIFY;
  }
  if (horizontalAlignment == HorizontalAlignment::Centre) {
    return Font::CENTER_JUSTIFY;
  }
  if (horizontalAlignment == HorizontalAlignment::Right) {
    return Font::RIGHT_JUSTIFY;
  }

  return Font::AUTO_JUSTIFY;
}

Section processSection(
  const std::string text
) {
  constexpr auto ICON_CODE = "@ICN(";
  if (text.starts_with(ICON_CODE)) {
    const auto iconKey = text.substr(5);
    return { "@ERR", image_icon.read(iconKey.c_str()) };
  }

  return { text, nullptr };
}
std::vector<Section> processCodes(
  const std::string text
) {
  std::vector<Section> sections;

  std::string buffer;
  for (auto character : text) {
    if (buffer[0] == '@') {
      if (character == ')') {
        sections.push_back(processSection(buffer));
        buffer.clear();
        continue;
      }
    } else {
      if (character == '@') {
        sections.push_back(processSection(buffer));
        buffer.clear();
      }
    }

    buffer.push_back(character);
  }

  sections.push_back(processSection(buffer));

  return sections;
}

} // namespace Ambition::UserInterface
