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
 * Header file for Ambition::UserInterface::Combobox.
 */

#pragma once

#include <string>
#include <vector>

#include "Ambition_user_interface.hh"


namespace Ambition::UserInterface {

/**
 * A drop-down list for the info pane: a field that shows the chosen option
 * and, when clicked, opens a list of every option above itself.
 *
 * The open list covers whatever was drawn above the field. Its owner draws
 * the combobox after everything else, leaves alone what the list covers
 * while it is open, and repaints the info pane (info.disp()) whenever
 * detect() reports that the list opened or closed. That repaint also
 * restores what the list covered.
 */
class Combobox {
public:
  /** Room for the text margin and the arrow besides the widest option. */
  static constexpr auto PADDING = 22;
  static constexpr auto OPTION_HEIGHT = 16;

  /** The width of a field that shows any of the options in font_san. */
  static int width(
    const std::vector<std::string>& options
  );

  /**
   * Draw the field and, while open, the list. INFO_REPAINT draws all of it;
   * INFO_UPDATE redraws only what changed: the chosen option and the option
   * under the mouse.
   *
   * \param enabled Whether the field can be opened. A disabled field shows
   * only the chosen option, right-aligned in the field.
   */
  void draw(
    const Rectangle field,
    const std::vector<std::string>& options,
    const int chosen,
    const bool enabled,
    const int refreshFlag
  );

  struct Detection {
    /** The click was on the field or the list, so nothing else takes it. */
    bool clicked = false;
    /** The list opened or closed, so the info pane needs repainting. */
    bool toggled = false;
    /** The option clicked in the list, or -1. */
    int chosen = -1;
  };

  /**
   * Handle a mouse click. A click on the field opens or closes the list, a
   * click on an option chooses it, and a click anywhere else closes the list
   * but is left for whatever is under it.
   */
  Detection detect();

  bool isOpen() const;
  void close();

  /** The area that the open list covers. */
  Rectangle listArea() const;

private:
  Rectangle field {};
  std::vector<std::string> options;
  int chosen = 0;
  bool enabled = false;
  bool open = false;
  int highlighted = -1;
  int drawnChosen = -1;

  Rectangle arrowArea() const;
  Rectangle optionArea(
    const int index
  ) const;
  int optionUnderMouse() const;

  void drawField();
  void drawChosenText();
  void drawList();
  void drawOption(
    const int index
  );
};

} // namespace Ambition::UserInterface
