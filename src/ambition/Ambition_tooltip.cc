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
 * Implementation file for Ambition::UserInterface::Tooltip.
 */

#include "Ambition_tooltip.hh"

#include <SDL_pixels.h>
#include <SDL_timer.h>
#include <algorithm>
#include <optional>
#include <utility>

#define _AMBITION_IMPLEMENTATION
#include "pragma_silence_7kaa_warnings.hh"
#include "COLCODE.h"
#include "COLOR.h"
#include "IMGFUN.h"
#include "OCONFIG.h"
#include "OFONT.h"
#include "OHELP.h"
#include "OMOUSE.h"
#include "OVGABUF.h"
#pragma GCC diagnostic pop

#include "Ambition_vga.hh"


namespace Ambition::UserInterface::Tooltip {

namespace {

/** How long the mouse has to be over an area before its tooltip shows. */
constexpr auto HOVER_DELAY_MILLISECONDS = 250;

constexpr auto MAXIMUM_TEXT_WIDTH = 340;
/** The layout leaves room for at least this many digits in each number. */
constexpr std::size_t RESERVED_DIGITS = 3;
constexpr auto BORDER_THICKNESS = 2;
constexpr auto PADDING_HORIZONTAL = 8;
constexpr auto PADDING_VERTICAL = 5;
constexpr auto COLUMN_GAP = 16;
constexpr auto LINE_SPACING = 3;
constexpr auto SEPARATOR_HEIGHT = 7;
/** Where the tooltip goes relative to the mouse cursor's hot spot. */
constexpr auto CURSOR_OFFSET_LEFT = 12;
constexpr auto CURSOR_OFFSET_TOP = 20;
constexpr auto SCREEN_MARGIN = 2;

/* The same colours as the 7kaa Help box, so that the two look alike. */
constexpr auto BACKGROUND_COLOUR = V_WHITE;
constexpr auto BORDER_COLOUR = VGA_GRAY + 5;
constexpr auto SEPARATOR_COLOUR = VGA_GRAY + 11;

Font& FONT = font_san;


struct Line {
  Row::Kind kind;
  std::string label;
  std::string value;
  Tone tone;
};

struct Layout {
  std::vector<Line> lines;
  Size size;
};

struct Attached {
  Rectangle area;
  Content content;
};

struct Hover {
  Rectangle area;
  Uint64 since;
};

struct Shown {
  Rectangle box;
  std::vector<char> savedScreen;
};

std::optional<Attached> attached;
std::optional<Hover> hover;
std::optional<Shown> shown;


/** The width that printText needs for the text, so that the layout leaves
 * exactly as much room as the text takes when it is drawn. */
int textWidth(
  const std::string& text
) {
  return text.empty() ? 0 : FONT.text_width(text.c_str()) + 1;
}

bool isDigit(
  const char character
) {
  return character >= '0' && character <= '9';
}

/** The digit that the font draws widest. */
char widestDigit(
) {
  auto widest = '0';
  auto widestWidth = 0;
  for (auto digit = '0'; digit <= '9'; digit++) {
    const char text[] = { digit, '\0' };
    const auto width = FONT.text_width(text);
    if (width > widestWidth) {
      widest = digit;
      widestWidth = width;
    }
  }
  return widest;
}

/**
 * The width that the layout gives the text.  Each number in it is measured as
 * if it had at least RESERVED_DIGITS digits before any decimal point and every
 * digit were the widest one.  So while the numbers in a tooltip change, its
 * lines wrap in the same places and its box keeps its size.
 */
int layoutWidth(
  const std::string& text
) {
  static const auto WIDEST_DIGIT = widestDigit();

  std::string measured;
  measured.reserve(text.size() + RESERVED_DIGITS);
  std::size_t i = 0;
  while (i < text.size()) {
    if (!isDigit(text[i])) {
      measured += text[i++];
      continue;
    }

    std::size_t digits = 0;
    for (; i < text.size() && isDigit(text[i]); i++) {
      digits++;
    }
    measured.append(std::max(digits, RESERVED_DIGITS), WIDEST_DIGIT);

    /* Decimals keep their count, which the format fixes, as with %.1f. */
    if (i + 1 < text.size() && text[i] == '.' && isDigit(text[i + 1])) {
      measured += text[i++];
      for (; i < text.size() && isDigit(text[i]); i++) {
        measured += WIDEST_DIGIT;
      }
    }
  }

  return textWidth(measured);
}

int lineHeight(
  const Line& line
) {
  if (line.kind == Row::Kind::Separator) {
    return SEPARATOR_HEIGHT;
  }

  return FONT.height() + LINE_SPACING;
}

/**
 * Break text into lines no wider than the given width, at spaces and newlines,
 * and between the characters of languages written without spaces, such as
 * Chinese. A word wider than the width is left whole on its own line.
 */
std::vector<std::string> wrap(
  const std::string& text,
  const int width
) {
  std::vector<std::string> lines;

  std::size_t paragraphStart = 0;
  while (paragraphStart <= text.size()) {
    auto paragraphEnd = text.find('\n', paragraphStart);
    if (paragraphEnd == std::string::npos) {
      paragraphEnd = text.size();
    }
    const auto paragraph
      = text.substr(paragraphStart, paragraphEnd - paragraphStart);

    std::string line;
    std::size_t wordStart = 0;
    while (wordStart <= paragraph.size()) {
      auto wordEnd = paragraph.find(' ', wordStart);
      if (wordEnd == std::string::npos) {
        wordEnd = paragraph.size();
      }
      const auto word = paragraph.substr(wordStart, wordEnd - wordStart);

      /* A line can also break inside a word, such as between Chinese
       * characters, so add the word a piece at a time. */
      std::string separator = line.empty() ? "" : " ";
      std::size_t pieceStart = 0;
      do {
        const auto pieceLength
          = FONT.next_line_break(word.c_str() + pieceStart);
        const auto piece = word.substr(pieceStart, pieceLength);

        const auto candidate = line + separator + piece;
        if (!line.empty() && layoutWidth(candidate) > width) {
          lines.push_back(line);
          line = piece;
        } else {
          line = candidate;
        }

        separator.clear();
        pieceStart += pieceLength;
      } while (pieceStart < word.size());

      wordStart = wordEnd + 1;
    }
    lines.push_back(line);

    paragraphStart = paragraphEnd + 1;
  }

  return lines;
}

Layout layOut(
  const Content& content,
  const Rectangle& bounds
) {
  auto widestValueRow = 0;
  auto widestText = 0;
  for (const auto& row : content.rows()) {
    if (row.kind == Row::Kind::Value) {
      widestValueRow = std::max(
        widestValueRow,
        layoutWidth(row.label) + COLUMN_GAP + layoutWidth(row.value)
      );
    } else if (row.kind != Row::Kind::Separator) {
      for (const auto& line : wrap(row.label, bounds.width())) {
        widestText = std::max(widestText, layoutWidth(line));
      }
    }
  }

  const auto wrapWidth = std::max(MAXIMUM_TEXT_WIDTH, widestValueRow);
  const auto contentWidth = std::max(
    widestValueRow,
    std::min(widestText, wrapWidth)
  );

  Layout layout;
  for (const auto& row : content.rows()) {
    switch (row.kind) {
    case Row::Kind::Title:
    case Row::Kind::Text:
      for (auto& line : wrap(row.label, contentWidth)) {
        layout.lines.push_back({ row.kind, std::move(line), "", row.tone });
      }
      if (row.kind == Row::Kind::Title) {
        layout.lines.push_back({ Row::Kind::Separator, "", "", Tone::Normal });
      }
      break;

    case Row::Kind::Value:
    case Row::Kind::Separator:
      layout.lines.push_back({ row.kind, row.label, row.value, row.tone });
      break;
    }
  }

  /* A title is followed by a separator, which looks odd with nothing under
   * it, as does any separator at the end. */
  while (!layout.lines.empty()
    && layout.lines.back().kind == Row::Kind::Separator
  ) {
    layout.lines.pop_back();
  }

  auto contentHeight = 0;
  for (const auto& line : layout.lines) {
    contentHeight += lineHeight(line);
  }

  layout.size = {
    .width = std::min(
      contentWidth + (BORDER_THICKNESS + PADDING_HORIZONTAL) * 2,
      bounds.width()
    ),
    .height = std::min(
      contentHeight + (BORDER_THICKNESS + PADDING_VERTICAL) * 2,
      bounds.height()
    ),
  };

  return layout;
}

/**
 * Place the tooltip below and to the right of the mouse cursor, moving it to
 * stay on the screen, and above the cursor if there is no room below.
 */
Rectangle position(
  const Size size,
  const Rectangle& bounds
) {
  const auto left = std::clamp(
    mouse.cur_x + CURSOR_OFFSET_LEFT,
    bounds.start.left,
    bounds.end.left - size.width + 1
  );

  auto top = mouse.cur_y + CURSOR_OFFSET_TOP;
  if (top + size.height - 1 > bounds.end.top) {
    top = mouse.cur_y - size.height - SCREEN_MARGIN;
  }
  top = std::clamp(top, bounds.start.top, bounds.end.top - size.height + 1);

  return Rectangle::fromPixel({ .left = left, .top = top }, size);
}

int colourOf(
  const Tone tone
) {
  switch (tone) {
  case Tone::Positive:
    return V_DARK_GREEN;
  case Tone::Negative:
    return V_RED;
  case Tone::Subdued:
    /* Dark enough to read easily on the white background, while still
     * lighter than the black of normal text. */
    return VGA_GRAY + 4;
  case Tone::Normal:
    break;
  }

  return -1;
}

/**
 * Recolour printed text, keeping only the strokes of its glyphs.
 *
 * The 7kaa fonts draw every glyph with a dark body and a light shadow to its
 * right and below, made for dark backgrounds.  On the white tooltip the shadow
 * cannot be seen in its own colour, but recolouring it along with the body
 * would make every stroke a pixel thicker and fill in small letters, which
 * blurs the text.  So the body, the darkest colour present, gets the new
 * colour and everything else is left out.
 */
void recolourGlyphs(
  char* const pixels,
  const int pixelCount,
  const SDL_Palette* const palette,
  const int colour
) {
  const auto brightness = [palette](const unsigned char index) {
    if (!palette || index >= palette->ncolors) {
      return 0;
    }
    const auto& rgb = palette->colors[index];
    return rgb.r * 299 + rgb.g * 587 + rgb.b * 114;
  };

  auto body = -1;
  for (auto i = 0; i < pixelCount; i++) {
    const auto index = static_cast<unsigned char>(pixels[i]);
    if (index != TRANSPARENT_CODE
      && (body < 0 || brightness(index) < brightness(body))
    ) {
      body = index;
    }
  }

  std::transform(
    pixels,
    pixels + pixelCount,
    pixels,
    [body, colour](const char pixel) {
      const auto index = static_cast<unsigned char>(pixel);
      if (index == TRANSPARENT_CODE) {
        return pixel;
      }
      return static_cast<char>(index == body ? colour : TRANSPARENT_CODE);
    }
  );
}

/**
 * Print text in the given tone, cut off at the given width.
 *
 * The 7kaa fonts are bitmaps in fixed colours, so to colour the text it is
 * printed into a separate bitmap first, whose glyphs are then recoloured.
 */
void printText(
  VgaBuf& buffer,
  const std::string& text,
  const Pixel at,
  const int maximumWidth,
  const Tone tone
) {
  const auto width = std::min(textWidth(text), maximumWidth);
  if (width <= 0) {
    return;
  }
  const Size size = { .width = width, .height = FONT.max_font_height + 1 };

  constexpr auto BITMAP_HEADER_SIZE = 4;
  std::vector<char> bitmap(BITMAP_HEADER_SIZE + size.width * size.height);
  const auto pixels = Ambition::Vga::prepareBitmapBuffer(bitmap.data(), size);

  /* Characters past the width of the bitmap are not printed. */
  FONT.put_to_buffer(pixels, size.width, 0, 0, text.c_str());

  const auto colour = colourOf(tone);
  if (colour >= 0) {
    recolourGlyphs(
      pixels,
      size.width * size.height,
      buffer.surface->format->palette,
      colour
    );
  }

  IMGbltTrans(
    buffer.buf_ptr(),
    buffer.buf_pitch(),
    at.left,
    at.top,
    bitmap.data()
  );
}

void draw(
  VgaBuf& buffer,
  const Rectangle& box,
  const Layout& layout
) {
  buffer.bar(
    box.start.left,
    box.start.top,
    box.end.left,
    box.end.top,
    BACKGROUND_COLOUR
  );

  const auto inside = box.inner(BORDER_THICKNESS);
  buffer.bar(box.start.left, box.start.top, box.end.left, inside.start.top - 1, BORDER_COLOUR);
  buffer.bar(box.start.left, inside.end.top + 1, box.end.left, box.end.top, BORDER_COLOUR);
  buffer.bar(box.start.left, box.start.top, inside.start.left - 1, box.end.top, BORDER_COLOUR);
  buffer.bar(inside.end.left + 1, box.start.top, box.end.left, box.end.top, BORDER_COLOUR);

  const auto contentArea = inside.inner(
    PADDING_HORIZONTAL,
    PADDING_VERTICAL
  );

  auto top = contentArea.start.top;
  for (const auto& line : layout.lines) {
    const auto height = lineHeight(line);
    if (top + height - 1 > contentArea.end.top + LINE_SPACING) {
      break;
    }

    switch (line.kind) {
    case Row::Kind::Title:
    case Row::Kind::Text:
      printText(
        buffer,
        line.label,
        { .left = contentArea.start.left, .top = top },
        contentArea.width(),
        line.tone
      );
      break;

    case Row::Kind::Value: {
      const auto valueWidth = std::min(
        textWidth(line.value),
        contentArea.width()
      );
      printText(
        buffer,
        line.label,
        { .left = contentArea.start.left, .top = top },
        contentArea.width() - valueWidth - COLUMN_GAP,
        Tone::Normal
      );
      printText(
        buffer,
        line.value,
        { .left = contentArea.end.left - valueWidth + 1, .top = top },
        valueWidth,
        line.tone
      );
      break;
    }

    case Row::Kind::Separator: {
      const auto lineTop = top + SEPARATOR_HEIGHT / 2;
      buffer.bar(
        contentArea.start.left,
        lineTop,
        contentArea.end.left,
        lineTop,
        SEPARATOR_COLOUR
      );
      break;
    }
    }

    top += height;
  }
}

} // namespace


Content& Content::title(
  std::string text
) {
  _rows.push_back({ Row::Kind::Title, std::move(text), "", Tone::Normal });
  return *this;
}

Content& Content::text(
  std::string text,
  const Tone tone
) {
  _rows.push_back({ Row::Kind::Text, std::move(text), "", tone });
  return *this;
}

Content& Content::value(
  std::string label,
  std::string value,
  const Tone tone
) {
  _rows.push_back(
    { Row::Kind::Value, std::move(label), std::move(value), tone }
  );
  return *this;
}

Content& Content::modifier(
  std::string label,
  const int amount,
  const bool higherIsBetter
) {
  const auto tone
    = amount == 0 ? Tone::Subdued
    : (amount > 0) == higherIsBetter ? Tone::Positive
    : Tone::Negative;

  return value(
    std::move(label),
    (amount > 0 ? "+" : "") + std::to_string(amount),
    tone
  );
}

Content& Content::separator(
) {
  _rows.push_back({ Row::Kind::Separator, "", "", Tone::Normal });
  return *this;
}

bool Content::empty(
) const {
  return _rows.empty();
}

const std::vector<Row>& Content::rows(
) const {
  return _rows;
}


void attach(
  const Rectangle& area,
  const Builder& build
) {
  if (::config.help_mode == NO_HELP) {
    return;
  }

  if (!mouseCursorInArea(area)) {
    return;
  }

  auto content = build();
  if (content.empty()) {
    return;
  }

  attached = Attached{ .area = area, .content = std::move(content) };
}

void beginFrame(
) {
  attached.reset();
}

bool drawBeforeFlip(
  VgaBuf& buffer
) {
  if (!attached || !mouseCursorInArea(attached->area)) {
    hover.reset();
    return false;
  }

  const auto now = SDL_GetTicks64();
  if (!hover || !(hover->area == attached->area)) {
    hover = Hover{ .area = attached->area, .since = now };
  }
  if (now < hover->since + HOVER_DELAY_MILLISECONDS) {
    return false;
  }

  const auto bounds = bufferBounds(buffer).inner(SCREEN_MARGIN);
  const auto layout = layOut(attached->content, bounds);
  const auto box = position(layout.size, bounds);

  constexpr auto BITMAP_HEADER_SIZE = 4;
  Shown drawn = {
    .box = box,
    .savedScreen = std::vector<char>(
      BITMAP_HEADER_SIZE + box.width() * box.height()
    ),
  };

  /* Take the mouse cursor off the screen while saving and drawing, so that it
   * is neither saved as part of the screen nor drawn over, then put it back on
   * top of the tooltip. */
  mouse.hide_area(box.start.left, box.start.top, box.end.left, box.end.top);
  buffer.read_bitmap(
    box.start.left,
    box.start.top,
    box.end.left,
    box.end.top,
    drawn.savedScreen.data()
  );
  draw(buffer, box, layout);
  mouse.show_area();

  shown = std::move(drawn);
  return true;
}

void eraseAfterFlip(
  VgaBuf& buffer
) {
  if (!shown) {
    return;
  }

  mouse.hide_area(
    shown->box.start.left,
    shown->box.start.top,
    shown->box.end.left,
    shown->box.end.top
  );
  IMGblt(
    buffer.buf_ptr(),
    buffer.buf_pitch(),
    shown->box.start.left,
    shown->box.start.top,
    shown->savedScreen.data()
  );
  mouse.show_area();

  shown.reset();
}

bool hasAttached(
) {
  return attached.has_value() && mouseCursorInArea(attached->area);
}

void reset(
) {
  attached.reset();
  hover.reset();
  shown.reset();
}

} // namespace Ambition::UserInterface::Tooltip
