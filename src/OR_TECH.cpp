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

//Filename    : OR_TECH.CPP
//Description : Technology Report

#include "ambition/7kaaInterface/input.hh"
#include "ambition/7kaaInterface/report.hh"

#include <vga_util.h>
#include <OFONT.h>
#include <OIMGRES.h>
#include <OVBROWIF.h>
#include <OTECHRES.h>
#include <ORACERES.h>
#include <ONATION.h>
#include <OU_GOD.h>
#include <OINFO.h>
#include "gettext.h"

//------------- Define coordinations -----------//

#define TECH_BROWSE_X1 (ZOOM_X1+6)
#define TECH_BROWSE_Y1 (ZOOM_Y1+6)
#define TECH_BROWSE_X2 (ZOOM_X2-6)
#define TECH_BROWSE_Y2 (TECH_BROWSE_Y1+report_row(220))

// A wider report fits more scrolls on a line, so this keeps its height.
#define SCROLL_X1 (ZOOM_X1+6)
#define SCROLL_Y1 (TECH_BROWSE_Y2+6)
#define SCROLL_X2 (ZOOM_X2-6)
#define SCROLL_Y2 (SCROLL_Y1+80)

#define GOD_BROWSE_X1 (ZOOM_X1+6)
#define GOD_BROWSE_Y1 (SCROLL_Y2+6)
#define GOD_BROWSE_X2 (ZOOM_X2-6)
#define GOD_BROWSE_Y2 (ZOOM_Y2-6)

//----------- Define static variables ----------//

static VBrowseIF browse_tech, browse_god;

// The columns of the lists, by which they can be sorted
enum { TECH_COLUMN_NAME=1, TECH_COLUMN_PRESENT, TECH_COLUMN_RESEARCHING, TECH_COLUMN_PROGRESS, TECH_COLUMN_TOWERS };
enum { GOD_COLUMN_NAME=1, GOD_COLUMN_HIT_POINTS };

using Ambition::Input::ReportType;
using Ambition::Report::Order;

//----------- Define static functions ----------//

static int  tech_filter(int recNo=0);
static int  god_filter(int recNo=0);
static void put_tech_rec(int recNo, int x, int y, int refreshFlag);
static void put_god_rec(int recNo, int x, int y, int refreshFlag);
static void disp_owned_scroll();
static void disp_scroll(int x, int y, int raceId);
static void put_heading(char justify, int x1, int y1, int x2, int y2, const char *textPtr);
static void put_sort_heading(int column, Order firstOrder, char justify, int x1, int y1, int x2, int y2, const char *textPtr);
static void arrange_tech();
static void arrange_god();
static Ambition::Report::Value tech_value(int techId, int column);
static Ambition::Report::Value god_value(int unitRecno, int column);

#define J_L Font::LEFT_JUSTIFY
#define J_C Font::CENTER_JUSTIFY
#define J_R Font::RIGHT_JUSTIFY

