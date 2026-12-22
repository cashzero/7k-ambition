/*
 * Seven Kingdoms: Ancient Adversaries
 *
 * Copyright 1997,1998 Enlight Software Ltd.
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
 *
 */

//Filename    : OINFOMIL.CPP
//Description : Economy information screen

#include "ambition/7kaaInterface/config.hh"
#include "ambition/7kaaInterface/draw.hh"
#include "ambition/7kaaInterface/input.hh"
#include "ambition/7kaaInterface/report.hh"

#include "OFIRM.h"
#include "OFIRMA.h"
#include <OFONT.h>
#include <OUNITRES.h>
#include <OVBROWIF.h>
#include <ONATION.h>
#include <OUNIT.h>
#include <OINFO.h>
#include "gettext.h"

//------------- Define coordinations -----------//

#define TROOP_BROWSE_X1 (ZOOM_X1+6)
#define TROOP_BROWSE_Y1 (ZOOM_Y1+6)
#define TROOP_BROWSE_X2 (ZOOM_X2-6)
#define TROOP_BROWSE_Y2 (TROOP_BROWSE_Y1+report_row(240))

#define UNIT_BROWSE_X1 (ZOOM_X1+6)
#define UNIT_BROWSE_Y1 (TROOP_BROWSE_Y2+6)
#define UNIT_BROWSE_X2 (ZOOM_X2-6)
#define UNIT_BROWSE_Y2 (ZOOM_Y2-6)

//----------- Define static variables ----------//

static VBrowseIF browse_troop;
static VBrowseIF browse_unit;

// The columns of the commander list, by which it can be sorted
enum { TROOP_COLUMN_NAME=1, TROOP_COLUMN_LEADERSHIP, TROOP_COLUMN_LOYALTY, TROOP_COLUMN_HIT_POINTS, TROOP_COLUMN_SOLDIERS, TROOP_COLUMN_STATUS };

using Ambition::Input::ReportType;
using Ambition::Report::Order;

//----------- Define static functions ----------//

static void put_troop_rec(int recNo, int x, int y, int refreshFlag);
static void put_unit_rec(int recNo, int x, int y, int refreshFlag);
static int  troop_filter(int recNo=0);
static int  unit_filter(int recNo=0);
static void	disp_troop_total();
static void disp_unit_total();
static void put_heading(char justify, int x1, int y1, int x2, int y2, const char *textPtr);
static void put_sort_heading(int column, Order firstOrder, char justify, int x1, int y1, int x2, int y2, const char *textPtr);
static void arrange_troop();
static void arrange_unit();
static const char* troop_status(Unit* unitPtr);
static Ambition::Report::Value troop_value(int unitRecno, int column);
static Ambition::Report::Value unit_value(int unitId, int column);

#define J_L Font::LEFT_JUSTIFY
#define J_C Font::CENTER_JUSTIFY
#define J_R Font::RIGHT_JUSTIFY

