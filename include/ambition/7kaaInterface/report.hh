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
 * Header file for _7kaaAmbitionInterface::Report.
 *
 * Sorts the lists of the reports by the column whose heading was clicked.
 */

#pragma once

#include <functional>
#include <string>
#include <type_traits>

#include "input.hh"

class VBrowseIF;


namespace _7kaaAmbitionInterface::Report {

using Input::ReportType;

enum class Order {
  Ascending,
  Descending,
};

/** What a row is sorted by: the number, and among equal numbers the text. */
struct Value {
  double number = 0;
  std::string text;

  /* 7kaa is not compiled as C++20, so this cannot be a concept. */
  template<
    typename Number,
    typename = typename std::enable_if<std::is_arithmetic<Number>::value>::type
  >
  Value(
    const Number number
  ) : number(static_cast<double>(number)) {
  }

  Value(
    const char* text
  ) : text(text) {
  }

  Value(
    const double number,
    const char* text
  ) : number(number), text(text) {
  }
};

/** Return the record that is in a row of the unsorted list, both from 1. */
using RecordOfRow = std::function<int(int row)>;
/** Return what a record is sorted by when sorting by a column. */
using ValueOfRecord = std::function<Value(int recordNumber, int column)>;

/** The columns of the lists whose headings Ambition prints. */
namespace TownColumn {
enum {
  Name = 1,
  Villagers,
  Peasants,
  Loyalty,
  Goods,
  Races,
};
}
namespace TraderColumn {
enum {
  Name = 1,
  HitPoints,
  Stop1,
  Stop2,
  Stop3,
  Goods,
};
}
namespace MilitaryUnitColumn {
enum {
  Type = 1,
  Count,
  UnitCost,
  YearlyExpense,
};
}


/**
 * Put the rows of a list in order.  Call before drawing the list or detecting
 * clicks in it, so that all of its records exist.
 *
 * Whatever is selected stays selected when it moves to another row.
 */
void arrange(
  const ReportType list,
  VBrowseIF& browser,
  short& selectedRow,
  const int rowCount,
  const RecordOfRow& recordOfRow,
  const ValueOfRecord& valueOfRecord
);

/** @return The record that is in a row of the arranged list. */
int recordInRow(
  const ReportType list,
  const int row,
  const RecordOfRow& recordOfUnsortedRow
);

/**
 * Print a heading of one line, which sorts the list when it is clicked.
 *
 * @param column Must be 1 or more.
 * @param firstOrder The order after the first click.  The second click reverses
 * it, and the third one ends the sorting.
 * @param right Where the next column starts.
 */
void printHeading(
  const ReportType list,
  const int column,
  const Order firstOrder,
  const int left,
  const int top,
  const int right,
  const char* text
);

/**
 * Let a heading that has been printed in this area sort the list when it is
 * clicked.  See printHeading().
 *
 * @param justification One of Font::*_JUSTIFY.
 */
void makeHeadingSort(
  const ReportType list,
  const int column,
  const Order firstOrder,
  const int justification,
  const int left,
  const int top,
  const int right,
  const int bottom,
  const char* text
);

/** @return Whether a heading was clicked. */
bool detectHeadings(
  const ReportType list
);

/** Yearly cost of one unit, or of a General if the ID is -1. */
int unitCost(
  const int unitId
);

/** Yearly cost of all units of a type, or of all Generals if the ID is -1. */
int unitExpense(
  const int unitId,
  const int unitCount
);

} // namespace _7kaaAmbitionInterface::Report

#ifndef _AMBITION_IMPLEMENTATION
/** Allow 7kaa to call using Ambition::*. */
namespace Ambition = _7kaaAmbitionInterface;
#endif
