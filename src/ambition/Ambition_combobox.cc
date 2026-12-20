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
 * Implementation file for Ambition::UserInterface::Combobox.
 */

#include "Ambition_combobox.hh"

#include <algorithm>

#define _AMBITION_IMPLEMENTATION
#include "pragma_silence_7kaa_warnings.hh"
#include "COLOR.h"
#include "OFONT.h"
#include "OINFO.h"
#include "OMOUSE.h"
#include "OVGA.h"
#include "vga_util.h"
#pragma GCC diagnostic pop


namespace Ambition::UserInterface {

namespace {

constexpr auto TEXT_MARGIN = 3;
constexpr auto ARROW_BUTTON_WIDTH = 15;
constexpr auto ARROW_WIDTH = 7;
/** The border of a 3D panel, inside which the options sit. */
constexpr auto LIST_BORDER = 1;

int textTop(
  const Rectangle& area
) {
  return area.start.top + (area.height() - font_san.height() + 1) / 2;
}

/**
 * Put the bare info pane texture back into the back buffer under an area, so
 * that a panel drawn there next looks the same as the panels around it,
 * whatever was drawn there before.
 */
void restorePaneTexture(
  const Rectangle& area
) {
  const Pixel origin = { infoPaneLeft(), infoPaneContents().start.top };
  vga_back.put_bitmap_area(
    origin.left,
    origin.top,
    info.info_background_bitmap,
    area.start.left - origin.left,
    area.start.top - origin.top,
    area.end.left - origin.left,
    area.end.top - origin.top
  );
}

void drawArrow(
  const Rectangle& area
) {
  const auto left = area.start.left + (area.width() - ARROW_WIDTH) / 2;
  const auto top = area.start.top + (area.height() - (ARROW_WIDTH + 1) / 2) / 2;
  for (auto row = 0; row < (ARROW_WIDTH + 1) / 2; row++) {
    vga_front.bar(
      left + row,
      top + row,
      left + ARROW_WIDTH - 1 - row,
      top + row,
      V_BLACK
    );
  }
}

} // namespace


int Combobox::width(
  const std::vector<std::string>& options
) {
  auto widest = 0;
  for (const auto& option : options) {
    widest = std::max(widest, font_san.text_width(option.c_str()));
  }

  return widest + PADDING;
}

void Combobox::draw(
  const Rectangle field,
  const std::vector<std::string>& options,
  const int chosen,
  const bool enabled,
  const int refreshFlag
) {
  // The field and list are drawn by adjusting the brightness of the back
  // buffer, which only starts out clean when the whole info pane is repainted.
  const auto repaint = refreshFlag == INFO_REPAINT;

  this->field = field;
  this->options = options;
  this->chosen = chosen;
  this->enabled = enabled;

  if (!enabled) {
    open = false;
  }

  if (repaint) {
    drawField();
  } else if (chosen != drawnChosen) {
    drawChosenText();
  }

  if (!open) {
    return;
  }

  if (repaint) {
    highlighted = optionUnderMouse();
    drawList();
    return;
  }

  const auto underMouse = optionUnderMouse();
  if (underMouse != highlighted) {
    const auto previous = highlighted;
    highlighted = underMouse;
    if (previous >= 0) {
      drawOption(previous);
    }
    if (highlighted >= 0) {
      drawOption(highlighted);
    }
  }
}

Combobox::Detection Combobox::detect(
) {
  Detection detection;

  if (!enabled) {
    return detection;
  }

  if (!open) {
    if (detectMouseClick(field)) {
      open = true;
      detection.clicked = true;
      detection.toggled = true;
    }
    return detection;
  }

  constexpr auto EITHER_BUTTON = 2;
  if (!mouse.any_click(EITHER_BUTTON)) {
    return detection;
  }

  open = false;
  detection.toggled = true;

  for (auto i = 0; i < static_cast<int>(options.size()); i++) {
    if (detectMouseClick(optionArea(i))) {
      detection.clicked = true;
      detection.chosen = i;
      return detection;
    }
  }

  const auto clickedIn = [](const Rectangle& area) {
    return mouse.any_click(
      area.start.left,
      area.start.top,
      area.end.left,
      area.end.top,
      EITHER_BUTTON
    ) != 0;
  };
  detection.clicked = clickedIn(listArea()) || clickedIn(field);
  return detection;
}

bool Combobox::isOpen(
) const {
  return open;
}

void Combobox::close(
) {
  open = false;
}

Rectangle Combobox::listArea(
) const {
  const auto height
    = static_cast<int>(options.size()) * OPTION_HEIGHT + 2 * LIST_BORDER;

  return Rectangle::fromPixel(
    { field.start.left, field.start.top - 1 - height },
    { field.width(), height }
  );
}

Rectangle Combobox::arrowArea(
) const {
  return field.inner(1).internal(
    { ARROW_BUTTON_WIDTH, field.height() - 2 },
    HorizontalAlignment::Right
  );
}

Rectangle Combobox::optionArea(
  const int index
) const {
  const auto inside = listArea().inner(LIST_BORDER);

  return Rectangle::fromPixel(
    { inside.start.left, inside.start.top + index * OPTION_HEIGHT },
    { inside.width(), OPTION_HEIGHT }
  );
}

int Combobox::optionUnderMouse(
) const {
  for (auto i = 0; i < static_cast<int>(options.size()); i++) {
    if (mouseCursorInArea(optionArea(i))) {
      return i;
    }
  }

  return -1;
}

void Combobox::drawField(
) {
  if (enabled) {
    vga_util.d3_panel_down(
      field.start.left,
      field.start.top,
      field.end.left,
      field.end.top
    );

    const auto arrowButton = arrowArea();
    vga_util.d3_panel_up(
      arrowButton.start.left,
      arrowButton.start.top,
      arrowButton.end.left,
      arrowButton.end.top
    );
    drawArrow(arrowButton);
  }

  drawChosenText();
}

void Combobox::drawChosenText(
) {
  drawnChosen = chosen;

  const auto text = chosen >= 0 && chosen < static_cast<int>(options.size())
    ? options[chosen].c_str()
    : "";

  // The back buffer holds the field without its text, so copying it to the
  // front clears the text drawn before.
  const auto textArea = enabled
    ? field.inner(1).inner(0, 0, ARROW_BUTTON_WIDTH, 0)
    : field;
  vga_util.blt_buf(
    textArea.start.left,
    textArea.start.top,
    textArea.end.left,
    textArea.end.top,
    0
  );

  const auto textLeft = enabled
    ? field.start.left + TEXT_MARGIN
    : field.end.left - font_san.text_width(text) + 1;
  // Font::put() stops before a character that would reach x2.
  font_san.put(textLeft, textTop(field), text, 0, textArea.end.left + 1);
}

void Combobox::drawList(
) {
  const auto list = listArea();
  restorePaneTexture(list);
  vga_util.d3_panel_up(
    list.start.left,
    list.start.top,
    list.end.left,
    list.end.top
  );

  for (auto i = 0; i < static_cast<int>(options.size()); i++) {
    drawOption(i);
  }
}

void Combobox::drawOption(
  const int index
) {
  const auto area = optionArea(index);

  restorePaneTexture(area);
  vga_back.adjust_brightness(
    area.start.left,
    area.start.top,
    area.end.left,
    area.end.top,
    IF_UP_BRIGHTNESS_ADJUST
  );
  vga_util.blt_buf(
    area.start.left,
    area.start.top,
    area.end.left,
    area.end.top,
    0
  );

  if (index == chosen) {
    vga_util.d3_panel_down(
      area.start.left,
      area.start.top,
      area.end.left,
      area.end.top
    );
  }

  font_san.put(
    area.start.left + TEXT_MARGIN - LIST_BORDER,
    textTop(area),
    options[index].c_str(),
    0,
    area.end.left + 1
  );

  if (index == highlighted) {
    const auto colour = OWN_SELECT_FRAME_COLOR;
    vga_front.bar(area.start.left, area.start.top, area.end.left, area.start.top, colour);
    vga_front.bar(area.start.left, area.end.top, area.end.left, area.end.top, colour);
    vga_front.bar(area.start.left, area.start.top, area.start.left, area.end.top, colour);
    vga_front.bar(area.end.left, area.start.top, area.end.left, area.end.top, colour);
  }
}

} // namespace Ambition::UserInterface