//--------- Begin of function Info::disp_military ---------//
//
void Info::disp_military(int refreshFlag)
{
	arrange_troop();
	arrange_unit();

	//------- Display the Troop report -------//

	int x=TROOP_BROWSE_X1+9;
	int y=TROOP_BROWSE_Y1+4;

	vga_back.d3_panel_up(TROOP_BROWSE_X1, TROOP_BROWSE_Y1, TROOP_BROWSE_X2, TROOP_BROWSE_Y1+33 );

	#if(defined(FRENCH))
		font_san.put( x	 , y+7 , "Commander" );
		font_san.put( x+170, y+7,  "Leadership" );
		font_san.put( x+275, y+7,  "Loyalty" );
		font_san.put( x+350, y,    "Points" );
		font_san.put( x+350, y+13, "de vie" );
		font_san.put( x+410, y+7,  "Garnison" );
		font_san.put( x+480, y+7, "Status" );
	#elif(defined(GERMAN))
		font_san.put( x	 , y+7 , "Commander" );
		font_san.put( x+210, y+7 , "Leadership" );
		font_san.put( x+275, y+7 , "Loyalty" );
		font_san.put( x+342, y+7 , "Hit Points" );
		font_san.put( x+406, y   , "Commanded" );
		font_san.put( x+415, y+13, "Soldiers" );
		font_san.put( x+485, y+7 , "Status" );
	#else
		put_sort_heading( TROOP_COLUMN_NAME, Order::Ascending, J_L, x    , y, x+report_col(200), y+29, _("Commander") );
		put_sort_heading( TROOP_COLUMN_LEADERSHIP, Order::Descending, J_C, x+report_col(200), y, x+report_col(285), y+29, _("Leadership") );
		// the button to reward all generals takes the lower half of the heading
		int rewardAll = Ambition::Draw::militaryReportRewardAllButton( x+report_col(285)+26, y+11 );
		put_heading( J_L, x+report_col(285), rewardAll ? y-12 : y, x+report_col(342), y+29, _("Loyalty") );
		Ambition::Report::makeHeadingSort( ReportType::MilitaryTroops, TROOP_COLUMN_LOYALTY, Order::Ascending, J_L, x+report_col(285), rewardAll ? y-3 : y, x+report_col(342), rewardAll ? y+9 : y+29, _("Loyalty") );
		put_sort_heading( TROOP_COLUMN_HIT_POINTS, Order::Ascending, J_C, x+report_col(342), y, x+report_col(406), y+29, _("Hit Points") );
		put_sort_heading( TROOP_COLUMN_SOLDIERS, Order::Descending, J_C, x+report_col(406), y, x+report_col(490), y+29, _("Commanded Soldiers") );
		put_sort_heading( TROOP_COLUMN_STATUS, Order::Ascending, J_R, x+report_col(490), y, TROOP_BROWSE_X2-20, y+29, _("Status") );
	#endif

	if( refreshFlag == INFO_REPAINT )
	{
		browse_troop.init( TROOP_BROWSE_X1, TROOP_BROWSE_Y1+35, TROOP_BROWSE_X2, TROOP_BROWSE_Y2-20,
								 0, 22, troop_filter(), put_troop_rec, 1 );

		browse_troop.open(browse_troop_recno);
	}
	else
	{
		browse_troop.paint();
		browse_troop.open(browse_troop_recno, troop_filter());
	}

	disp_troop_total();

	//------- Display the unit report -------//

	x=UNIT_BROWSE_X1+9;
	y=UNIT_BROWSE_Y1+4;

	vga_back.d3_panel_up(UNIT_BROWSE_X1, UNIT_BROWSE_Y1, UNIT_BROWSE_X2, UNIT_BROWSE_Y1+20 );

	Ambition::Report::printHeading( ReportType::MilitaryUnits, Ambition::Report::MilitaryUnitColumn::Type, Order::Ascending, x, y, x+report_col(171)-1, _("Unit Type") );
	Ambition::Report::printHeading( ReportType::MilitaryUnits, Ambition::Report::MilitaryUnitColumn::Count, Order::Descending, x+report_col(300), y, x+report_col(381)-1, _("No. of Units") );

	Ambition::Draw::militaryReportCostHeadings();

	if( refreshFlag == INFO_REPAINT )
	{
		browse_unit.init( UNIT_BROWSE_X1, UNIT_BROWSE_Y1+22, UNIT_BROWSE_X2, UNIT_BROWSE_Y2-20,
								0, 16, unit_filter(), put_unit_rec, 1 );

		browse_unit.open(browse_unit_recno);
	}
	else
	{
		browse_unit.paint();
		browse_unit.open(browse_unit_recno, unit_filter());
	}

	disp_unit_total();
}
//----------- End of function Info::disp_military -----------//


//--------- Begin of function Info::detect_military ---------//
//
void Info::detect_military()
{
	arrange_troop();
	arrange_unit();

	Ambition::Input::detectReportScroll(Ambition::Input::ReportType::MilitaryTroops, browse_troop, browse_troop_recno);

	//------- detect the troop report -------//

	bool onRewardButton = Ambition::Input::detectMilitaryReportRewardButtons();		// one of them is over a heading

	if( !onRewardButton && (Ambition::Report::detectHeadings(ReportType::MilitaryTroops) || Ambition::Report::detectHeadings(ReportType::MilitaryUnits)) )
		return;

	if( !onRewardButton && browse_troop.detect() )
	{
		browse_troop_recno = browse_troop.recno();

		if( browse_troop.double_click )
		{
			Unit* unitPtr = unit_array[ Ambition::Report::recordInRow(ReportType::MilitaryTroops, browse_troop_recno, troop_filter) ];
			short xLoc, yLoc;

			if( unitPtr->get_cur_loc(xLoc, yLoc) )
			{
				world.go_loc(xLoc, yLoc, 1);
			}
		}
	}

	Ambition::Input::detectReportScroll(Ambition::Input::ReportType::MilitaryUnits, browse_unit, browse_unit_recno);

	//------- detect the unit report -------//

	if( browse_unit.detect() )
	{
		browse_unit_recno = browse_unit.recno();
	}
}
//----------- End of function Info::detect_military -----------//