//--------- Begin of function Info::disp_tech ---------//
//
void Info::disp_tech(int refreshFlag)
{
	arrange_tech();
	arrange_god();

	//-------- display the technology browser ---------//

	int x=TECH_BROWSE_X1+9;
	int y=TECH_BROWSE_Y1+4;

	vga_back.d3_panel_up(TECH_BROWSE_X1, TECH_BROWSE_Y1, TECH_BROWSE_X2, TECH_BROWSE_Y1+32 );

	put_sort_heading( TECH_COLUMN_NAME, Order::Ascending, J_L, x, y, x+report_col(160), y+29, _("Technology") );

#if(defined(SPANISH))
	font_san.put( x+160, y   , "Version" );
	font_san.put( x+160, y+13, "Present");

	font_san.put( x+245, y   , "Version" );
	font_san.put( x+230, y+13, "Researching");

	font_san.put( x+320, y+7, "Research Progress" );

	font_san.put( x+460, y   , "Tower of" );
	font_san.put( x+468, y+13, "Science" );
#elif(defined(FRENCH))
	font_san.put( x+160, y   , "Catégorie" );
	font_san.put( x+160, y+13, "Actuelle" );

	font_san.put( x+230, y   , "Catégorie" );
	font_san.put( x+230, y+13, "Recherchée" );

	font_san.put( x+320, y,    "Etat de la" );
	font_san.put( x+320, y+13, "Recherche");

	font_san.put( x+460, y   , "Tour du" );
	font_san.put( x+462, y+13, "Savoir" );
#else
	// German and US
	put_sort_heading( TECH_COLUMN_PRESENT, Order::Descending, J_L, x+report_col(160), y, x+report_col(230), y+29, _("Present Version") );
	put_sort_heading( TECH_COLUMN_RESEARCHING, Order::Descending, J_L, x+report_col(230), y, x+report_col(320), y+29, _("Researching Version") );
	put_sort_heading( TECH_COLUMN_PROGRESS, Order::Descending, J_L, x+report_col(320), y, x+report_col(460), y+29, _("Research Progress") );
	put_sort_heading( TECH_COLUMN_TOWERS, Order::Descending, J_L, x+report_col(460), y, TECH_BROWSE_X2-20, y+29, _("Tower of Science") );
#endif

	if( refreshFlag == INFO_REPAINT )
	{
		browse_tech.init( TECH_BROWSE_X1, TECH_BROWSE_Y1+34, TECH_BROWSE_X2, TECH_BROWSE_Y2,
								0, 22, tech_filter(), put_tech_rec, 1 );

		browse_tech.open(browse_tech_recno);
	}
	else
	{
		browse_tech.paint();
		browse_tech.open(browse_tech_recno, tech_filter());
	}

	//----- display the list of acquired scrolls of power ----//

	disp_owned_scroll();

	//-------- display the god unit browser ---------//

	x=GOD_BROWSE_X1+9;
	y=GOD_BROWSE_Y1+4;

	vga_back.d3_panel_up(GOD_BROWSE_X1, GOD_BROWSE_Y1, GOD_BROWSE_X2, GOD_BROWSE_Y1+20 );

	Ambition::Report::printHeading( ReportType::TechnologyGods, GOD_COLUMN_NAME, Order::Ascending, x, y, x+report_col(300), _("Greater Being") );
	Ambition::Report::printHeading( ReportType::TechnologyGods, GOD_COLUMN_HIT_POINTS, Order::Ascending, x+report_col(300), y, GOD_BROWSE_X2-4, _("Hit Points") );

	if( refreshFlag == INFO_REPAINT )
	{
		browse_god.init( GOD_BROWSE_X1, GOD_BROWSE_Y1+22, GOD_BROWSE_X2, GOD_BROWSE_Y2,
							  0, 22, god_filter(), put_god_rec, 1 );

		browse_god.open(browse_god_recno);
	}
	else
	{
		browse_god.paint();
		browse_god.open(browse_god_recno, god_filter());
	}
}
//----------- End of function Info::disp_tech -----------//


//--------- Begin of function Info::detect_tech ---------//
//
void Info::detect_tech()
{
	arrange_tech();
	arrange_god();

	if( Ambition::Report::detectHeadings(ReportType::TechnologyTechnologies) || Ambition::Report::detectHeadings(ReportType::TechnologyGods) )
		return;

	Ambition::Input::detectReportScroll(Ambition::Input::ReportType::TechnologyTechnologies, browse_tech, browse_tech_recno);

	if( browse_tech.detect() )
		browse_tech_recno = browse_tech.recno();

	Ambition::Input::detectReportScroll(Ambition::Input::ReportType::TechnologyGods, browse_god, browse_god_recno);

	if( browse_god.detect() )
	{
		browse_god_recno = browse_god.recno();

		if( browse_god.double_click )
		{
			Unit* unitPtr = unit_array[ Ambition::Report::recordInRow(ReportType::TechnologyGods, browse_god.recno(), god_filter) ];

			world.go_loc( unitPtr->next_x_loc(), unitPtr->next_y_loc(), 1 );
		}
	}
}
//----------- End of function Info::detect_tech -----------//


//-------- Begin of static function tech_filter --------//
//
// This function has dual purpose :
//
// 1. when <int> recNo is not given :
//    - return the total no. of firms of this nation
//
// 2. when <int> recNo is given :
//    - return the firm recno in firm_array of the given recno.
//
static int tech_filter(int recNo)
{
	int 		 techCount=0;
	TechInfo* techInfo;

	for( int techId=tech_res.tech_count ; techId>0 ; techId-- )
	{
		techInfo = tech_res[techId];

		if( techInfo->is_nation_researching(info.viewing_nation_recno) ||
			 techInfo->get_nation_tech_level(info.viewing_nation_recno) > 0 )
		{
			techCount++;
		}

		if( recNo && techCount==recNo )
			return techId;
	}

	err_when( recNo );   // the recNo is not found, it is out of range

	return techCount;
}
//----------- End of static function tech_filter -----------//


