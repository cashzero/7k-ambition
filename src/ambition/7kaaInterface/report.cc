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
 * Implementation file for _7kaaAmbitionInterface::Report.
 */

#define _AMBITION_IMPLEMENTATION
#include "7kaaInterface/report.hh"

#include "pragma_silence_7kaa_warnings.hh"
#include "OFONT.h"
#pragma GCC diagnostic pop

#include "Ambition_config.hh"
#include "Ambition_report.hh"
#include "Ambition_vga.hh"


namespace _7kaaAmbitionInterface::Report {

void arrange(
  const ReportType list,
  VBrowseIF& browser,
  short& selectedRow,
  const int rowCount,
  const RecordOfRow& recordOfRow,
  const ValueOfRecord& valueOfRecord
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  Ambition::Report::arrange(
    list,
    browser,
    selectedRow,
    rowCount,
    recordOfRow,
    valueOfRecord
  );
}

int recordInRow(
  const ReportType list,
  const int row,
  const RecordOfRow& recordOfUnsortedRow
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return recordOfUnsortedRow(row);
  }

  const auto record = Ambition::Report::recordInRow(list, row);
  return record ? *record : recordOfUnsortedRow(row);
}

void printHeading(
  const ReportType list,
  const int column,
  const Order firstOrder,
  const int left,
  const int top,
  const int right,
  const char* text
) {
  if (!Ambition::config.enhancementsAvailable()) {
    font_san.put(left, top, text);
    return;
  }

  Ambition::Report::printHeading(
    list,
    column,
    firstOrder,
    left,
    top,
    right,
    text
  );
}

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
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return;
  }

  Ambition::Report::makeHeadingSort(
    list,
    column,
    firstOrder,
    justification,
    {
      .start = { .left = left, .top = top },
      .end = { .left = right, .top = bottom },
    },
    text
  );
}

bool detectHeadings(
  const ReportType list
) {
  if (!Ambition::config.enhancementsAvailable()) {
    return false;
  }

  return Ambition::Report::detectHeadings(list);
}

int unitCost(
  const int unitId
) {
  return Ambition::yearlyUnitCost(unitId);
}

int unitExpense(
  const int unitId,
  const int unitCount
) {
  return Ambition::yearlyUnitExpense(unitId, unitCount);
}

} // namespace _7kaaAmbitionInterface::Report