//-------- Begin of static function disp_troop_total --------//

static void disp_troop_total()
{
	//---- count the total no. of soldiers ----//

	Unit* unitPtr;
	int   totalSoldier=0, totalCommandedSoldier=0;

	int i;
	for( i=unit_array.size() ; i>0 ; i-- )
	{
		if( unit_array.is_deleted(i) )
			continue;

		unitPtr = unit_array[i];

		if( unitPtr->nation_recno != info.viewing_nation_recno )
			continue;

		if( unitPtr->skill.skill_id != SKILL_LEADING )
			continue;

		if( unitPtr->rank_id > RANK_SOLDIER )
			totalCommandedSoldier += unitPtr->commanded_soldier_count();
		else if( !unitPtr->leader_unit_recno )
			totalSoldier++;
	}
	totalSoldier += totalCommandedSoldier;

	Nation* viewingNation = nation_array[info.viewing_nation_recno];

	for( i=viewingNation->ai_camp_count-1 ; i>=0 ; i-- )
	{
		totalSoldier += firm_array[ viewingNation->ai_camp_array[i] ]->worker_count;
	}

	//--------- paint the area ----------//

	int x=TROOP_BROWSE_X1+9;
	int y=TROOP_BROWSE_Y2-16;

	vga_back.d3_panel_up(TROOP_BROWSE_X1, TROOP_BROWSE_Y2-18, TROOP_BROWSE_X2, TROOP_BROWSE_Y2 );

	//------ display commander count ------//

	String str;

	snprintf( str, MAX_STR_LEN+1, _("Total Commanders: %s"), misc.format(browse_troop.total_rec()) );

	font_san.put( x, y, str );

	//------ display soldiers under command count ------//

	snprintf( str, MAX_STR_LEN+1, _("Total Soldiers Under Command: %s"), misc.format(totalCommandedSoldier) );

	font_san.put( x+report_col(160), y, str );

	//------ display soldiers count ------//

	snprintf( str, MAX_STR_LEN+1, _("Total Soldiers: %s"), misc.format(totalSoldier) );

#if(defined(FRENCH))
	font_san.put( x+396, y, str );
#else
	font_san.put( x+report_col(410), y, str );
#endif
}
//----------- End of static function disp_troop_total -----------//


//-------- Begin of static function disp_unit_total --------//

static void disp_unit_total()
{
	int totalUnitCount=0, totalUnitCost=0;

	UnitInfo* unitInfo;

	for( int unitId=1 ; unitId<=MAX_UNIT_TYPE ; unitId++ )
	{
		unitInfo = unit_res[unitId];

		int unitCount    = unitInfo->nation_unit_count_array[info.viewing_nation_recno-1];
		int generalCount = unitInfo->nation_general_count_array[info.viewing_nation_recno-1];

		totalUnitCount += unitCount;

		if( unitInfo->race_id )
		{
			totalUnitCost += generalCount * GENERAL_YEAR_SALARY;
			totalUnitCost += (unitCount-generalCount) * SOLDIER_YEAR_SALARY;
		}
		else
			totalUnitCost += unitCount * unitInfo->year_cost;
	}


	//--------- paint the area ----------//

	int x=UNIT_BROWSE_X1+9;
	int y=UNIT_BROWSE_Y2-16;

	vga_back.d3_panel_up(UNIT_BROWSE_X1, UNIT_BROWSE_Y2-18, UNIT_BROWSE_X2, UNIT_BROWSE_Y2 );

	String str;

	snprintf( str, MAX_STR_LEN+1, _("Total Units: %s"), misc.format(totalUnitCount) );

	font_san.put( x, y, str );

	/* The `totalUnitCost` calculated above is incorrect for a number of reasons,
		so we do not pass it and will recalculate it. */
	Ambition::Draw::militaryReportTotalCost(y, 16);
}
//----------- End of static function disp_unit_total -----------//


//-------- Begin of static function troop_filter --------//
//
// This function has dual purpose :
//
// 1. when <int> recNo is not given :
//    - return the total no. of firms of this nation
//
// 2. when <int> recNo is given :
//    - return the firm recno in firm_array of the given recno.
//
static int troop_filter(int recNo)
{
	int   i, unitCount=0, totalUnit=unit_array.size();
	Unit* unitPtr;

	for( i=1 ; i<=totalUnit ; i++ )
	{
		if( unit_array.is_deleted(i) )
			continue;

		unitPtr = unit_array[i];

		if( unitPtr->nation_recno == info.viewing_nation_recno &&
			 (unitPtr->rank_id==RANK_GENERAL || unitPtr->rank_id==RANK_KING) )
		{
			unitCount++;
		}

		if( recNo && unitCount==recNo )
			return i;
	}

	err_when( recNo );   // the recNo is not found, it is out of range

	return unitCount;
}
//----------- End of static function troop_filter -----------//