//-------- Begin of static function god_filter --------//
//
// This function has dual purpose :
//
// 1. when <int> recNo is not given :
//    - return the total no. of firms of this nation
//
// 2. when <int> recNo is given :
//    - return the firm recno in firm_array of the given recno.
//
static int god_filter(int recNo)
{
	int 	godCount=0, totalUnit=unit_array.size();
	Unit* unitPtr;

	for( int i=1 ; i<=totalUnit ; i++ )
	{
		if( unit_array.is_deleted(i) )
			continue;

		unitPtr = unit_array[i];

		if( unitPtr->nation_recno == info.viewing_nation_recno &&
			 unit_res[ unitPtr->unit_id ]->unit_class == UNIT_CLASS_GOD )
		{
			godCount++;
		}

		if( recNo && godCount==recNo )
			return i;
	}

	err_when( recNo );   // the recNo is not found, it is out of range

	return godCount;
}
//----------- End of static function god_filter -----------//


//-------- Begin of static function put_tech_rec --------//
//
static void put_tech_rec(int recNo, int x, int y, int refreshFlag)
{
	int   	 techId   = Ambition::Report::recordInRow(ReportType::TechnologyTechnologies, recNo, tech_filter);
	TechInfo* techInfo = tech_res[techId];

	//---------- display bitmap ----------//

	x+=3;
	y+=3;

	vga_back.put_bitmap( x, y-2, techInfo->tech_small_icon() );

	//----------- display info ----------//

	y+=2;

	int curLevel = techInfo->get_nation_tech_level(info.viewing_nation_recno);

	font_san.put( x+28 , y, techInfo->tech_des() );

	if( curLevel > 0 )
		font_san.put( x+report_col(160)+20, y, misc.roman_number(curLevel) );

	//----- if the nation is researching this technology -----//

	int isResearching = techInfo->is_nation_researching(info.viewing_nation_recno);

	if( isResearching )
	{
		err_when( curLevel >= techInfo->max_tech_level );

		font_san.put( x+report_col(230)+30, y, misc.roman_number(curLevel+1) );
		font_san.put( x+report_col(460)+20, y, isResearching );		//isResearching tells the no. of towers of science researching this technology

		//----- display the research progress bar -----//

		int barX1 = x+report_col(320), barX2 = x+report_col(440);

		vga_util.d3_panel_down( barX1, y-2, barX2, y+14 );
		vga_back.indicator( barX1+1, y-1, barX2-1, y+13, techInfo->get_progress(info.viewing_nation_recno), (float)100, VGA_GRAY );
	}
}
//----------- End of static function put_tech_rec -----------//


//-------- Begin of static function put_god_rec --------//
//
static void put_god_rec(int recNo, int x, int y, int refreshFlag)
{
	UnitGod* unitGod = (UnitGod*) unit_array[ Ambition::Report::recordInRow(ReportType::TechnologyGods, recNo, god_filter) ];

	err_when( unit_res[unitGod->unit_id]->unit_class != UNIT_CLASS_GOD );

	//----------- display info ----------//

	x+=3;
	y+=5;

	font_san.put( x, y, _(unit_res[unitGod->unit_id]->name) );

	//--------- display hit points -----------//

	String str;

	str  = (int) unitGod->hit_points;
	str += "/";
	str += unitGod->max_hit_points;

	font_san.put( x+report_col(300), y, str );
}
//----------- End of static function put_god_rec -----------//


//-------- Begin of static function disp_scroll --------//
//
static void disp_scroll(int x, int y, int raceId)
{
	char iconName[]="SCROLL-0";

	iconName[7] = race_res[raceId]->code[0];

	image_spict.put_back( x, y, iconName );
}
//----------- End of static function disp_scroll -----------//


