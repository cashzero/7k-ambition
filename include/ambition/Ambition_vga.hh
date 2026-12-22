/*
 * Seven Kingdoms: Ambition
 *
 * Copyright 2025–2026 Tim Sviridov
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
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
 * Header file for Ambition::Vga.
 */

#pragma once

#include <cmath>
#include <SDL_timer.h>
#include <string>

#include "Ambition_error_handling.hh"
#include "Ambition_remote.hh"

class Button3D;
class Firm;
class FirmCamp;
class FirmHarbor;
class Font;
class InnUnit;
class Nation;
class SnowLayer;
class Spy;
class Town;
class Unit;
class VgaBuf;
class Worker;
struct FirmBitmap;


namespace Ambition {

constexpr auto FIRM_ID_TOWN = 0;

namespace Coordinates {
struct Point;
struct Rectangle;
}

namespace UserInterface {
struct Pixel;
struct Rectangle;
struct Size;
namespace Tooltip {
class Content;
}
}


short calculateAnimatedLinePhase(
  const int animatedFlag,
  const int orthogonalLength,
  const int perpendicularLength,
  const int orthogonalProgress
);

FirmBitmap* calculateFirmBitmap(
  FirmBitmap* _7kaaCalculation,
  Firm* firm
);

namespace Vga {

inline int calculateFrameNumber(
  const double frameRate,
  const unsigned int frameCount
) {
  const auto millisecondsPerFrame
    = static_cast<unsigned int>(std::round(1000.0 / frameRate));
  assume(millisecondsPerFrame != 0);

  return (SDL_GetTicks64() / millisecondsPerFrame) % frameCount;
}

} // namespace Ambition::Vga

int calculateHitbarBaseColour(
  const double maximumHitpoints
);

int calculateHitbarWidth(
  const int availableWidth,
  const double maximumHitpoints
);

short calculateRainSpeed(
  const short _7kaaCalculation
);

char calculateRockRemainingDelay(
  const char _7kaaCalculation
);

char* calculateTerrainBitmap(
  const short terrainId,
  const int x,
  const int y
);

char calculateTownFlagNumber(
  const int townRecordNumber
);

int calculateUnitHitbarWidth(
);

int calculateUnitIconY(
  const int _7kaaCalculation
);

int calculateWorkerPortraitX(
  const int workerIndex
);

int centreHitbar(
  const int left,
  const int maximumWidth,
  const int currentWidth
);

namespace Vga {

std::string checksumMismatchExtraMessage(
);

}

void copyVgaBufferToBuffer(
  const UserInterface::Rectangle& area,
  VgaBuf& from,
  VgaBuf& to
);
void copyBackBufferToFront(
  const UserInterface::Rectangle& area
);
void copyFrontBufferToBack(
  const UserInterface::Rectangle& area
);

void delayFrame(
  const unsigned long long int deadlineSdlTicks64 = 0
);

/** Go to and select the commander shown by displayAbsentCommander(). */
bool detectAbsentCommanderClick(
  FirmCamp* _7kaaFort,
  const int top
);

/**
 * In the empty panel for the commander of a Fort, show the one who left it.
 */
void displayAbsentCommander(
  FirmCamp* _7kaaFort,
  const int top,
  const int refreshFlag
);

void displayAssassinationConfirmationMenu(
  const int refreshFlag,
  const ::Spy* _7kaaSpy,
  const Firm* _7kaaFirm,
  ::Unit* target
);

/**
 * Display the given game speed on the screen.
 *
 * @param speed The speed to display.  Special value 0 means paused.  Special
 * value 99 means unlimited.
 */
void displayGameSpeed(
  int speed
);

bool detectWarAlertHudClick(
);

void displayWarAlertHud(
);

void displayInnGuestDetailsStayingInformation(
  const InnUnit* _7kaaInnGuest,
  const int top,
  const int refreshFlag
);

void displayInnGuestLeavingSoonMark(
  const InnUnit* _7kaaInnGuest,
  const int top
);

namespace Vga {

void displayLobbyChat(
  const std::vector<Remote::LobbyChatMessage>& messages,
  const int linesToSkip
);

} // namespace Ambition::Vga

void displayStealReportsConfirmationMenu(
  const int refreshFlag,
  const ::Spy* _7kaaSpy,
  const int report
);

void displayTownQualityOfLife(
  Town* town,
  const int refreshFlag,
  const int displayTop
);

void displayUnitContribution(
  ::Unit* unit,
  const int x,
  const int y
);

namespace Vga {

void drawBuildingInformationLayer(
);

} // namespace Ambition::Vga

void drawBuildingLinkLine(
  const int sourceFirmId,
  const int destinationFirmId,
  int sourceLeft,
  int sourceTop,
  int destinationLeft,
  int destinationTop,
  const bool animated = true,
  const bool thick = false
);

/**
 * Draw a hitbar in the info pane for an occupant of a building.
 *
 * @return true when the Ambition code has taken effect and 7kaa should skip the
 * rest of its.
 */
bool drawBuildingOccupantHitbar(
  const int leftX,
  const int topY,
  const int maximumWidth,
  const int currentHitpoints,
  const int maximumHitpoints
);

void drawBuildingProgressBar(
  const Firm* firm
);

void drawBuildingRallyPoint(
  const Firm* _7kaaFirm
);
void drawBuildingRallyPoint(
  Town* _7kaaTown
);

void drawBuildMarkerGridLines(
  const UserInterface::Rectangle buildMarker
);

void drawBuildModeHighlighting(
  const Coordinates::Rectangle& location,
  const UserInterface::Pixel screenCoordinates,
  const Coordinates::Rectangle& worldBounds
);

void drawButtonOverlay(
  UserInterface::Rectangle buttonCoordinates,
  std::string text
);

void drawFeedbackLink(
);

/**
 * Draw a builder icon for the firm if it has a builder.
 *
 * Also animate it if repair is currently in progress.
 *
 * @param firm A pointer to the Firm for which to draw the icon.
 */
void drawFirmBuilderIcon(
  const Firm* firm
);

void drawFirmFrame(
  Firm* firm,
  const int displayLayer
);

/**
 * Draw the hitbar for a Firm.
 *
 * @param firm The Firm for which to draw a hitbar.
 */
void drawFirmHitBar(
  const Firm* firm
);

/**
 * Draw a hitbar outline based on the owneship.
 *
 * @param isOwn Whether the hitbar's object is owned by the Nation to draw for.
 * @param x The pixel x-coordinate of the top-left of the hitbar.
 * @param y The pixel y-coordinate of the top-left of the hitbar.
 * @param width The pixel width of the hitbar.
 * @param height The pixel height of the hitbar.
 */
void drawHitbarOutline(
  const bool isOwn,
  const int x,
  const int y,
  const int width,
  const int height
);

void drawInnGuestCount(
  const short count,
  const int refreshFlag
);

void drawLoadMenuDeleteButton(
  Button3D& button,
  const int left,
  const int top
);

void drawMinimapLine(
  Coordinates::Point from,
  Coordinates::Point to,
  int effectFlag
);

void drawOutsideLeadershipIcon(
  const ::Unit* _7kaaUnit
);

void drawTownTrainingProgressBar(
  const Town* town
);

void drawWorldLine(
  Coordinates::Point from,
  Coordinates::Point to,
  int animatedFlag,
  int effectFlag
);

bool initialiseSnowLayer(
  SnowLayer& layer,
  const int level,
  const char animationSpeed,
  double slideSpeed
);

namespace Vga {

char* prepareBitmapBuffer(
  char* buffer,
  const UserInterface::Size& size
);

} // namespace UserInterface::Vga

void printAssasinationEstimate(
  const ::Spy* _7kaaSpy,
  const Firm* _7kaaFirm,
  ::Unit* target
);

UserInterface::Tooltip::Content cashTooltip(
  Nation* _7kaaNation
);

UserInterface::Tooltip::Content foodTooltip(
  Nation* _7kaaNation
);

void printBribeEstimate(
  const ::Spy* _7kaaSpy,
  Firm* _7kaaFirm,
  const char selectedWorkerId
);

void printHarbourShipCount(
  const FirmHarbor* _7kaaHarbour,
  const int refreshFlag
);

bool printAbsenceStatus(
  ::Unit *_7kaaUnit,
  const int top,
  const int refreshFlag
);

bool printLeadershipStatus(
  ::Unit *_7kaaUnit,
  const int top,
  const int refreshFlag
);

/** Yearly cost of one unit, or of a General if the ID is -1. */
int yearlyUnitCost(
  const int unitID
);

/** Yearly cost of all units of a type, or of all Generals if the ID is -1. */
int yearlyUnitExpense(
  const int unitID,
  const int unitCount
);

void printMilitaryReportCostHeadings(
);

void printMilitaryReportCostLine(
  const UserInterface::Rectangle rowArea,
  const int unitID,
  const int unitCount
);

void printMilitaryReportTotalCost(
  const UserInterface::Rectangle rowArea
);

void printVillagesReportTown(
  Town* _7kaaTown,
  const int top
);

void printVillagesReportTownHeadings(
  const int top
);

void printVillagesReportTownPopulations(
  const int top,
  const int villagers,
  const int peasants
);

void printVillagesReportUpperTotals(
  const int totalVillagers,
  const int totalPeasants,
  Nation* target7kaaNation
);

void printWarMachineInBuildingInformation(
  const Worker* _7kaaWorker
);

int printWarMachineInformation(
  const ::Unit* _7kaaUnit,
  const int refreshFlag
);

void printStealReportsEstimate(
  const ::Spy* _7kaaSpy,
  const char report
);

namespace Vga {

bool shouldDrawBuildingInformationPanel(
  const Firm* _7kaaFirm
);
bool shouldDrawBuildingInformationPanel(
  const Town* _7kaaTown
);

} // namespace Ambition::Vga

/**
 * Unlock a VgaBuf, overriding the usual buffer unlock steps as necessary.
 *
 * This is needed because sometimes unlocking a VgaBuf also causes a Vga flip
 * and we want to control when the flips occur.
 *
 * @param buffer The VgaBuf to unlock.
 */
void unlockBuffer(
  VgaBuf& buffer
);

namespace Vga {

std::string versionMismatchExtraMessage(
);

} // namespace Ambition::Vga

} // namespace Ambition
