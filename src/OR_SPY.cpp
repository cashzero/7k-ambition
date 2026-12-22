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

//Filename    : OR_SPY.CPP
//Description : Spy Report

#include "ambition/7kaaInterface/input.hh"
#include "ambition/7kaaInterface/report.hh"

#include <OFONT.h>
#include <OFIRMRES.h>
#include <ONATION.h>
#include <ORACERES.h>
#include <OIMGRES.h>
#include <OVBROWIF.h>
#include <OSPY.h>
#include <OINFO.h>
#include "gettext.h"

//------------- Define coordinations -----------//

#define SPY_BROWSE_X1 (ZOOM_X1+6)
#define SPY_BROWSE_Y1 (ZOOM_Y1+6)
#define SPY_BROWSE_X2 (ZOOM_X2-6)
#define SPY_BROWSE_Y2 (ZOOM_Y2-6)

//----------- Define static variables ----------//

static VBrowseIF browse_spy;

// The columns of the spy list, by which it can be sorted
enum { SPY_COLUMN_NAME=1, SPY_COLUMN_CLOAK, SPY_COLUMN_LOCATION, SPY_COLUMN_SKILL, SPY_COLUMN_LOYALTY, SPY_COLUMN_ACTION };

using Ambition::Input::ReportType;
using Ambition::Report::Order;

//----------- Define static functions ----------//

static void put_spy_rec(int recNo, int x, int y, int refreshFlag);
static int  spy_filter(int recNo=0);
static void	disp_total();
static void arrange_spy();
static const char* spy_location(Spy* spyPtr);
static Ambition::Report::Value spy_value(int spyRecno, int column);

//--------- Begin of function Info::disp_spy ---------//
//
void Info::disp_spy(int refreshFlag)
{
	arrange_spy();

	//------- Display the spy report -------//

	int x=SPY_BROWSE_X1+9;
	int y=SPY_BROWSE_Y1+4;

	vga_back.d3_panel_up(SPY_BROWSE_X1, SPY_BROWSE_Y1, SPY_BROWSE_X2, SPY_BROWSE_Y1+20 );

#if(defined(FRENCH))
	font_san.put( x	 , y, "Spy Name" );
	font_san.put( x+155, y, "Cloak" );
	font_san.put( x+205, y, "Location" );
	font_san.put( x+320, y, "Skill" );
	font_san.put( x+384, y, "Loyalty" );
	font_san.put( x+448, y, "Action" );
#else
	// German and US
	Ambition::Report::printHeading( ReportType::Espionage, SPY_COLUMN_NAME, Order::Ascending, x, y, x+report_col(155), _("Spy Name") );
	Ambition::Report::printHeading( ReportType::Espionage, SPY_COLUMN_CLOAK, Order::Ascending, x+report_col(155), y, x+report_col(205), _("Cloak") );
	Ambition::Report::printHeading( ReportType::Espionage, SPY_COLUMN_LOCATION, Order::Ascending, x+report_col(205), y, x+report_col(330), _("Location") );
	Ambition::Report::printHeading( ReportType::Espionage, SPY_COLUMN_SKILL, Order::Descending, x+report_col(330), y, x+report_col(370), _("Skill") );
	Ambition::Report::printHeading( ReportType::Espionage, SPY_COLUMN_LOYALTY, Order::Ascending, x+report_col(370), y, x+report_col(435), _("Loyalty") );
	Ambition::Report::printHeading( ReportType::Espionage, SPY_COLUMN_ACTION, Order::Ascending, x+report_col(435), y, SPY_BROWSE_X2-4, _("Action") );
#endif

	if( refreshFlag == INFO_REPAINT )
	{
		browse_spy.init( SPY_BROWSE_X1, SPY_BROWSE_Y1+22, SPY_BROWSE_X2, SPY_BROWSE_Y2-20,
								 0, 21, spy_filter(), put_spy_rec, 1 );

		browse_spy.open(browse_spy_recno);
	}
	else
	{
		browse_spy.paint();
		browse_spy.open(browse_spy_recno, spy_filter());
	}

	//--------- Display total ------------//

	disp_total();
}
//----------- End of function Info::disp_spy -----------//


//--------- Begin of function Info::detect_spy ---------//
//
void Info::detect_spy()
{
	arrange_spy();

	if( Ambition::Report::detectHeadings(ReportType::Espionage) )
		return;

	Ambition::Input::detectReportScroll(Ambition::Input::ReportType::Espionage, browse_spy, browse_spy_recno);

	//------- detect the spy browser -------//

	if( browse_spy.detect() )
	{
		browse_spy_recno = browse_spy.recno();

		if( browse_spy.double_click )
		{
			Spy* spyPtr = spy_array[ Ambition::Report::recordInRow(ReportType::Espionage, browse_spy_recno, spy_filter) ];
			int  xLoc, yLoc;

			if( spyPtr->get_loc(xLoc, yLoc) )
				world.go_loc( xLoc, yLoc, 1 );
		}
	}
}
//----------- End of function Info::detect_spy -----------//


//-------- Begin of static function disp_total --------//

static void disp_total()
{
	int x = SPY_BROWSE_X1+9;
	int y = SPY_BROWSE_Y2-16;

	vga_back.d3_panel_up(SPY_BROWSE_X1, SPY_BROWSE_Y2-18, SPY_BROWSE_X2, SPY_BROWSE_Y2 );

	String str;

	snprintf( str, MAX_STR_LEN+1, _( "Total Spies: %s"), misc.format(browse_spy.total_rec()) );

	font_san.put( x, y, str );
}
//----------- End of static function disp_total -----------//


