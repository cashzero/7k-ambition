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
 * Header file for Ambition::UserInterface::Tooltip.
 *
 * Hover tooltips in the style of grand strategy games: when the mouse rests on
 * an area of the interface for a moment, a box appears next to the cursor
 * explaining it, typically with a breakdown of what makes up a value.
 *
 * Unlike the 7kaa Help box, these tooltips do not pause the game and work in
 * multiplayer.  They are drawn onto the front buffer just before it is flipped
 * to the screen and removed again straight after, so nothing else that draws
 * onto the front buffer ever sees them.
 *
 * Usage, from any code that draws the interface every frame:
 *
 *   Tooltip::attach(area, [&]() {
 *     return Tooltip::Content()
 *       .title(_("Loyalty: 62"))
 *       .modifier(_("Same race as the king"), 20)
 *       .separator()
 *       .value(_("Target"), "75");
 *   });
 *
 * The builder is only called while the mouse is inside the area, so building
 * the content can be as expensive as it needs to be.
 */

#pragma once

#include <functional>
#include <string>
#include <vector>

#include "Ambition_user_interface.hh"

class VgaBuf;


namespace Ambition::UserInterface::Tooltip {

/** How a piece of tooltip text is coloured. */
enum class Tone {
  /** Ordinary text. */
  Normal,
  /** Something good for the player, such as a bonus. */
  Positive,
  /** Something bad for the player, such as a penalty or a warning. */
  Negative,
  /** Less important text, such as explanations of timing. */
  Subdued,
};

struct Row {
  enum class Kind {
    /** Heading text, underlined by a separator. */
    Title,
    /** Text, wrapped to the width of the tooltip. */
    Text,
    /** A label on the left and a value on the right. */
    Value,
    /** A horizontal line. */
    Separator,
  };

  Kind kind;
  std::string label;
  std::string value;
  Tone tone = Tone::Normal;
};

/**
 * The contents of a tooltip, built up one row at a time.
 */
class Content {
public:
  /** Add a heading.  Normally the first row. */
  Content& title(
    std::string text
  );

  /** Add a line of text, wrapped if it is too wide. */
  Content& text(
    std::string text,
    const Tone tone = Tone::Normal
  );

  /** Add a label with a value aligned to the right. */
  Content& value(
    std::string label,
    std::string value,
    const Tone tone = Tone::Normal
  );

  /**
   * Add a label with a signed amount aligned to the right, coloured by whether
   * it is a bonus or a penalty, e.g. "Same race as the king   +20".
   *
   * @param higherIsBetter Whether a positive amount is good for the player.
   */
  Content& modifier(
    std::string label,
    const int amount,
    const bool higherIsBetter = true
  );

  /** Add a horizontal line. */
  Content& separator(
  );

  bool empty(
  ) const;

  const std::vector<Row>& rows(
  ) const;

private:
  std::vector<Row> _rows;
};

using Builder = std::function<Content()>;


/**
 * Show a tooltip while the mouse is in an area of the screen.
 *
 * Call this every frame for as long as the area is displayed, from the code
 * that draws it.  Only one tooltip shows at a time; when areas overlap, the
 * last one attached in the frame wins.
 *
 * @param area The area of the screen that shows the tooltip when hovered.
 * @param build Makes the contents of the tooltip.  Only called when the mouse
 * is in the area.
 */
void attach(
  const Rectangle& area,
  const Builder& build
);

/**
 * Forget the tooltips attached during the previous frame.
 *
 * Call this once at the start of drawing each frame, before the interface
 * attaches the tooltips for this frame.
 */
void beginFrame(
);

/**
 * Draw the current tooltip, if any, onto a buffer that is about to be flipped
 * to the screen.  Must be followed by eraseAfterFlip() once the flip is done.
 *
 * @return Whether a tooltip was drawn.
 */
bool drawBeforeFlip(
  VgaBuf& buffer
);

/**
 * Restore what was under the tooltip drawn by drawBeforeFlip().
 */
void eraseAfterFlip(
  VgaBuf& buffer
);

/**
 * Whether an Ambition tooltip is attached under the mouse cursor this frame.
 */
bool hasAttached(
);

/**
 * Remove all tooltip state, such as when a game ends.
 */
void reset(
);

} // namespace Ambition::UserInterface::Tooltip
