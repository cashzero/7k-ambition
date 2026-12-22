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
 * Header file for Ambition::Report.
 *
 * Sorts the lists of the reports by the column whose heading was clicked, for
 * _7kaaAmbitionInterface::Report.
 */

#pragma once

#include <optional>

#include "7kaaInterface/report.hh"

#include "Ambition_user_interface.hh"


namespace Ambition::Report {

using _7kaaAmbitionInterface::Report::Order;
using _7kaaAmbitionInterface::Report::RecordOfRow;
using _7kaaAmbitionInterface::Report::ReportType;
using _7kaaAmbitionInterface::Report::Value;
using _7kaaAmbitionInterface::Report::ValueOfRecord;
namespace MilitaryUnitColumn = _7kaaAmbitionInterface::Report::MilitaryUnitColumn;
namespace TownColumn = _7kaaAmbitionInterface::Report::TownColumn;
namespace TraderColumn = _7kaaAmbitionInterface::Report::TraderColumn;


void arrange(
  const ReportType reportType,
  VBrowseIF& browser,
  short& selectedRow,
  const int rowCount,
  const RecordOfRow& recordOfRow,
  const ValueOfRecord& valueOfRecord
);

/**
 * @return Nothing if the list is empty or has not been arranged.  For a row
 * after the last one, the record in the last one.
 */
std::optional<int> recordInRow(
  const ReportType reportType,
  const int row
);

void printHeading(
  const ReportType reportType,
  const int column,
  const Order firstOrder,
  const int left,
  const int top,
  const int right,
  const char* text
);

void makeHeadingSort(
  const ReportType reportType,
  const int column,
  const Order firstOrder,
  const int justification,
  const UserInterface::Rectangle& area,
  const char* text
);

bool detectHeadings(
  const ReportType reportType
);

/**
 * Forget which records the lists hold, as those of another game have nothing to
 * do with them.  How the lists are sorted stays.
 */
void forgetRecords(
);

} // namespace Ambition::Report