//-------- Begin of static function spy_filter --------//
//
// This function has dual purpose :
//
// 1. when <int> recNo is not given :
//    - return the total no. of firms of this nation
//
// 2. when <int> recNo is given :
//    - return the firm recno in firm_array of the given recno.
//
static int spy_filter(int recNo)
{
	int  totalSpy = spy_array.size();
	int  spyCount=0;
	Spy* spyPtr;

	for( int spyRecno=1 ; spyRecno<=totalSpy ; spyRecno++ )
	{
		if( spy_array.is_deleted(spyRecno) )
			continue;

		spyPtr = spy_array[spyRecno];

		if( spyPtr->true_nation_recno==info.viewing_nation_recno )
			spyCount++;

		if( recNo && spyCount==recNo )
			return spyRecno;
	}

	err_when( recNo );   // the recNo is not found, it is out of range

	return spyCount;
}
//----------- End of static function spy_filter -----------//


//-------- Begin of static function put_spy_rec --------//
//
static void put_spy_rec(int recNo, int x, int y, int refreshFlag)
{
	int  spyRecno = Ambition::Report::recordInRow(ReportType::Espionage, recNo, spy_filter);
	Spy* spyPtr   = spy_array[spyRecno];

	x+=3;
	y+=5;

	//------ display rank/skill icon -------//

	int 	 cloakedRankId  = spyPtr->cloaked_rank_id();
	int 	 cloakedSkillId = spyPtr->cloaked_skill_id();
	String str;

	switch( cloakedRankId )
	{
		case RANK_KING:
			str = "U_KING";
			break;

		case RANK_GENERAL:
			str = "U_GENE";
			break;

		case RANK_SOLDIER:
			if( cloakedSkillId )
			{
				str  = "U_";
				str += Skill::skill_code_array[cloakedSkillId-1];
			}
			else
			{
				str = "";
			}
			break;
	}

	if( str.len() > 0 )
		image_icon.put_back(x, y+1, str);

	//------ display race icon -------------//

	vga_back.put_bitmap( x+13, y-4, race_res[spyPtr->race_id]->icon_bitmap_ptr );

	//----------- display name -----------//

	font_san.put( x+39, y, race_res[spyPtr->race_id]->get_name(spyPtr->name_id), 0, x+report_col(155)+15 );

	//------- display cloaked nation color ------//

	int tx = x+report_col(155)+15;

	if( spyPtr->cloaked_nation_recno==0 )		// independent nation
	{
		vga_back.bar( tx, y, tx+12, y+12, V_WHITE );
		vga_back.rect( tx, y, tx+12, y+12, 1, VGA_GRAY+8 );
	}
	else
	{
		nation_array[spyPtr->cloaked_nation_recno]->disp_nation_color(tx, y+2);
	}

	//---------- display other info ----------//

	font_san.put( x+report_col(205), y, spy_location(spyPtr) );

	font_san.put( x+report_col(330)+5, y, spyPtr->spy_skill );
	font_san.put( x+report_col(370)+15, y, spyPtr->spy_loyalty );
	font_san.put( x+report_col(435), y, spyPtr->action_str() );
}
//----------- End of static function put_spy_rec -----------//


//-------- Begin of static function arrange_spy --------//
//
static void arrange_spy()
{
	Ambition::Report::arrange( ReportType::Espionage, browse_spy, info.browse_spy_recno, spy_filter(), spy_filter, spy_value );
}
//----------- End of static function arrange_spy -----------//


//-------- Begin of static function spy_location --------//
//
// Return the kind of building, the town or the unit the spy is in.
//
static const char* spy_location(Spy* spyPtr)
{
	switch( spyPtr->spy_place )
	{
		case SPY_FIRM:
			return _(firm_res[firm_array[spyPtr->spy_place_para]->firm_id]->name);

		case SPY_TOWN:
			return town_array[spyPtr->spy_place_para]->town_name();

		case SPY_MOBILE:
		{
			Unit* unitPtr = unit_array[spyPtr->spy_place_para];

			switch( unitPtr->unit_mode )
			{
				case UNIT_MODE_CONSTRUCT:
					return _(firm_res[firm_array[unitPtr->unit_mode_para]->firm_id]->name);

				case UNIT_MODE_ON_SHIP:
					return _("On Ship");

				default:
					return _("Mobile");
			}
		}

		default:
			return "";
	}
}
//----------- End of static function spy_location -----------//


//-------- Begin of static function spy_value --------//
//
// Return what the spy list is sorted by when it is sorted by the column.
//
static Ambition::Report::Value spy_value(int spyRecno, int column)
{
	Spy* spyPtr = spy_array[spyRecno];

	switch( column )
	{
		case SPY_COLUMN_CLOAK:
			return spyPtr->cloaked_nation_recno;

		case SPY_COLUMN_LOCATION:
			return spy_location(spyPtr);

		case SPY_COLUMN_SKILL:
			return spyPtr->spy_skill;

		case SPY_COLUMN_LOYALTY:
			return spyPtr->spy_loyalty;

		case SPY_COLUMN_ACTION:
			return spyPtr->action_str();

		default:
			return race_res[spyPtr->race_id]->get_name(spyPtr->name_id);
	}
}
//----------- End of static function spy_value -----------//