//-------- Begin of static function put_troop_rec --------//
//
static void put_troop_rec(int recNo, int x, int y, int refreshFlag)
{
	int   unitRecno = Ambition::Report::recordInRow(ReportType::MilitaryTroops, recNo, troop_filter);
	Unit* unitPtr   = unit_array[unitRecno];

	//---------- display bitmap ----------//

	x+=3;
	y+=3;

	vga_back.put_bitmap( x, y-2, unit_res[unitPtr->unit_id]->get_small_icon_ptr(unitPtr->rank_id) );

	//-------- display name & team size -------//

	y+=2;

	font_san.put( x+28 , y, unitPtr->unit_name(), 0, x+report_col_centred(223, 200, 285) );
	font_san.put( x+report_col_centred(240, 200, 285), y, unitPtr->skill.get_skill(SKILL_LEADING) );

	if( unitPtr->rank_id != RANK_KING )
	{
		// leave room for the button before the hit points
		int loyaltyX = x+report_col(285)+(Ambition::Config::enhancementsAvailable() ? 2 : 10);
		font_san.put( loyaltyX, y, unitPtr->loyalty );
		Ambition::Draw::militaryReportRewardButton( unitPtr, loyaltyX+24, y );
	}

	//--------- display hit points -----------//

	String str;

	str  = (int) unitPtr->hit_points;
	str += "/";
	str += unitPtr->max_hit_points;

	font_san.put( x+report_col_centred(352, 342, 406), y, str );

	//---- display the no. of soldiers led by this general ---//

	int soldierX = x+report_col_centred(445, 406, 490);
	font_san.put( soldierX, y, unitPtr->commanded_soldier_count() );

	//---- display the status of the general ----//

	const char* statusStr = troop_status(unitPtr);

#if(defined(FRENCH))
	font_san.put( x+470, y, statusStr );
#else
	// German and US: under the right-aligned heading.  Long translations start
	// further left, to end before the scroll bar.
	int statusX = MIN( TROOP_BROWSE_X2-68, browse_troop.ix2-font_san.text_width(statusStr) );
	font_san.put( MAX(statusX, soldierX+15), y, statusStr, 0, browse_troop.ix2 );
#endif
}
//----------- End of static function put_troop_rec -----------//


//-------- Begin of static function unit_filter --------//
//
// This function has dual purpose :
//
// 1. when <int> recNo is not given :
//    - return the total no. of firms of this nation
//
// 2. when <int> recNo is given :
//    - return the firm recno in firm_array of the given recno.
//
static int unit_filter(int recNo)
{
	int 		 unitTypeCount=0;
	UnitInfo* unitInfo;

	//------- count human units -------//

	Nation* nationPtr = nation_array[info.viewing_nation_recno];

	unitTypeCount++;

	if( recNo && unitTypeCount==recNo )
		return -1;

	//------- count non-human unit types -------//

	for( int unitId=1 ; unitId<=MAX_UNIT_TYPE ; unitId++ )
	{
		unitInfo = unit_res[unitId];

		//---- if this is not a human unit -----//

		if( !unitInfo->race_id &&
			 unitInfo->nation_unit_count_array[info.viewing_nation_recno-1] > 0 )
		{
			unitTypeCount++;
		}

		if( recNo && unitTypeCount==recNo )
			return unitId;
	}

	err_when( recNo );   // the recNo is not found, it is out of range

	return unitTypeCount;
}
//----------- End of static function unit_filter -----------//


//-------- Begin of static function put_unit_rec --------//
//
static void put_unit_rec(int recNo, int x, int y, int refreshFlag)
{
	int   	 unitCount;
	const char* 	 str;
	UnitInfo* unitInfo;
	Nation* nationPtr = nation_array[info.viewing_nation_recno];
	int rc = Ambition::Report::recordInRow(ReportType::MilitaryUnits, recNo, unit_filter);

	switch( rc )
	{
		//------- count human units -------//

		case -1:
			str		  = _("Human General");
			unitCount  = nationPtr->total_general_count;
			break;

		default:
			unitInfo   = unit_res[rc];
			str 		  = _(unitInfo->name);
			unitCount  = unitInfo->nation_unit_count_array[ info.viewing_nation_recno-1 ];
	}

	//---------- display info --------//

	x+=3;
	y+=3;

	font_san.put( x   , y, str );
	font_san.put( x+report_col(300)+20, y, misc.format(unitCount,1) );

	Ambition::Draw::militaryReportCostLine(y, 16, rc, unitCount);
}
//----------- End of static function put_unit_rec -----------//


