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
 * Implementation file for Ambition::Report.
 */

#define _AMBITION_IMPLEMENTATION
#include "Ambition_report.hh"

#include <algorithm>
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "pragma_silence_7kaa_warnings.hh"
#include "COLOR.h"
#include "OFONT.h"
#include "OMOUSE.h"
#include "OVBROWIF.h"
#include "OVGABUF.h"
#pragma GCC diagnostic pop


namespace Ambition::Report {

namespace {

/** The order in which 7kaa lists the records. */
constexpr auto UNSORTED = 0;

constexpr auto ARROW_WIDTH = 7;
constexpr auto ARROW_HEIGHT = 4;

struct Heading {
  UserInterface::Rectangle area;
  Order firstOrder;
};

struct List {
  int column = UNSORTED;
  Order order = Order::Ascending;
  /** By row, as last arranged. */
  std::vector<int> records;
  /** By column, as last drawn. */
  std::map<int, Heading> headings;
  /** Whether a heading was clicked since the list was last arranged. */
  bool columnChanged = false;
  /**
   * Whether the first row has been selected by clicking a heading, and not by
   * selecting its record.  The selection then does not follow the record, so
   * that the list keeps showing its top.
   */
  bool staysAtTop = false;
};

std::map<ReportType, List> lists;


/** Whether the rest of the report is about the selected row. */
bool selectionHasDetails(
  const ReportType reportType
) {
  return reportType == ReportType::KingdomKingdoms
    || reportType == ReportType::Ranking;
}

/**
 * The list that the selected row was last a row of.  The Kingdoms report and the
 * Ranking report share their selected row in 7kaa, but not how they are sorted.
 */
ReportType selectionList(
  const ReportType reportType
) {
  static auto lastKingdomList = ReportType::KingdomKingdoms;

  return selectionHasDetails(reportType)
    ? std::exchange(lastKingdomList, reportType)
    : reportType;
}

Order reverse(
  const Order order
) {
  return order == Order::Ascending ? Order::Descending : Order::Ascending;
}

bool isLess(
  const Value& left,
  const Value& right
) {
  if (left.number != right.number) {
    return left.number < right.number;
  }
  return std::strcoll(left.text.c_str(), right.text.c_str()) < 0;
}

void sort(
  List& list,
  const ValueOfRecord& valueOfRecord
) {
  std::vector<std::pair<Value, int>> rows;
  rows.reserve(list.records.size());
  for (const auto record : list.records) {
    rows.emplace_back(valueOfRecord(record, list.column), record);
  }

  // Equal rows keep their order either way.
  std::stable_sort(
    rows.begin(),
    rows.end(),
    [&list](const auto& left, const auto& right) {
      return list.order == Order::Ascending
        ? isLess(left.first, right.first)
        : isLess(right.first, left.first);
    }
  );

  std::ranges::transform(
    rows,
    list.records.begin(),
    &std::pair<Value, int>::second
  );
}

/**
 * The width of the widest line of a heading, which put_paragraph() wraps
 * between words.
 */
int widestLine(
  const std::string& text,
  const int availableWidth
) {
  auto widest = 0;
  std::string line;
  for (std::size_t start = 0; start < text.size();) {
    const auto end = std::min(text.find(' ', start), text.size());
    const auto word = text.substr(start, end - start);
    const auto longerLine = line.empty() ? word : line + " " + word;
    line = font_san.text_width(longerLine.c_str()) <= availableWidth
      ? longerLine
      : word;
    widest = std::max(widest, font_san.text_width(line.c_str()));
    start = end + 1;
  }
  return std::min(widest, availableWidth);
}

/** Where the text of a heading ends, by its 7kaa justification. */
int textEnd(
  const int justification,
  const UserInterface::Rectangle& area,
  const char* text
) {
  const auto width = widestLine(text, area.width());
  switch (justification) {
  case Font::CENTER_JUSTIFY:
    return area.start.left + (area.width() + width) / 2;
  case Font::RIGHT_JUSTIFY:
    return area.end.left;
  default:
    return area.start.left + width;
  }
}

/** Beside the text, or in the lower corner if the text takes all the width. */
UserInterface::Pixel arrowPosition(
  const int justification,
  const UserInterface::Rectangle& area,
  const char* text
) {
  constexpr auto MARGIN = 4;

  const auto left = textEnd(justification, area, text) + MARGIN;
  const auto isLastColumn = justification == Font::RIGHT_JUSTIFY;
  if (left + ARROW_WIDTH <= area.end.left || isLastColumn) {
    return {
      .left = left,
      .top = (area.start.top + area.end.top - ARROW_HEIGHT) / 2 + 1,
    };
  }

  return {
    .left = area.end.left - ARROW_WIDTH,
    .top = area.end.top - ARROW_HEIGHT,
  };
}

void drawArrow(
  const UserInterface::Pixel& position,
  const Order order,
  const int colour
) {
  for (auto line = 0; line < ARROW_HEIGHT; line++) {
    const auto inset = order == Order::Ascending
      ? ARROW_HEIGHT - 1 - line
      : line;
    ::Vga::active_buf->bar(
      position.left + inset,
      position.top + line,
      position.left + ARROW_WIDTH - 1 - inset,
      position.top + line,
      colour
    );
  }
}

/** Sort by the column, then in reverse, then no longer. */
void changeColumn(
  List& list,
  const int column,
  const Order firstOrder
) {
  if (list.column != column) {
    list.column = column;
    list.order = firstOrder;
  } else if (list.order == firstOrder) {
    list.order = reverse(firstOrder);
  } else {
    list.column = UNSORTED;
  }
  list.columnChanged = true;
}

} // namespace


void arrange(
  const ReportType reportType,
  VBrowseIF& browser,
  short& selectedRow,
  const int rowCount,
  const RecordOfRow& recordOfRow,
  const ValueOfRecord& valueOfRecord
) {
  auto& list = lists[reportType];
  const auto selectedRecord = recordInRow(
    selectionList(reportType),
    selectedRow
  );

  list.records.clear();
  for (auto row = 1; row <= rowCount; row++) {
    list.records.push_back(recordOfRow(row));
  }
  if (list.column != UNSORTED) {
    sort(list, valueOfRecord);
  }

  if (list.columnChanged) {
    list.columnChanged = false;
    list.staysAtTop = !selectionHasDetails(reportType);
    if (list.staysAtTop) {
      selectedRow = 1;
      browser.top_rec_no = 1;
    }
  }

  list.staysAtTop = list.staysAtTop && selectedRow == 1;
  if (!list.staysAtTop && selectedRecord) {
    const auto found = std::ranges::find(list.records, *selectedRecord);
    if (found != list.records.end()) {
      selectedRow = std::distance(list.records.begin(), found) + 1;
    }
  }

  selectedRow = std::min<int>(selectedRow, rowCount);
  if (browser.init_flag && selectedRow > 0) {
    browser.rec_no = selectedRow;
  }
}

std::optional<int> recordInRow(
  const ReportType reportType,
  const int row
) {
  const auto& records = lists[reportType].records;
  if (row < 1 || records.empty()) {
    return std::nullopt;
  }

  // The list may have become shorter since it was drawn.
  return records[std::min<std::size_t>(row, records.size()) - 1];
}

void printHeading(
  const ReportType reportType,
  const int column,
  const Order firstOrder,
  const int left,
  const int top,
  const int right,
  const char* text
) {
  constexpr auto PADDING_TOP = 3;
  constexpr auto HEIGHT = 19;

  // Long translations would otherwise run into the next heading.
  font_san.put(left, top, text, 0, right - 2);

  makeHeadingSort(
    reportType,
    column,
    firstOrder,
    Font::LEFT_JUSTIFY,
    UserInterface::Rectangle::fromPixel(
      { .left = left, .top = top - PADDING_TOP },
      { .width = right - left, .height = HEIGHT }
    ),
    text
  );
}

void makeHeadingSort(
  const ReportType reportType,
  const int column,
  const Order firstOrder,
  const int justification,
  const UserInterface::Rectangle& area,
  const char* text
) {
  auto& list = lists[reportType];
  list.headings[column] = { .area = area, .firstOrder = firstOrder };

  const auto isSorted = list.column == column;
  if (!isSorted && !UserInterface::mouseCursorInArea(area)) {
    return;
  }

  // Under the mouse, show how a click would sort.
  drawArrow(
    arrowPosition(justification, area, text),
    isSorted ? list.order : firstOrder,
    isSorted ? V_BLACK : VGA_GRAY + 6
  );
}

bool detectHeadings(
  const ReportType reportType
) {
  auto& list = lists[reportType];
  for (const auto& [column, heading] : list.headings) {
    const auto& [start, end] = heading.area;
    // Counts double clicks as well, for clicks in quick succession.
    if (mouse.any_click(start.left, start.top, end.left, end.top)) {
      changeColumn(list, column, heading.firstOrder);
      return true;
    }
  }
  return false;
}

void forgetRecords(
) {
  for (auto& [reportType, list] : lists) {
    list.records.clear();
  }
}

} // namespace Ambition::Report
