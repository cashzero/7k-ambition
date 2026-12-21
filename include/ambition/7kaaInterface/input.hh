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
 * Header file for _7kaaAmbitionInterface::Input.
 */

#pragma once

class Firm;
class FirmCamp;
class FirmHarbor;
class GetA;
class SlideVBar;
class Spy;
class Town;
class Unit;
class UnitCaravan;
class VBrowseIF;


namespace _7kaaAmbitionInterface::Input {

enum class Action {
  Common_Cancel,
  Common_Confirm,
  Common_Reward,

  Speed_Decrease_Small,
  Speed_Decrease_Standard,
  Speed_Increase_Small,
  Speed_Increase_Standard,
  Speed_SetToUnlimited,
  Speed_TogglePause,

  Spy_Assassinate,
  Spy_Bribe,
  Spy_Capture,
  Spy_ChangeMission,
  Spy_Mobilise,
  Spy_Menu,
  Spy_StealReports,

  Town_Train_Builder,
  Town_Train_Soldier,
  Town_Train_Miner,
  Town_Train_Artisan,
  Town_Train_Researcher,
  Town_Train_Spy,

  Building_Mobilise_All,
};


enum class ReportType {
  KingdomKingdoms,
  KingdomDiplomaticLogs,
  VillagesTowns,
  VillagesFirms,
  EconomyIncomes,
  EconomyExpenses,
  TradeTraders,
  TradeFirms,
  MilitaryTroops,
  MilitaryUnits,
  TechnologyTechnologies,
  TechnologyGods,
  Espionage,
  Ranking,
  News,
};


void calculateBuildingLocation(
  const int baseX,
  const int baseY,
  int& output7kaaLocationX,
  int& output7kaaLocationY
);

unsigned int cancelKeyEvent(
);

unsigned int confirmKeyEvent(
);

bool detectBuildingMenu(
  char& menu,
  ::Spy* _7kaaSpy,
  const Firm* _7kaaFirm
);
bool detectBuildingMenu(
  char& menu,
  const ::Spy* _7kaaSpy,
  const Town* _7kaaTown
);

/** @return Whether the view went to the commander who left the Fort. */
bool detectAbsentCommanderClick(
  FirmCamp* _7kaaFort,
  const int top
);

bool detectCaravanBestRouteButton(
  UnitCaravan* _7kaaCaravan
);

void detectCaravanCloneButton(
  UnitCaravan* _7kaaCaravan
);

bool detectTradeReportCaravanCloneButton(
  VBrowseIF& caravanBrowser
);

bool detectClipboardKeys(
  GetA* textField
);

void detectDiscordClick(
);

void detectFeedbackLinkClick(
);

/**
 * Detect whether the locale selection button was clicked and then run the
 * locale selection screen.
 *
 * @return Whether anything was drawn to the screen and it needs to be redrawn.
 */
bool detectLocaleSelectClick(
);

/**
 * Detect whether the mode selection button was clicked and then run the mode
 * selection screen.
 *
 * @return Whether anything was drawn to the screen and it needs to be redrawn.
 */
bool detectModeSelectClick(
);

bool detectRallyButtonClick(
);

bool detectSailAll(
  FirmHarbor* _7kaaHarbour
);

/** @return Whether the mouse is over a reward button of the Military report. */
bool detectMilitaryReportRewardButtons(
);

void detectReportScroll(
  const ReportType reportType,
  VBrowseIF& browser,
  short& selectedRecordNumber
);

void detectSaveGameScroll(
  const int minimumRecordNumber,
  const int size,
  short& browseRecordNumber,
  short& browseTopRecordNumber,
  int& refreshFlag,
  SlideVBar& scrollBar
);

void detectScenarioScroll(
  const int minimumRecordNumber,
  const int size,
  int& browseRecordNumber,
  SlideVBar& scrollBar,
  SlideVBar& descriptionScrollBar,
  int& refreshFlag
);

bool detectSpeedChangeKeys(
  const unsigned int keyCode
);

bool detectSpyScroll(
  VBrowseIF& spyBrowser
);

bool detectTownScroll(
  VBrowseIF& raceBrowser
);

void detectTutorialScroll(
  const int minimumRecordNumber,
  const int size,
  int& browseRecordNumber,
  SlideVBar& scrollBar,
  SlideVBar& descriptionScrollBar,
  int& refreshFlag
);

bool detectUnitLeadershipStatusClick(
  ::Unit* _7kaaUnit
);

bool detectUnitListScroll(
  VBrowseIF& guestBrowser
);

/**
 * Detect whether the What's New button was clicked and then run the news
 * screen.
 *
 * @return Whether anything was drawn to the screen and it needs to be redrawn.
 */
bool detectWhatsNewClick(
);

bool detectWarAlertHudClick(
);

bool enterAssassinationConfirmationMenu(
);

bool enterStealReportConfirmationMenu(
  const int reportType
);

unsigned int getKeyEvent(
  const Action action
);

unsigned int getTrainingKeyEvent(
  const int _7kaaSkillIndex
);

void resetBuildingMenu(
);

void setOrClearRallyPoint(
  const short _7kaaX,
  const short _7kaaY
);

} // namespace _7kaaAmbitionInterface::Input

#ifndef _AMBITION_IMPLEMENTATION
/** Allow 7kaa to call using Ambition::*. */
namespace Ambition = _7kaaAmbitionInterface;
#endif