//-------- Begin of static function disp_owned_scroll --------//
//
static void disp_owned_scroll()
{
	vga_util.d3_panel_down( SCROLL_X1, SCROLL_Y1, SCROLL_X2, SCROLL_Y2 );

	//------ count the number of acquired scrolls ------//

	Nation* nationPtr = nation_array[info.viewing_nation_recno];
	int scrollCount=0;

	int i;
	for( i=0 ; i<MAX_RACE ; i++ )
	{
		if( nationPtr->know_base_array[i] )
			scrollCount++;
	}

	//------- display words -------//

	const char *msg = ngettext("Acquired Scroll:", "Acquired Scrolls:", scrollCount);

	font_san.put( SCROLL_X1+6, SCROLL_Y1+5, msg );

	//------- display scrolls ----------//

	int x=SCROLL_X1+6, y=SCROLL_Y1+18;

	for( i=0 ; i<MAX_RACE ; i++ )
	{
		if( !nationPtr->know_base_array[i] )
			continue;

		disp_scroll(x, y, i+1 );

		font_san.put( x+36, y+6, _(race_res[i+1]->name) );

		x+=105;

		if( x+95 > SCROLL_X2 )
		{
			x  = SCROLL_X1+6;
			y += 30;
		}
	}
}
//----------- End of static function disp_owned_scroll -----------//


//-------- Begin of static function put_heading --------//
//
static void put_heading(char justify, int x1, int y1, int x2, int y2, const char *textPtr)
{
	int dispLines=0;
	int totalLines=0;
	font_san.count_line(x1,y1,x2,y2,textPtr,0,dispLines,totalLines);
	if( dispLines > 1 )
		font_san.put_paragraph(x1,y1,x2,y2,textPtr,-1,1,1,justify);
	else if( y1+7<y2 )
		font_san.put_paragraph(x1,y1+7,x2,y2,textPtr,-1,1,1,justify);
}
//----------- End of static function put_heading -----------//


//-------- Begin of static function put_sort_heading --------//
//
// Display a heading, which sorts the list by its column when it is clicked.
//
static void put_sort_heading(int column, Order firstOrder, char justify, int x1, int y1, int x2, int y2, const char *textPtr)
{
	put_heading(justify, x1, y1, x2, y2, textPtr);
	Ambition::Report::makeHeadingSort(ReportType::TechnologyTechnologies, column, firstOrder, justify, x1, y1, x2, y2, textPtr);
}
//----------- End of static function put_sort_heading -----------//


//-------- Begin of static function arrange_tech --------//
//
static void arrange_tech()
{
	Ambition::Report::arrange( ReportType::TechnologyTechnologies, browse_tech, info.browse_tech_recno, tech_filter(), tech_filter, tech_value );
}
//----------- End of static function arrange_tech -----------//


//-------- Begin of static function arrange_god --------//
//
static void arrange_god()
{
	Ambition::Report::arrange( ReportType::TechnologyGods, browse_god, info.browse_god_recno, god_filter(), god_filter, god_value );
}
//----------- End of static function arrange_god -----------//


//-------- Begin of static function tech_value --------//
//
// Return what the technology list is sorted by when it is sorted by the column.
//
static Ambition::Report::Value tech_value(int techId, int column)
{
	TechInfo* techInfo = tech_res[techId];
	int nationRecno    = info.viewing_nation_recno;
	int isResearching  = techInfo->is_nation_researching(nationRecno);		// the no. of towers researching it

	switch( column )
	{
		case TECH_COLUMN_PRESENT:
			return techInfo->get_nation_tech_level(nationRecno);

		case TECH_COLUMN_RESEARCHING:
			return isResearching ? techInfo->get_nation_tech_level(nationRecno)+1 : 0;

		case TECH_COLUMN_PROGRESS:		// those not being researched have no progress at all
			return isResearching ? (double) techInfo->get_progress(nationRecno) : -1.0;

		case TECH_COLUMN_TOWERS:
			return isResearching;

		default:
			return techInfo->tech_des();
	}
}
//----------- End of static function tech_value -----------//


//-------- Begin of static function god_value --------//
//
// Return what the list of greater beings is sorted by when it is sorted by the
// column.
//
static Ambition::Report::Value god_value(int unitRecno, int column)
{
	Unit* unitPtr = unit_array[unitRecno];

	if( column == GOD_COLUMN_HIT_POINTS )
		return unitPtr->hit_points;

	return _(unit_res[unitPtr->unit_id]->name);
}
//----------- End of static function god_value -----------//
