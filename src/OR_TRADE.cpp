/*
 * Seven Kingdoms: Ancient Adversaries
 *
 * Copyright 1997,1998 Enlight Software Ltd.
 * Copyright 2020 Jesse Allen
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

//Filename    : OR_TRADE.CPP
//Description : Trade Report

#include "ambition/7kaaInterface/draw.hh"
#include "ambition/7kaaInterface/goods.hh"
#include "ambition/7kaaInterface/input.hh"
#include "ambition/7kaaInterface/polity.hh"
#include "ambition/7kaaInterface/report.hh"
#include "ambition/7kaaInterface/unit.hh"

#include <OSTR.h>
#include <OFONT.h>
#include <OIMGRES.h>
#include <OVBROWIF.h>
#include <OBUTTON.h>
#include <OFIRM.h>
#include <OWORLD.h>
#include <ONATION.h>
#include <OU_CARA.h>
#include <OU_MARI.h>
#include <OINFO.h>
#include "gettext.h"
#include <vga_util.h>
#include <OMOUSE.h>
#include <OF_FACT.h>
#include <OF_MINE.h>
#include <OF_HARB.h>
#include <OPOWER.h>
#include <OSERES.h>

//------------- Define coordinations -----------//

#define CARAVAN_BROWSE_X1 (ZOOM_X1+6)
#define CARAVAN_BROWSE_Y1 (ZOOM_Y1+6)
#define CARAVAN_BROWSE_X2 (ZOOM_X2-6)
#define CARAVAN_BROWSE_Y2 (CARAVAN_BROWSE_Y1+report_row(220))

#define REPORT_BUTTON_X1 (ZOOM_X1+8)
#define REPORT_BUTTON_Y1 (CARAVAN_BROWSE_Y2+4)
#define REPORT_BUTTON_WIDTH 90
#define REPORT_BUTTON_Y2 (REPORT_BUTTON_Y1+20)

#define FIRM_BROWSE_X1 (ZOOM_X1+6)
#define FIRM_BROWSE_Y1 (REPORT_BUTTON_Y2+4)
#define FIRM_BROWSE_X2 (ZOOM_X2-6)
#define FIRM_BROWSE_Y2 (ZOOM_Y2-6)

// Columns of the caravan and ship lists
#define STOP_COLUMN(i)   report_col(160+60*(i))
#define STOP_WIDTH       (report_col(60)-2)		// room for a stop's pick-up icons
#define GOODS_COLUMN     report_col(340)

// Each market's goods start under the Stock/Sales/Demand heading and take
// GOODS_WIDTH each; a market wraps them onto more lines in a narrow report.
#define FIRM_CONTENT_COLUMN report_col(185)
#define GOODS_WIDTH 115

//----------- Define static variables ----------//

static VBrowseIF browse_caravan, browse_ship, browse_firm;
static char mode_unit, mode_firm;
static short selected_unit_recno, selected_harbor_recno, unit_x, unit_y, browse_firm_recno, idle_caravans, idle_firms;
static Button button_copy;

#define MAX_FIRM_REPORT_MODE 4
static const char* firm_mode_str_array[MAX_FIRM_REPORT_MODE] =
{
	N_("Market"),
	N_("Factory"),
	N_("Mine"),
	N_("Any"),
};

#define MAX_UNIT_REPORT_MODE 2
static const char* unit_mode_str_array[MAX_UNIT_REPORT_MODE] =
{
	N_("Caravan"),
	N_("Ship"),
};

enum { BROWSE_CARAVAN = 0,
		BROWSE_SHIP = 1,
	};

enum { BROWSE_MARKET = 0,
		BROWSE_FACTORY = 1,
		BROWSE_MINE = 2,
		BROWSE_ANY = 3,
	};

// The columns of the firm list, by which it can be sorted
enum { FIRM_COLUMN_LOCATION=1, FIRM_COLUMN_STOCK };

using Ambition::Input::ReportType;
using Ambition::Report::Order;

//----------- Define static functions ----------//

static int  is_caravan_route_idle(UnitCaravan* unitPtr);
static int  is_firm_idle(Firm* firmPtr);
static void create_caravan_list();
static void create_firm_list();
static void create_ship_list();
static void put_caravan_rec(int recNo, int x, int y, int refreshFlag);
static void put_firm_rec(int recNo, int x, int y, int refreshFlag);
static void put_ship_rec(int recNo, int x, int y, int refreshFlag);
static int  detect_button();
static void disp_button();
static void	disp_total();
static void put_stop_info(int x, int y, TradeStop* tradeStop);
static int  goods_per_line();

static int  sort_firm( const void *a, const void *b );
static int  sort_unit( const void *a, const void *b );
static void arrange_list(DynArray& recnoArray, ReportType reportType, VBrowseIF& browser, short& browseRecno, const Ambition::Report::ValueOfRecord& valueOfRecord);
static Ambition::Report::Value trader_value(int unitRecno, int column);
static Ambition::Report::Value firm_value(int firmRecno, int column);

static int  can_copy_caravan();
static int  can_copy_ship();

//--------- Begin of function Info::disp_trade ---------//
//
void Info::disp_trade(int refreshFlag)
{
	if( mode_unit == BROWSE_CARAVAN )
	{
		create_caravan_list();
		browse_caravan_recno = browse_caravan.recno();
		arrange_list(report_array, ReportType::TradeTraders, browse_caravan, browse_caravan_recno, trader_value);
	}
	else
	{
		create_ship_list();
		browse_ship_recno = browse_ship.recno();
		arrange_list(report_array, ReportType::TradeTraders, browse_ship, browse_ship_recno, trader_value);
	}

	//-------- display the caravan browser --------//

	int x=CARAVAN_BROWSE_X1+9;
	int y=CARAVAN_BROWSE_Y1+4;

	vga_back.d3_panel_up(CARAVAN_BROWSE_X1, CARAVAN_BROWSE_Y1, CARAVAN_BROWSE_X2, CARAVAN_BROWSE_Y1+20 );

	if( !Ambition::Draw::tradeReportTraderHeadings(mode_unit == BROWSE_SHIP, y) )
	{
		namespace Column = Ambition::Report::TraderColumn;

		Ambition::Report::printHeading( ReportType::TradeTraders, Column::Name, Order::Ascending, x, y, x+report_col(90), mode_unit == BROWSE_CARAVAN ? _("Caravan") : _("Ship") );
#if(defined(FRENCH))
		font_san.put( x+75 , y, "Hit Points" );
#else
		Ambition::Report::printHeading( ReportType::TradeTraders, Column::HitPoints, Order::Ascending, x+report_col(90), y, x+STOP_COLUMN(0), _("Hit Points") );
#endif
		Ambition::Report::printHeading( ReportType::TradeTraders, Column::Stop1, Order::Ascending, x+STOP_COLUMN(0), y, x+STOP_COLUMN(1), _("Stop 1") );
		Ambition::Report::printHeading( ReportType::TradeTraders, Column::Stop2, Order::Ascending, x+STOP_COLUMN(1), y, x+STOP_COLUMN(2), _("Stop 2") );
		Ambition::Report::printHeading( ReportType::TradeTraders, Column::Stop3, Order::Ascending, x+STOP_COLUMN(2), y, x+GOODS_COLUMN, _("Stop 3") );
		Ambition::Report::printHeading( ReportType::TradeTraders, Column::Goods, Order::Descending, x+GOODS_COLUMN, y, CARAVAN_BROWSE_X2-4, _("Goods Carried") );
	}

	if( refreshFlag == INFO_REPAINT )
	{
		if( mode_unit == BROWSE_CARAVAN )
		{
			browse_caravan.init( CARAVAN_BROWSE_X1, CARAVAN_BROWSE_Y1+22, CARAVAN_BROWSE_X2, CARAVAN_BROWSE_Y2-20,
									0, 16, report_array.size(), put_caravan_rec, 1 );
			browse_caravan.open(browse_caravan_recno);
		}
		else
		{
			browse_ship.init( CARAVAN_BROWSE_X1, CARAVAN_BROWSE_Y1+22, CARAVAN_BROWSE_X2, CARAVAN_BROWSE_Y2-20,
									0, 16, report_array.size(), put_ship_rec, 1 );
			browse_ship.open(browse_ship_recno);
		}

	}
	else
	{
		if( mode_unit == BROWSE_CARAVAN )
		{
			if( !browse_caravan.init_flag )
				browse_caravan.init( CARAVAN_BROWSE_X1, CARAVAN_BROWSE_Y1+22, CARAVAN_BROWSE_X2, CARAVAN_BROWSE_Y2-20,
									0, 16, report_array.size(), put_caravan_rec, 1 );
			else
				browse_caravan.paint();
			browse_caravan.open(browse_caravan_recno, report_array.size());
		}
		else
		{
			if( !browse_ship.init_flag )
				browse_ship.init( CARAVAN_BROWSE_X1, CARAVAN_BROWSE_Y1+22, CARAVAN_BROWSE_X2, CARAVAN_BROWSE_Y2-20,
									0, 16, report_array.size(), put_ship_rec, 1 );
			else
				browse_ship.paint();
			browse_ship.open(browse_ship_recno, report_array.size());
		}
	}

	//-------- display the firm browser ---------//

	create_firm_list();
	arrange_list(report_array2, ReportType::TradeFirms, browse_firm, browse_firm_recno, firm_value);

	x=FIRM_BROWSE_X1+9;
	y=FIRM_BROWSE_Y1+4;

	vga_back.d3_panel_up(FIRM_BROWSE_X1, FIRM_BROWSE_Y1, FIRM_BROWSE_X2, FIRM_BROWSE_Y1+20 );

	Ambition::Report::printHeading( ReportType::TradeFirms, FIRM_COLUMN_LOCATION, Order::Ascending, x, y, x+FIRM_CONTENT_COLUMN, _("Location") );
	Ambition::Report::printHeading( ReportType::TradeFirms, FIRM_COLUMN_STOCK, Order::Descending, x+FIRM_CONTENT_COLUMN, y, x+report_col(350), _("Stock/Sales/Demand") );
	if( selected_unit_recno )
		font_san.put( x+report_col(350), y, _("(In Range of Unit)") );

	const int goodsPerLine = goods_per_line();
	int rows = 1;
	for( int i=1; i<=report_array2.size(); ++i )
	{
		auto* market = firm_array[get_report_data2(i)]->cast_to_FirmMarket();
		if( market )
		{
			const int count = MAX_MARKET_GOODS - market->free_slot_count();
			rows = MAX(rows, (count + goodsPerLine - 1) / goodsPerLine);
		}
	}

	if( refreshFlag == INFO_REPAINT || browse_firm.rec_height != 16 * rows )
	{
		browse_firm.init( FIRM_BROWSE_X1, FIRM_BROWSE_Y1+22, FIRM_BROWSE_X2, FIRM_BROWSE_Y2-20,
								0, 16 * rows, report_array2.size(), put_firm_rec, 1 );

		browse_firm.open(browse_firm_recno);
	}
	else
	{
		browse_firm.paint();
		browse_firm.open(browse_firm_recno, report_array2.size());
	}

	//------------ display total -------------//

	disp_total();

	//------------ display buttons -------------//

	disp_button();

	Ambition::Draw::tradeReportcaravanCloneButton(mode_unit, browse_caravan);

	if( can_copy_caravan() )
	{
		int x1, y1, x2, y2;
		if( browse_caravan.mouse_over(&x1, &y1, &x2, &y2) )
		{
			button_copy.paint_text(x2-20, y1-4, "P", 1, button_copy.button_wait>0);
			button_copy.enable_flag = 1;
		}
		else
		{
			button_copy.enable_flag = 0;
		}
	}
	else if( can_copy_ship() )
	{
		int x1, y1, x2, y2;
		if( browse_ship.mouse_over(&x1, &y1, &x2, &y2) )
		{
			button_copy.paint_text(x2-20, y1-4, "P", 1, button_copy.button_wait>0);
			button_copy.enable_flag = 1;
		}
		else
		{
			button_copy.enable_flag = 0;
		}
	}
	else
	{
		button_copy.enable_flag = 0;
	}
}
//----------- End of function Info::disp_trade -----------//


//--------- Begin of function Info::detect_trade ---------//
//
void Info::detect_trade()
{
	if (mode_unit == BROWSE_CARAVAN && _7kaaAmbitionInterface::Input::detectTradeReportCaravanCloneButton(browse_caravan)) {
		return;
	}

	if( button_copy.detect() )
	{
		if( can_copy_caravan() )
		{
			UnitCaravan* unitPtr = (UnitCaravan*) unit_array[ get_report_data(browse_caravan.mouse_over()) ];
			unitPtr->copy_route(unit_array.selected_recno, COMMAND_PLAYER);
			Ambition::Polity::caravanRouteChanged(unitPtr);
		}
		else if( can_copy_ship() )
		{
			UnitMarine* unitPtr = (UnitMarine*) unit_array[ get_report_data(browse_ship.mouse_over()) ];
			unitPtr->copy_route(unit_array.selected_recno, COMMAND_PLAYER);
		}
		return;
	}
	if( button_copy.button_wait )
		return;

	if( Ambition::Report::detectHeadings(ReportType::TradeTraders) || Ambition::Report::detectHeadings(ReportType::TradeFirms) )
		return;

	//-------- detect the caravan browser ---------//

	if( button_copy.detect() )
	{
		return;
	}
	if( button_copy.button_wait )
		return;

	if (mode_unit == BROWSE_CARAVAN) {
		Ambition::Input::detectReportScroll(Ambition::Input::ReportType::TradeTraders, browse_caravan, browse_caravan_recno);
		browse_caravan.rec_no = browse_caravan_recno;
	}

	if( mode_unit == BROWSE_CARAVAN && browse_caravan.detect() )
	{
		browse_caravan_recno = browse_caravan.recno();

		if( browse_caravan.double_click )
		{
			Unit* unitPtr = unit_array[ get_report_data(browse_caravan_recno) ];

			world.go_loc(unitPtr->next_x_loc(), unitPtr->next_y_loc(), 1);
		}
	}

	if (mode_unit == BROWSE_SHIP) {
		Ambition::Input::detectReportScroll(Ambition::Input::ReportType::TradeTraders, browse_ship, browse_ship_recno);
		browse_ship.rec_no = browse_ship_recno;
	}

	//-------- detect the ship browser ---------//

	if( mode_unit == BROWSE_SHIP && browse_ship.detect() )
	{
		browse_ship_recno = browse_ship.recno();

		if( browse_ship.double_click )
		{
			Unit* unitPtr = unit_array[ get_report_data(browse_ship_recno) ];

			world.go_loc(unitPtr->next_x_loc(), unitPtr->next_y_loc(), 1);
		}
	}

	//-------- detect selecting a stop ---------//
	if( (power.command_id == COMMAND_SET_CARAVAN_STOP || power.command_id == COMMAND_SET_SHIP_STOP) &&
		mouse.is_mouse_event() &&
		mouse.mouse_event_type == LEFT_BUTTON &&
		unit_array[power.command_unit_recno]->is_visible() )
	{
		int recNo = browse_firm.mouse_over();
		if( recNo && power.command_id == COMMAND_SET_CARAVAN_STOP )
		{
			Firm* firmPtr = firm_array[ get_report_data2(recNo) ];
			UnitCaravan* unitPtr = (UnitCaravan*) unit_array[power.command_unit_recno];
			if( unitPtr->can_set_stop(firmPtr->firm_recno) )
			{
				if( se_res.mark_command_time() )
				{
					se_res.far_sound( unitPtr->cur_x_loc(), unitPtr->cur_y_loc(), 1,
						'S', unitPtr->sprite_id, "ACK");
				}
				unitPtr->set_stop(power.command_para, firmPtr->center_x, firmPtr->center_y, COMMAND_PLAYER);              // command_para is the id. of the stop
				Ambition::Polity::caravanRouteChanged(unitPtr);
			}
			power.command_id = 0;
			return;
		}

		if( recNo && power.command_id == COMMAND_SET_SHIP_STOP )
		{
			Firm* firmPtr = firm_array[ get_report_data2(recNo) ];
			UnitMarine* unitPtr = (UnitMarine*) unit_array[power.command_unit_recno];
			if( unitPtr->can_set_stop(firmPtr->firm_recno) )
			{
				if( se_res.mark_command_time() )
				{
					se_res.far_sound( unitPtr->cur_x_loc(), unitPtr->cur_y_loc(), 1,
						'S', unitPtr->sprite_id, "ACK");
				}
				unitPtr->set_stop(power.command_para, firmPtr->center_x, firmPtr->center_y, COMMAND_PLAYER);              // command_para is the id. of the stop
			}
			power.command_id = 0;
			return;
		}
	}

	Ambition::Input::detectReportScroll(Ambition::Input::ReportType::TradeFirms, browse_firm, browse_firm_recno);

	//-------- detect the firm browser ---------//

	if( browse_firm.detect() )
	{
		browse_firm_recno = browse_firm.recno();

		if( browse_firm.double_click )
		{
			Firm* firmPtr = firm_array[ get_report_data2(browse_firm_recno) ];

			world.go_loc(firmPtr->loc_x1, firmPtr->loc_y1, 1);
		}
	}

	//------- detect report buttons --------//

	if( detect_button() )
		return;
}
//----------- End of function Info::detect_trade -----------//


//--------- Begin of static function detect_button ---------//
//
static int detect_button()
{
	int x=REPORT_BUTTON_X1;

	for( int i=0 ; i<MAX_FIRM_REPORT_MODE ; i++ )
	{
		//-----------------------------------------//

		if( mouse.single_click( x, REPORT_BUTTON_Y1, x+REPORT_BUTTON_WIDTH-1, REPORT_BUTTON_Y2 ) )
		{
			mode_firm = i;
			return 1;
		}

		x+=REPORT_BUTTON_WIDTH;
	}

	x+=10;

	for( int i=0 ; i<MAX_UNIT_REPORT_MODE ; i++ )
	{
		//-----------------------------------------//

		if( mouse.single_click( x, REPORT_BUTTON_Y1, x+REPORT_BUTTON_WIDTH-1, REPORT_BUTTON_Y2 ) )
		{
			mode_unit = i;
			return 1;
		}

		x+=REPORT_BUTTON_WIDTH;
	}

	return 0;
}
//----------- End of static function detect_button -----------//


//--------- Begin of static function disp_button ---------//
//
static void disp_button()
{
	int x=REPORT_BUTTON_X1;

	for( int i=0 ; i<MAX_FIRM_REPORT_MODE ; i++ )
	{
		//-----------------------------------------//

		if( mode_firm == i )
			vga_util.d3_panel_down( x, REPORT_BUTTON_Y1, x+REPORT_BUTTON_WIDTH-1, REPORT_BUTTON_Y2 );
		else
			vga_util.d3_panel_up( x, REPORT_BUTTON_Y1, x+REPORT_BUTTON_WIDTH-1, REPORT_BUTTON_Y2 );

		font_san.center_put( x, REPORT_BUTTON_Y1, x+REPORT_BUTTON_WIDTH-1, REPORT_BUTTON_Y2, _(firm_mode_str_array[i]) );

		x+=REPORT_BUTTON_WIDTH;
	}

	x+=10;

	for( int i=0 ; i<MAX_UNIT_REPORT_MODE ; i++ )
	{
		//-----------------------------------------//

		if( mode_unit == i )
			vga_util.d3_panel_down( x, REPORT_BUTTON_Y1, x+REPORT_BUTTON_WIDTH-1, REPORT_BUTTON_Y2 );
		else
			vga_util.d3_panel_up( x, REPORT_BUTTON_Y1, x+REPORT_BUTTON_WIDTH-1, REPORT_BUTTON_Y2 );

		font_san.center_put( x, REPORT_BUTTON_Y1, x+REPORT_BUTTON_WIDTH-1, REPORT_BUTTON_Y2, _(unit_mode_str_array[i]) );

		x+=REPORT_BUTTON_WIDTH;
	}
}
//----------- End of static function disp_button -----------//


//-------- Begin of static function disp_total --------//

static void disp_total()
{
	//------- display caravan total --------//

	int x=CARAVAN_BROWSE_X1+9;
	int y=CARAVAN_BROWSE_Y2-16;

	vga_back.d3_panel_up(CARAVAN_BROWSE_X1, CARAVAN_BROWSE_Y2-18, CARAVAN_BROWSE_X2, CARAVAN_BROWSE_Y2 );

	String str;

	if( mode_unit == BROWSE_CARAVAN )
		snprintf( str, MAX_STR_LEN+1, _("Total Caravans: %s"), misc.format(info.report_array.size()) );
	else
		snprintf( str, MAX_STR_LEN+1, _("Total Ships: %s"), misc.format(info.report_array.size()) );

	font_san.put( x, y, str );

	if( mode_unit == BROWSE_CARAVAN )
	{
		snprintf( str, MAX_STR_LEN+1, _("*Idle Caravans: %s"), misc.format(idle_caravans) );
		font_san.put( x+report_col(200), y, str );

		Ambition::Draw::tradeReportEmptyCaravanTotal(y);
	}

	//-------- display firm total --------//

	x=FIRM_BROWSE_X1+9;
	y=FIRM_BROWSE_Y2-16;

	vga_back.d3_panel_up(FIRM_BROWSE_X1, FIRM_BROWSE_Y2-18, FIRM_BROWSE_X2, FIRM_BROWSE_Y2 );

	snprintf( str, MAX_STR_LEN+1, _("Total Locations: %s"), misc.format(info.report_array2.size()) );

	font_san.put( x, y, str );

	snprintf( str, MAX_STR_LEN+1, _("*Idle Locations: %s"), misc.format(idle_firms) );
	font_san.put( x+report_col(200), y, str );
}
//----------- End of static function disp_total -----------//


//-------- Begin of static function create_caravan_list --------//
//
static void create_caravan_list()
{
	int   totalUnit = unit_array.size();
	Unit* unitPtr;

	info.report_array.zap();
	idle_caravans = 0;

	for( short unitRecno=1 ; unitRecno<=totalUnit ; unitRecno++ )
	{
		if( unit_array.is_deleted(unitRecno) )
			continue;

		unitPtr = unit_array[unitRecno];

		if( unitPtr->nation_recno == info.viewing_nation_recno &&
			 unitPtr->unit_id == UNIT_CARAVAN )
		{
			info.report_array.linkin(&unitRecno);
			if( is_caravan_route_idle((UnitCaravan*)unitPtr) )
				idle_caravans++;
		}
	}

	info.report_array.quick_sort(sort_unit);
}
//----------- End of static function create_caravan_list -----------//


//-------- Begin of static function create_firm_list --------//
//
static void create_firm_list()
{
	int   totalFirm = firm_array.size();
	Firm* firmPtr;

	info.report_array2.zap();
	idle_firms = 0;

        if( !nation_array.player_recno )
		return;

	int regionId, viewHarbor = 0;
	short unitRecno = 0;

        if( unit_array.selected_recno )
        {
                Unit* unitPtr = unit_array[unit_array.selected_recno];

		if( unitPtr->nation_recno == nation_array.player_recno && unitPtr->unit_id == UNIT_CARAVAN )
		{
			unitRecno = unit_array.selected_recno;
		}

		else if( unitPtr->nation_recno == nation_array.player_recno && unit_res[unitPtr->unit_id]->carry_goods_capacity > 0 )
		{
			unitRecno = unit_array.selected_recno;
			viewHarbor = 1;
		}
        }

	else if( firm_array.selected_recno )
	{
		Firm* firmPtr = firm_array[firm_array.selected_recno];

		if( firmPtr->nation_recno == nation_array.player_recno && firmPtr->firm_id == FIRM_HARBOR )
		{
			viewHarbor = 1;
		}
	}

	if( unitRecno )
	{
		Unit* unitPtr = unit_array[unitRecno];
		unit_x = unitPtr->next_x_loc();
		unit_y = unitPtr->next_y_loc();
		regionId = world.get_region_id(unit_x, unit_y);
		selected_unit_recno = unitRecno;
	}
	else
	{
		unit_x = -1;
		unit_y = -1;
		selected_unit_recno = 0;
	}

	for( short firmRecno=1 ; firmRecno<=totalFirm ; firmRecno++ )
	{
		if( firm_array.is_deleted(firmRecno) )
			continue;

		firmPtr = firm_array[firmRecno];

		if( !viewHarbor && firmPtr->firm_id == FIRM_MARKET )
		{
			if( unitRecno && firmPtr->region_id != regionId )
				continue;

			if( mode_firm != BROWSE_MARKET && mode_firm != BROWSE_ANY )
				continue;

			if( !nation_array[firmPtr->nation_recno]->get_relation(nation_array.player_recno)->trade_treaty )
				continue;
		}

		else if( !viewHarbor && firmPtr->firm_id == FIRM_FACTORY )
		{
			if( unitRecno && firmPtr->region_id != regionId )
				continue;

			if( firmPtr->nation_recno != nation_array.player_recno )
				continue;

			if( mode_firm != BROWSE_FACTORY && mode_firm != BROWSE_ANY )
				continue;
		}

		else if( !viewHarbor && firmPtr->firm_id == FIRM_MINE )
		{
			if( unitRecno && firmPtr->region_id != regionId )
				continue;

			if( firmPtr->nation_recno != nation_array.player_recno )
				continue;

			if( mode_firm != BROWSE_MINE && mode_firm != BROWSE_ANY )
				continue;
		}

		else if( viewHarbor && firmPtr->firm_id == FIRM_HARBOR )
		{
			if( firmPtr->nation_recno != nation_array.player_recno )
				continue;

			FirmHarbor* firmHarbor = firmPtr->cast_to_FirmHarbor();

			if( unitRecno && firmHarbor->sea_region_id != regionId )
				continue;

			if( mode_firm == BROWSE_MARKET && !firmHarbor->linked_market_num )
				continue;
			else if( mode_firm == BROWSE_FACTORY && !firmHarbor->linked_factory_num )
				continue;
			else if( mode_firm == BROWSE_MINE && !firmHarbor->linked_mine_num )
				continue;
		}

		else
		{
			continue;
		}

		info.report_array2.linkin(&firmRecno);
		if( is_firm_idle((Firm*)firmPtr) )
			idle_firms++;
	}

	info.report_array2.quick_sort(sort_firm);
}
//----------- End of static function create_firm_list -----------//


//-------- Begin of static function create_ship_list --------//
//
static void create_ship_list()
{
	int   totalUnit = unit_array.size();
	Unit* unitPtr;

	info.report_array.zap();

	for( short unitRecno=1 ; unitRecno<=totalUnit ; unitRecno++ )
	{
		if( unit_array.is_deleted(unitRecno) )
			continue;

		unitPtr = unit_array[unitRecno];

		if( unitPtr->nation_recno == info.viewing_nation_recno &&
			 unit_res[unitPtr->unit_id]->carry_goods_capacity > 0 )
		{
			info.report_array.linkin(&unitRecno);
		}
	}

	info.report_array.quick_sort(sort_unit);
}
//----------- End of static function create_ship_list -----------//


//-------- Begin of static function is_caravan_route_idle --------//
//
static int is_caravan_route_idle(UnitCaravan* unitPtr)
{
	if (Ambition::Unit::caravanIdle(unitPtr)) {
		return 1;
	}

	int stops = 0;
	int can_pick_up = 0;
	for( int i = 0; i<MAX_STOP_FOR_CARAVAN; i++ )
	{
		CaravanStop* tradeStop = &unitPtr->stop_array[i];

		if( !tradeStop->firm_recno || firm_array.is_deleted(tradeStop->firm_recno) )
			continue;

		stops++;

		if( tradeStop->pick_up_type == NO_PICK_UP )
			continue;

		Firm* firmPtr = firm_array[tradeStop->firm_recno];

		if( firmPtr->firm_id == FIRM_MARKET )
		{
			FirmMarket* firmMarket = firmPtr->cast_to_FirmMarket();
			MarketGoods* marketGoods = firmMarket->market_goods_array;
			for( int j=0; j<MAX_MARKET_GOODS; j++, marketGoods++ )
			{
				if( !marketGoods->stock_qty && !marketGoods->sales_365days() )
					continue;

				if( marketGoods->raw_id && (tradeStop->pick_up_array[marketGoods->raw_id-1] || tradeStop->pick_up_type==AUTO_PICK_UP) )
				{
					can_pick_up++;
					break;
				}
				else if( marketGoods->product_raw_id && (tradeStop->pick_up_array[marketGoods->product_raw_id-1+MAX_RAW] || tradeStop->pick_up_type==AUTO_PICK_UP) )
				{
					can_pick_up++;
					break;
				}
			}
		}

		else if( firmPtr->firm_id == FIRM_FACTORY )
		{
			FirmFactory* firmFactory = firmPtr->cast_to_FirmFactory();

			if( !tradeStop->pick_up_array[firmFactory->product_raw_id-1+MAX_RAW] ||
					(!firmFactory->stock_qty && !firmFactory->production_30days()) )
				continue;

			can_pick_up++;
		}

		else if( firmPtr->firm_id == FIRM_MINE )
		{
			FirmMine* firmMine = firmPtr->cast_to_FirmMine();

			if( !tradeStop->pick_up_array[firmMine->raw_id-1] ||
					(!firmMine->stock_qty && !firmMine->production_30days()) )
				continue;

			can_pick_up++;
		}
	}

	if( stops <= 1 )
		return 1;
	return !can_pick_up;
}
//----------- End of static function is_caravan_route_idle -----------//


//-------- Begin of static function is_firm_idle --------//
//
static int is_firm_idle(Firm* firmPtr)
{
	if( firmPtr->under_construction )
		return 0;

	if( firmPtr->firm_id == FIRM_MARKET )
	{
		FirmMarket* firmMarket = firmPtr->cast_to_FirmMarket();
		MarketGoods* marketGoods = firmMarket->market_goods_array;
		for( int j=0; j<MAX_MARKET_GOODS; j++, marketGoods++ )
		{
			if( marketGoods->stock_qty || marketGoods->sales_365days() )
				return 0;
		}
		return 1;
	}

	if( firmPtr->firm_id == FIRM_FACTORY )
	{
		FirmFactory* firmFactory = firmPtr->cast_to_FirmFactory();

		return !firmFactory->stock_qty && !firmFactory->production_30days();
	}

	if( firmPtr->firm_id == FIRM_MINE )
	{
		FirmMine* firmMine = firmPtr->cast_to_FirmMine();

		return !firmMine->stock_qty && !firmMine->production_30days();
	}

	return 0;
}
//----------- End of static function is_firm_idle -----------//


//-------- Begin of static function put_caravan_rec --------//
//
static void put_caravan_rec(int recNo, int x, int y, int refreshFlag)
{
	int   		 unitRecno = info.get_report_data(recNo);
	UnitCaravan* unitPtr   = (UnitCaravan*) unit_array[unitRecno];

	int x2 = x+browse_caravan.rec_width-3;

	//---------- display info ----------//

	x+=3;
	y+=3;

	if( Ambition::Draw::tradeReportTrader(unitPtr, is_caravan_route_idle(unitPtr), y) )
		return;

	String str;

	str  = "";
	if( is_caravan_route_idle(unitPtr) )
		str += "*";
	str += unitPtr->unit_name();

	font_san.put( x    , y, str );

	str  = (int) unitPtr->hit_points;
	str += "/";
	str += unitPtr->max_hit_points;

	font_san.put( x+report_col(90) , y, str );

	//------- display pick up type of each stop -------//

	if( unitPtr->stop_defined_num >= 1 )
		put_stop_info( x+STOP_COLUMN(0), y, unitPtr->stop_array );

	if( unitPtr->stop_defined_num >= 2 )
		put_stop_info( x+STOP_COLUMN(1), y, unitPtr->stop_array+1 );

	if( unitPtr->stop_defined_num >= 3 )
		put_stop_info( x+STOP_COLUMN(2), y, unitPtr->stop_array+2 );

	//------- display goods carried -------//

	x += GOODS_COLUMN;

	char *bitmapPtr;

	int i;
	for(i=0; i<MAX_RAW; i++)
	{
		if( unitPtr->raw_qty_array[i]==0 )
			continue;

		bitmapPtr = raw_res.small_raw_icon(i+1);
		vga_back.put_bitmap( x, y, bitmapPtr );

		font_san.disp( x+14, y-1, unitPtr->raw_qty_array[i], 1, x+45 );
		x+=36;

		if( x+36 > x2 )
			return;
	}

	for( i=0; i<MAX_PRODUCT; i++)
	{
		if( unitPtr->product_raw_qty_array[i]==0 )
			continue;

		bitmapPtr = raw_res.small_product_icon(i+1);
		vga_back.put_bitmap( x, y, bitmapPtr );

		font_san.disp( x+14, y-1, unitPtr->product_raw_qty_array[i], 1, x+45 );
		x+=36;

		if( x+36 > x2 )
			return;
	}
}
//----------- End of static function put_caravan_rec -----------//


//-------- Begin of static function put_firm_rec --------//
//
static void put_firm_rec(int recNo, int x, int y, int refreshFlag)
{
	int firmRecno = info.get_report_data2(recNo);
	Firm* firmPtr = firm_array[firmRecno];

	int x2 = x+browse_firm.rec_width-3;

	//---------- display info ----------//

	x+=3;
	y+=3;

        nation_array[firmPtr->nation_recno]->disp_nation_color( x, y );

        x+=15;

	String str;

	str  = "";
	if( is_firm_idle(firmPtr) )
		str += "*";
	str += firmPtr->firm_name();

	font_san.put( x    , y, str );

	x+=FIRM_CONTENT_COLUMN-15;

	//---------- content info ----------//

	if( firmPtr->firm_id == FIRM_MARKET )
	{
		FirmMarket* firmPtr2 = firmPtr->cast_to_FirmMarket();

		// Raw materials first, then products, the same order as the market panel.
		const std::vector<int> slots = Ambition::Goods::stockedMarketSlots(firmPtr2);

		const int goodsPerLine = goods_per_line();
		const int startX = x;
		int displayed = 0;
		for( int slot : slots )
		{
			MarketGoods* marketGoods = firmPtr2->market_goods_array + slot;

			if( displayed && displayed % goodsPerLine == 0 )
			{
				x = startX;
				y += 16;
			}
			++displayed;

			if( marketGoods->raw_id )
			{
				vga_back.put_bitmap(x, y, raw_res.small_raw_icon(marketGoods->raw_id));
			}
			else
			{
				vga_back.put_bitmap(x, y, raw_res.small_product_icon(marketGoods->product_raw_id));
			}

			x+=15;

			str  = marketGoods->stock_qty;
			str += "/";
			str += misc.format((int)marketGoods->sales_365days(),2);
			str += "/";
			str += misc.format(MAX((int)marketGoods->month_demand,0),1);

			font_san.put(x, y, str);

			x+=GOODS_WIDTH-15;
		}
	}

	else if( firmPtr->firm_id == FIRM_FACTORY )
	{
		FirmFactory* firmPtr2 = firmPtr->cast_to_FirmFactory();

		vga_back.put_bitmap( x, y, raw_res.small_raw_icon(firmPtr2->product_raw_id) );

		x+=15;

		str  = _("Raw Stock");
		str += ": ";
		str += firmPtr2->raw_stock_qty;
		font_san.put(x, y, str);

		x+=110;

		vga_back.put_bitmap( x, y, raw_res.small_product_icon(firmPtr2->product_raw_id) );

		x+=15;

		str  = _("Product Stock");
		str += ": ";
		str += firmPtr2->stock_qty;
		font_san.put(x, y, str);
	}

	else if( firmPtr->firm_id == FIRM_MINE )
	{
		FirmMine* firmPtr2 = firmPtr->cast_to_FirmMine();

		vga_back.put_bitmap( x, y, raw_res.small_raw_icon(firmPtr2->raw_id) );

		x+=15;

		str  = _("Reserve");
		str += ": ";
		str += firmPtr2->reserve_qty;
		font_san.put(x, y, str);

		x+=110;

		vga_back.put_bitmap( x, y, raw_res.small_raw_icon(firmPtr2->raw_id) );

		x+=15;

		str  = _("Raw Stock");
		str += ": ";
		str += firmPtr2->stock_qty;
		font_san.put(x, y, str);
	}

	else if( firmPtr->firm_id == FIRM_HARBOR )
	{
		FirmHarbor* firmPtr2 = firmPtr->cast_to_FirmHarbor();

		str  = _("Markets");
		str += ": ";
		str += firmPtr2->linked_market_num;
		font_san.put(x, y, str);

		x+=110;

		str  = _("Factories");
		str += ": ";
		str += firmPtr2->linked_factory_num;
		font_san.put(x, y, str);

		x+=110;

		str  = _("Mines");
		str += ": ";
		str += firmPtr2->linked_mine_num;
		font_san.put(x, y, str);
	}
}
//----------- End of static function put_firm_rec -----------//


//-------- Begin of static function put_ship_rec --------//
//
static void put_ship_rec(int recNo, int x, int y, int refreshFlag)
{
	int   		unitRecno = info.get_report_data(recNo);
	UnitMarine* unitPtr   = (UnitMarine*) unit_array[unitRecno];

	int x2 = x+browse_ship.rec_width-3;

	//---------- display info ----------//

	x+=3;
	y+=3;

	if( Ambition::Draw::tradeReportTrader(unitPtr, 0, y) )
		return;

	String str;
	str  = (int) unitPtr->hit_points;
	str += "/";
	str += unitPtr->max_hit_points;

	font_san.put( x    , y, unitPtr->unit_name() );
	font_san.put( x+report_col(90) , y, str );

	//------- display pick up type of each stop -------//

	if( unitPtr->stop_defined_num >= 1 )
		put_stop_info( x+STOP_COLUMN(0), y, unitPtr->stop_array );

	if( unitPtr->stop_defined_num >= 2 )
		put_stop_info( x+STOP_COLUMN(1), y, unitPtr->stop_array+1 );

	if( unitPtr->stop_defined_num >= 3 )
		put_stop_info( x+STOP_COLUMN(2), y, unitPtr->stop_array+2 );

	//------- display goods carried -------//

	x += GOODS_COLUMN;

	char *bitmapPtr;

	int i;
	for(i=0; i<MAX_RAW; i++)
	{
		if( unitPtr->raw_qty_array[i]==0 )
			continue;

		bitmapPtr = raw_res.small_raw_icon(i+1);
		vga_back.put_bitmap( x, y, bitmapPtr );

		font_san.disp( x+14, y-1, unitPtr->raw_qty_array[i], 1, x+45 );
		x+=36;

		if( x+36 > x2 )
			return;
	}

	for( i=0; i<MAX_PRODUCT; i++)
	{
		if( unitPtr->product_raw_qty_array[i]==0 )
			continue;

		bitmapPtr = raw_res.small_product_icon(i+1);
		vga_back.put_bitmap( x, y, bitmapPtr );

		font_san.disp( x+14, y-1, unitPtr->product_raw_qty_array[i], 1, x+45 );
		x+=36;

		if( x+36 > x2 )
			return;
	}
}
//----------- End of static function put_ship_rec -----------//


//-------- Begin of static function put_stop_info --------//
//
static void put_stop_info(int x, int y, TradeStop* tradeStop)
{
	int x2=x+STOP_WIDTH;

	//----- display the color of the stop ----//

	if( firm_array.is_deleted(tradeStop->firm_recno) )
		return;

	Firm* firmPtr = firm_array[tradeStop->firm_recno];

	nation_array[firmPtr->nation_recno]->disp_nation_color( x, y );

	x+=15;

	//------ display pick up type icon ------//

	int i, pickUpType = tradeStop->pick_up_type;

	switch( pickUpType )
	{
		case AUTO_PICK_UP:
			vga_back.put_bitmap( x, y, image_icon.get_ptr("AUTOPICK") );
			break;

		case NO_PICK_UP:
			vga_back.put_bitmap( x, y, image_icon.get_ptr("NOPICK") );
			break;

		default:
			for( i=PICK_UP_RAW_FIRST ; i<=PICK_UP_RAW_LAST ; i++ )
			{
				if( tradeStop->pick_up_array[i-1] )
				{
					vga_back.put_bitmap( x, y, raw_res.small_raw_icon(i-PICK_UP_RAW_FIRST+1) );
					x+=10;

					if( x+10 > x2 )
						return;
				}
			}

			for( i=PICK_UP_PRODUCT_FIRST ; i<=PICK_UP_PRODUCT_LAST ; i++ )
			{
				if( tradeStop->pick_up_array[i-1] )
				{
					vga_back.put_bitmap( x, y, raw_res.small_product_icon(i-PICK_UP_PRODUCT_FIRST+1) );
					x+=12;

					if( x+10 > x2 )
						return;
				}
			}
	}
}
//----------- End of static function put_stop_info -----------//


//-------- Begin of static function goods_per_line --------//
//
// Return how many of a market's goods fit on one line of the firm list.
//
static int goods_per_line()
{
	int firstX = FIRM_BROWSE_X1+9+FIRM_CONTENT_COLUMN;
	int lastX  = FIRM_BROWSE_X2-6-SCROLL_BAR_WIDTH-2;		// the right of a list row's text

	return MAX(1, (lastX-firstX) / GOODS_WIDTH);
}
//----------- End of static function goods_per_line -----------//


//------ Begin of function sort_firm ------//
//
static int sort_firm( const void *a, const void *b )
{
	Firm* firmPtr1 = (Firm*) firm_array[*((short*)a)];
	Firm* firmPtr2 = (Firm*) firm_array[*((short*)b)];

	if( selected_unit_recno )
	{

		return misc.points_distance(unit_x, unit_y, firmPtr1->center_x, firmPtr1->center_y) -
			misc.points_distance(unit_x, unit_y, firmPtr2->center_x, firmPtr2->center_y);
	}

	return strcmp(firmPtr1->firm_name(), firmPtr2->firm_name());
}
//------- End of function sort_firm ------//


//------ Begin of function sort_unit ------//
//
static int sort_unit( const void *a, const void *b )
{
	Unit* unitPtr1 = (Unit*) unit_array[*((short*)a)];
	Unit* unitPtr2 = (Unit*) unit_array[*((short*)b)];

	return unitPtr1->name_id - unitPtr2->name_id;
}
//------- End of function sort_unit ------//


//------ Begin of function can_copy_caravan ------//
//
static int can_copy_caravan()
{
	return mode_unit == BROWSE_CARAVAN && unit_array.selected_recno && unit_array[unit_array.selected_recno]->unit_id == UNIT_CARAVAN;
}
//------- End of function can_copy_caravan ------//


//------ Begin of function can_copy_ship ------//
//
static int can_copy_ship()
{
	if( mode_unit != BROWSE_SHIP || !unit_array.selected_recno )
		return 0;

	Unit* unitPtr = unit_array[unit_array.selected_recno];
	return unit_res[unitPtr->unit_id]->carry_goods_capacity > 0;
}
//------- End of function can_copy_ship ------//


//------ Begin of static function arrange_list ------//
//
// Put a list that has just been created in the order of the column the player
// has chosen, if any.
//
static void arrange_list(DynArray& recnoArray, ReportType reportType, VBrowseIF& browser, short& browseRecno, const Ambition::Report::ValueOfRecord& valueOfRecord)
{
	auto recordOfRow = [&recnoArray](int row) -> int { return *(short*) recnoArray.get(row); };

	Ambition::Report::arrange( reportType, browser, browseRecno, recnoArray.size(), recordOfRow, valueOfRecord );

	std::vector<short> recnos;
	for( int i=1 ; i<=recnoArray.size() ; i++ )
		recnos.push_back( Ambition::Report::recordInRow(reportType, i, recordOfRow) );

	recnoArray.zap();
	for( short recno : recnos )
		recnoArray.linkin(&recno);
}
//------- End of static function arrange_list ------//


//------ Begin of static function trader_value ------//
//
// Return what the list of caravans or ships is sorted by when it is sorted by
// the column.
//
static Ambition::Report::Value trader_value(int unitRecno, int column)
{
	namespace Column = Ambition::Report::TraderColumn;

	Unit* unitPtr = unit_array[unitRecno];

	TradeStop* stopArray[3];
	int   stopCount;
	short *rawQtyArray, *productQtyArray;

	if( unitPtr->unit_id == UNIT_CARAVAN )
	{
		UnitCaravan* caravanPtr = (UnitCaravan*) unitPtr;

		for( int i=0 ; i<3 ; i++ )
			stopArray[i] = caravanPtr->stop_array+i;

		stopCount       = caravanPtr->stop_defined_num;
		rawQtyArray     = caravanPtr->raw_qty_array;
		productQtyArray = caravanPtr->product_raw_qty_array;
	}
	else
	{
		UnitMarine* shipPtr = (UnitMarine*) unitPtr;

		for( int i=0 ; i<3 ; i++ )
			stopArray[i] = shipPtr->stop_array+i;

		stopCount       = shipPtr->stop_defined_num;
		rawQtyArray     = shipPtr->raw_qty_array;
		productQtyArray = shipPtr->product_raw_qty_array;
	}

	switch( column )
	{
		case Column::HitPoints:
			return unitPtr->hit_points;

		case Column::Stop1:
		case Column::Stop2:
		case Column::Stop3:			// those going to the same place together, and those without the stop at the end
		{
			int stopId = column-Column::Stop1;

			if( stopId >= stopCount || firm_array.is_deleted(stopArray[stopId]->firm_recno) )
				return 1;

			return { 0, firm_array[ stopArray[stopId]->firm_recno ]->firm_name() };
		}

		case Column::Goods:
		{
			int totalQty = 0;

			for( int i=0 ; i<MAX_RAW ; i++ )
				totalQty += rawQtyArray[i];

			for( int i=0 ; i<MAX_PRODUCT ; i++ )
				totalQty += productQtyArray[i];

			return totalQty;
		}

		default:			// their number, which the list is in the order of anyway, but in 1080p those marked first
		{
			int mark = 0;

			if( unitPtr->unit_id == UNIT_CARAVAN && VideoLayout::fullHDEnabled() )
				mark = Ambition::Unit::caravanEmpty((UnitCaravan*) unitPtr) ? 2 : is_caravan_route_idle((UnitCaravan*) unitPtr);

			return unitPtr->name_id - mark * 1000000.0;
		}
	}
}
//------- End of static function trader_value ------//


//------ Begin of static function firm_value ------//
//
// Return what the list of locations is sorted by when it is sorted by the
// column.
//
static Ambition::Report::Value firm_value(int firmRecno, int column)
{
	Firm* firmPtr = firm_array[firmRecno];

	if( column == FIRM_COLUMN_LOCATION )
		return firmPtr->firm_name();

	//---- all goods that can be fetched there ----//

	switch( firmPtr->firm_id )
	{
		case FIRM_MARKET:
		{
			MarketGoods* marketGoods = firmPtr->cast_to_FirmMarket()->market_goods_array;
			float totalQty = 0;

			for( int i=0 ; i<MAX_MARKET_GOODS ; i++ )
				totalQty += marketGoods[i].stock_qty;

			return totalQty;
		}

		case FIRM_FACTORY:
			return firmPtr->cast_to_FirmFactory()->stock_qty;

		case FIRM_MINE:
			return firmPtr->cast_to_FirmMine()->stock_qty;

		default:			// a harbor lists the firms linked to it instead
		{
			FirmHarbor* firmHarbor = firmPtr->cast_to_FirmHarbor();

			return firmHarbor->linked_market_num + firmHarbor->linked_factory_num + firmHarbor->linked_mine_num;
		}
	}
}
//------- End of static function firm_value ------//