//-------- Begin of static function put_heading --------//
//
static void put_heading(char justify, int x1, int y1, int x2, int y2, const char *textPtr)
{
	int dispLines=0;
	int totalLines=0;
	font_san.count_line(x1,y1,x2,y2,textPtr,0,dispLines,totalLines);
	if( dispLines > 1 )
		font_san.put_paragraph(x1,y1,x2,y2,textPtr,0,1,1,justify);
	else if( y1+7<y2 )
		font_san.put_paragraph(x1,y1+7,x2,y2,textPtr,0,1,1,justify);
}
//----------- End of static function put_heading -----------//


//-------- Begin of static function put_sort_heading --------//
//
// Display a heading, which sorts the list by its column when it is clicked.
//
static void put_sort_heading(int column, Order firstOrder, char justify, int x1, int y1, int x2, int y2, const char *textPtr)
{
	put_heading(justify, x1, y1, x2, y2, textPtr);
	Ambition::Report::makeHeadingSort(ReportType::MilitaryTroops, column, firstOrder, justify, x1, y1, x2, y2, textPtr);
}
//----------- End of static function put_sort_heading -----------//


//-------- Begin of static function arrange_troop --------//
//
static void arrange_troop()
{
	Ambition::Report::arrange( ReportType::MilitaryTroops, browse_troop, info.browse_troop_recno, troop_filter(), troop_filter, troop_value );
}
//----------- End of static function arrange_troop -----------//


//-------- Begin of static function arrange_unit --------//
//
static void arrange_unit()
{
	Ambition::Report::arrange( ReportType::MilitaryUnits, browse_unit, info.browse_unit_recno, unit_filter(), unit_filter, unit_value );
}
//----------- End of static function arrange_unit -----------//


//-------- Begin of static function troop_status --------//
//
// Return where the general is.
//
static const char* troop_status(Unit* unitPtr)
{
	if( unitPtr->unit_mode == UNIT_MODE_OVERSEE )
	{
		int firmId = firm_array[ unitPtr->unit_mode_para ]->firm_id;

		err_when( firmId != FIRM_CAMP && firmId != FIRM_BASE );

		return firmId == FIRM_CAMP ? _("In Fort") : _("In Seat");
	}

	if( unitPtr->unit_mode == UNIT_MODE_ON_SHIP )
		return _("On Ship");

	return _("Mobile");
}
//----------- End of static function troop_status -----------//


//-------- Begin of static function troop_value --------//
//
// Return what the commander list is sorted by when it is sorted by the column.
//
static Ambition::Report::Value troop_value(int unitRecno, int column)
{
	Unit* unitPtr = unit_array[unitRecno];

	switch( column )
	{
		case TROOP_COLUMN_LEADERSHIP:
			return unitPtr->skill.get_skill(SKILL_LEADING);

		case TROOP_COLUMN_LOYALTY:			// the king has none, and comes after all generals
			return unitPtr->rank_id == RANK_KING ? 1000 : (int) unitPtr->loyalty;

		case TROOP_COLUMN_HIT_POINTS:
			return unitPtr->hit_points;

		case TROOP_COLUMN_SOLDIERS:
			return unitPtr->commanded_soldier_count();

		case TROOP_COLUMN_STATUS:
			return troop_status(unitPtr);

		default:
			return unitPtr->unit_name();
	}
}
//----------- End of static function troop_value -----------//


//-------- Begin of static function unit_value --------//
//
// Return what the unit list is sorted by when it is sorted by the column.
//
// <int> unitId - -1 for human generals, refer to unit_filter()
//
static Ambition::Report::Value unit_value(int unitId, int column)
{
	namespace Column = Ambition::Report::MilitaryUnitColumn;

	int unitCount = unitId == -1 ?
		(int) nation_array[info.viewing_nation_recno]->total_general_count :
		(int) unit_res[unitId]->nation_unit_count_array[info.viewing_nation_recno-1];

	switch( column )
	{
		case Column::Count:
			return unitCount;

		case Column::UnitCost:
			return Ambition::Report::unitCost(unitId);

		case Column::YearlyExpense:
			return Ambition::Report::unitExpense(unitId, unitCount);

		default:
			return unitId == -1 ? _("Human General") : _(unit_res[unitId]->name);
	}
}
//----------- End of static function unit_value -----------//
