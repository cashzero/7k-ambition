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

//Filename    : OF_MARK.CPP
//Description : Firm Market Place

#include "ambition/7kaaInterface/building.hh"
#include "ambition/7kaaInterface/draw.hh"
#include "ambition/7kaaInterface/goods.hh"

#include "OCONFIG.h"
#include <OINFO.h>
#include "OVGABUF.h"
#include <vga_util.h>
#include <OSTR.h>
#include <OBUTTON.h>
#include <OBUTT3D.h>
#include <OFONT.h>
#include <ORAWRES.h>
#include <OTOWN.h>
#include <ONATION.h>
#include <OU_CARA.h>
#include <OWORLD.h>
#include <OF_FACT.h>
#include <OF_MINE.h>
#include <OF_MARK.h>
#include <OREMOTE.h>
#include <OSE.h>
#include <OMOUSE.h>
#include "gettext.h"

//------- define static vars -------//

struct Point
{
	short	x;
	short y;
};

static Point section_point_array[] =
{
	{ 40, 30 },
	{ 29, 42 },
	{ 24, 56 },
};

static Point slot_point_array[] =
{
	{  0,  0 },
	{  6,  1 },
	{ 12,  2 },
	{  8,  6 },
	{ 14,  7 },
	{ 20,  8 },
	{ 16, 12 },
	{ 22, 13 },
	{ 28, 14 },
};

static Button3D button_hire_caravan;
static constexpr int GOODS_PER_PAGE = 3;
static Button button_clear_stock[GOODS_PER_PAGE];
static Button button_next_page;
static int displayed_market;
static int goods_page;
static int displayed_slots[GOODS_PER_PAGE];
static Button   button_switch_restock;

//--------- Begin of function FirmMarket::FirmMarket ---------//
//
FirmMarket::FirmMarket()
{
	max_stock_qty = (float) MAX_MARKET_STOCK;

	memset( market_goods_array	 , 0, sizeof(MarketGoods) * MAX_MARKET_GOODS );
	memset( market_raw_array	 , 0, sizeof(market_raw_array) );
	memset( market_product_array, 0, sizeof(market_product_array) );

	next_output_link_id	  = 0;
	next_output_firm_recno = 0;

	no_linked_town_since_date  = 0;
	last_import_new_goods_date = 0;
	// ####### patch begin Gilbert 23/1 #######//
	restock_type = RESTOCK_ANY;
	// ####### end begin Gilbert 23/1 #######//
}
//----------- End of function FirmMarket::FirmMarket -----------//


//--------- Begin of function FirmMarket::~FirmMarket ---------//
//
FirmMarket::~FirmMarket()
{
}
//----------- End of function FirmMarket::~FirmMarket -----------//


//--------- Begin of function FirmMarket::init_derived ---------//
//
void FirmMarket::init_derived()
{
	//------ redistribute town demand --------//

	town_array.distribute_demand();

	//-------- set restock_type for AI only --------//

	if( firm_ai )
	{
		Firm *firmPtr, *otherFirm;

		restock_type = RESTOCK_PRODUCT;		// default to product

		for( int i=0 ; i<linked_firm_count ; i++ )
		{
			firmPtr = firm_array[ linked_firm_array[i] ];

			//------ if this is our mine -------//

			if( firmPtr->firm_id != FIRM_MINE ||
				 firmPtr->nation_recno != nation_recno )
			{
				continue;
			}

			//--- if the mine doesn't have links to other market ---//

			int j;
			for( j=firmPtr->linked_firm_count-1 ; j>=0 ; j-- )
			{
				otherFirm = firm_array[ firmPtr->linked_firm_array[j] ];

				if( otherFirm->nation_recno == nation_recno &&
					 otherFirm->firm_recno 	 != firm_recno &&
					 otherFirm->firm_id		 == FIRM_MARKET &&
					 ((FirmMarket*)otherFirm)->is_raw_market() )
				{
					break;
				}
			}

			if( j<0 )	// if the mine doesn't have any links to other markets
			{
				restock_type = RESTOCK_RAW;
				break;
			}
		}
	}
}
//----------- End of function FirmMarket::init_derived -----------//


//--------- Begin of function FirmMarket::next_day ---------//
//
void FirmMarket::next_day()
{
	//----- call next_day() of the base class -----//

	Firm::next_day();

	//---- update trade link to harbors to towns -----//

	update_trade_link();

	//-------- input goods ----------//

	if( info.game_date%PROCESS_GOODS_INTERVAL == firm_recno%PROCESS_GOODS_INTERVAL )
	{
		input_goods(50);								// input maximum 50 qty of goods per day
		set_next_output_firm();						// set next output firm
	}

	//-------- sell goods --------//

	sell_goods();

	//------- free up unused slots -------//

	//### begin alex 24/10 ###//
	//if( info.game_date%30 == firm_recno%30 )
	//	free_unused_slot();
	//#### end alex 24/10 ####//
}
//----------- End of function FirmMarket::next_day -----------//


//--------- Begin of function FirmMarket::next_month ---------//
//
void FirmMarket::next_month()
{
	Firm::next_month();

	//------ post goods supply data ------//

	MarketGoods* marketGoods = market_goods_array;

	for( int i=0 ; i<MAX_MARKET_GOODS ; i++, marketGoods++ )
	{
		marketGoods->last_month_supply = marketGoods->cur_month_supply;
		marketGoods->cur_month_supply  = (float) 0;

		marketGoods->last_month_sale_qty = marketGoods->cur_month_sale_qty;
		marketGoods->cur_month_sale_qty  = (float) 0;
	}
}
//----------- End of function FirmMarket::next_month -----------//


//--------- Begin of function FirmMarket::next_year ---------//
//
void FirmMarket::next_year()
{
	Firm::next_year();

	//------ post goods supply data ------//

	MarketGoods* marketGoods = market_goods_array;

	for( int i=0 ; i<MAX_MARKET_GOODS ; i++, marketGoods++ )
	{
		marketGoods->last_year_sales = marketGoods->cur_year_sales;
		marketGoods->cur_year_sales  = (float) 0;
	}
}
//----------- End of function FirmMarket::next_year -----------//


//--------- Begin of function FirmMarket::put_info ---------//
//
void FirmMarket::put_info(int refreshFlag)
{
	disp_basic_info(INFO_Y1, refreshFlag);

	//--- only display market info if the player is allowed to trade with this market ---//

	put_market_info(INFO_Y1+50, refreshFlag);

	//------------------------------------------------//

	if( !config.show_ai_info && nation_recno!=nation_array.player_recno )
		return;

	disp_income(INFO_Y1+209, refreshFlag );	  // 1-display income figure

	if( refreshFlag == INFO_REPAINT )
	{
		button_hire_caravan.paint( INFO_X1, INFO_Y1+251, 'A', "HIRECARA" );

		Ambition::Draw::buttonKeybind(GETKEY(KEYEVENT_FIRM_PATROL), button_hire_caravan);
	}

	if( can_hire_caravan() )
		button_hire_caravan.enable();
	else
		button_hire_caravan.disable();
}
//----------- End of function FirmMarket::put_info -----------//


//--------- Begin of function FirmMarket::detect_info ---------//
//
int FirmMarket::detect_info()
{
	if( detect_basic_info() )
		return 1;

	if( button_next_page.detect() )
	{
		++goods_page;
		info.disp();
		return 1;
	}

	if( nation_recno != nation_array.player_recno )		// the following controls are only available for player's firms
		return 0;

	//----- detect clear stock buttons -------//

	for( int row=0; row<GOODS_PER_PAGE; ++row )
	{
		if( button_clear_stock[row].detect() )
		{
			const int i = displayed_slots[row];
			if( !remote.is_enable() )
			{
				clear_market_goods(i+1);
				info.disp();
			}
			else
			{
				// message structure : <firm recno> <zero-based goods index>
				short *shortPtr = (short *)remote.new_send_queue_msg(MSG_F_MARKET_SCRAP, sizeof(short)+sizeof(short) );
				shortPtr[0] = firm_recno;
				shortPtr[1] = i;
			}
			se_ctrl.immediate_sound("TURN_OFF");
			return 1;
		}
	}

	if( button_switch_restock.detect() )
	{
		if( !remote.is_enable() )
		{
			switch_restock();
		}
		else
		{
			// message structure : <firm recno>
			short *shortPtr = (short *)remote.new_send_queue_msg(MSG_F_MARKET_RESTOCK, sizeof(short) );
			shortPtr[0] = firm_recno;
		}
		se_ctrl.immediate_sound("TURN_OFF");
		return 1;
	}

	//----- detect hire caravan button -------//

	if( button_hire_caravan.detect(GETKEY(KEYEVENT_FIRM_PATROL)) )
	{
		hire_caravan(COMMAND_PLAYER);

		Ambition::Building::playCaravanHireSound(this);

		return 1;
	}

	return 0;
}
//----------- End of function FirmMarket::detect_info -----------//


//------- Begin of function FirmMarket::can_hire_caravan -------//
//
// return: <int> 0 - if there is no more caravan we can hire
//					 >0 - the number of new caravans we can hire.
//
int FirmMarket::can_hire_caravan()
{
	Nation* nationPtr = nation_array[nation_recno];

	if( nationPtr->cash < 0 )
		return 0;

	int supportedCaravan = nationPtr->total_population / POPULATION_PER_CARAVAN;
	int caravanCount 		= unit_res[UNIT_CARAVAN]->nation_unit_count_array[nation_recno-1];

	if( supportedCaravan > caravanCount )
		return supportedCaravan - caravanCount;
	else
		return 0;
}
//-------- End of function FirmMarket::can_hire_caravan --------//


//--------- Begin of function FirmMarket::hire_caravan ---------//
//
short FirmMarket::hire_caravan(char remoteAction)
{
	if( !can_hire_caravan() )
		return 0;

	//---------------------------------------//

	Nation *nationPtr = nation_array[nation_recno];

	if(!remoteAction && remote.is_enable())
	{
		// packet structure : <town recno>
		short *shortPtr = (short *) remote.new_send_queue_msg(MSG_F_MARKET_HIRE_CARA, sizeof(short));
		*shortPtr = firm_recno;
		return 0;
	}

	//---------- add the unit now -----------//

	int unitRecno = create_unit( UNIT_CARAVAN );

	UnitCaravan* unitCaravan = (UnitCaravan*)unit_array[unitRecno];

	unitCaravan->loyalty = 100;
	unitCaravan->set_stop( 1, loc_x1, loc_y1, COMMAND_AUTO );

	//---------- deduct cash for the caravan's cost ----------//

	if(unitCaravan)
		return unitCaravan->sprite_recno;
	else
		return 0;
}
//----------- End of function FirmMarket::hire_caravan -----------//


//--------- Begin of function FirmMarket::put_market_info ---------//
//
void FirmMarket::put_market_info(int dispY1, int refreshFlag)
{
	static char lastNoTrade;

	//--- only display market info if the player is allowed to trade with this market ---//

	char noTrade;

	if( nation_array.player_recno )
		noTrade = nation_array[nation_recno]->get_relation(nation_array.player_recno)->trade_treaty==0;
	else
		noTrade = 0;		// the player has been destroyed

	if( config.show_ai_info )
		noTrade = 0;

	if( lastNoTrade != noTrade )
	{
		lastNoTrade = noTrade;

		if( refreshFlag == INFO_UPDATE )
		{
			info.disp();
			return;
		}
	}

	if( refreshFlag == INFO_REPAINT )
	{
		button_next_page.reset();
		for( auto& button : button_clear_stock )
			button.reset();
	}

	if( noTrade )
	{
		if( refreshFlag == INFO_REPAINT )
		{
			vga_util.d3_panel_up( INFO_X1, dispY1, INFO_X2, dispY1+51 );
			font_san.put_paragraph( INFO_X1, dispY1+8, INFO_X2, dispY1+51, _("You're not permitted to trade with this market."), 4, 1, 1, Font::CENTER_JUSTIFY );
		}

		return;
	}

	//-----------------------------------------------------//

	// Page through occupied slots only, raw materials first and then products,
	// so goods keep their place whichever slot they arrived in. Clearing a row
	// must use its original index.
	if( refreshFlag == INFO_REPAINT )
	{
		const std::vector<int> slots = Ambition::Goods::stockedMarketSlots(this);
		const int count = (int) slots.size();

		const int pageCount = (count + GOODS_PER_PAGE - 1) / GOODS_PER_PAGE;
		if( displayed_market != firm_recno || goods_page >= pageCount )
			goods_page = 0;
		displayed_market = firm_recno;

		for( int row=0; row<GOODS_PER_PAGE; ++row )
		{
			const int index = goods_page * GOODS_PER_PAGE + row;
			displayed_slots[row] = index < count ? slots[index] : -1;
		}

		if( pageCount > 1 )
		{
			String label;
			label = goods_page + 1;
			label += " / ";
			label += pageCount;
			label += "  >";
			button_next_page.paint_text(INFO_X2-79, INFO_Y1+258, INFO_X2, INFO_Y1+282, label);
		}
	}

	String str;
	int y = dispY1;
	for( int i=0; i<GOODS_PER_PAGE; ++i, y+=53 )
	{
		if( refreshFlag == INFO_REPAINT )
			vga_util.d3_panel_up( INFO_X1, y, INFO_X2, y+51 );

		if( displayed_slots[i] < 0 )
			continue;

		MarketGoods* marketGoods = market_goods_array + displayed_slots[i];
		char* bitmapPtr;
		if( marketGoods->raw_id )
		{
			str = _(raw_res[marketGoods->raw_id]->name);
			bitmapPtr = raw_res.small_raw_icon(marketGoods->raw_id);
		}
		else if( marketGoods->product_raw_id )
		{
			str = raw_res.product_name(marketGoods->product_raw_id);
			bitmapPtr = raw_res.small_product_icon(marketGoods->product_raw_id);
		}
		else
		{
			button_clear_stock[i].reset();
			continue;
		}

		int x = INFO_X1+2;

		if( refreshFlag == INFO_REPAINT )
		{
			vga_front.put_bitmap_trans( x+3, y+4, bitmapPtr );
			font_san.put( x+19, y+4, str );

			if( nation_recno == nation_array.player_recno )
			{
				button_clear_stock[i].paint_text( INFO_X2-46, y+2, INFO_X2-3, y+19, _("Clear") );	// Clear Stock
				button_clear_stock[i].set_help_code( "MK_CLEAR" );
			}
		}

		x+=3;
		int ty=y+18;

		str  = (int) marketGoods->stock_qty;
		str += "/";
		str += (int) max_stock_qty;

		font_san.field( x, ty, _("Stock"), x+60, str, x+119, refreshFlag, "MK_STOCK" );

		font_san.field( x, ty+16, _("Sales"), x+60, (int) marketGoods->sales_365days(), 2,
							 x+104, refreshFlag, "MK_SALES" );

		x+=105;

		// ####### patch begin Gilbert 16/3 #########//
		//font_san.field( x, ty+16, "Demand", x+70, (int) marketGoods->month_demand, 1,
		//					 INFO_X2-2, refreshFlag, "MK_DEMAN" );
		font_san.field( x, ty+16, _("Demand"), x+67, (int) marketGoods->month_demand, 1,
							 INFO_X2-1, refreshFlag, "MK_DEMAN" );
		// ####### patch end Gilbert 16/3 #########//
	}
}
//----------- End of function FirmMarket::put_market_info -----------//


const char *restocking_msg[] =
{
	N_("Any"),
	N_("Factory"),
	N_("Mine"),
	N_("None"),
};
//--------- Begin of function FirmMarket::disp_income ---------//
//
// Display monthly expense information.
//
void FirmMarket::disp_income(int dispY1, int refreshFlag)
{
	if( refreshFlag == INFO_REPAINT )
		vga_util.d3_panel_up( INFO_X1, dispY1, INFO_X2, dispY1+39 );

	int x=INFO_X1+4, y=dispY1+4;

	font_san.field( x, y, _("Yearly Income"), x+110, (int) income_365days(), 2, x+200, refreshFlag, "MK_INCOM" );
	font_san.field( x, y+16, _("Restock From"), x+110, restocking_msg[restock_type], x+200, refreshFlag, "MK_RSTKF" );

	if( nation_recno == nation_array.player_recno )
	{
		button_switch_restock.paint_text( INFO_X2-20, y+18, INFO_X2-3, y+36, ">" );	// change restocking
		button_switch_restock.set_help_code( "MK_RSTKS" );
	}
}
//----------- End of function FirmMarket::disp_income -----------//


//------- Begin of function FirmMarket::draw -----------//
//
// Draw product stocks.
//
void FirmMarket::draw(int displayLayer)
{
	Firm::draw(displayLayer);

	if( under_construction )
		return;

	if( displayLayer == 1)
	{
		//------- draw market goods cargoes ---------//

		int   	 		i, j, x, y, cargoCount, sectionId=0;
		MarketGoods*	marketGoods;
		char* 			iconPtr;

		// Share the three painted cargo areas when the market carries more goods.
		const int sections = sizeof(section_point_array) / sizeof(section_point_array[0]);
		const int count = MAX_MARKET_GOODS - free_slot_count();
		const int perSection = MAX(1, (count + sections - 1) / sections);
		const int slots = MAX_CARGO / perSection;

		for( i=0, marketGoods=market_goods_array ; i<MAX_MARKET_GOODS ; i++, marketGoods++ )
		{
			if( marketGoods->raw_id )
				iconPtr = raw_res.small_raw_icon(marketGoods->raw_id);

			else if( marketGoods->product_raw_id )
				iconPtr = raw_res.small_product_icon(marketGoods->product_raw_id);

			else
				continue;

			//------- draw cargo on the firm bitmap buffer --------//

			cargoCount = slots * (int)marketGoods->stock_qty/(int)max_stock_qty;
			cargoCount = MAX(1, MIN(slots, cargoCount));

			x = ZOOM_X1 + (loc_x1-world.zoom_matrix->top_x_loc) * ZOOM_LOC_WIDTH + section_point_array[sectionId / perSection].x;
			y = ZOOM_Y1 + (loc_y1-world.zoom_matrix->top_y_loc) * ZOOM_LOC_HEIGHT + section_point_array[sectionId / perSection].y;

			const int first = (sectionId % perSection) * slots;
			++sectionId;

			for( j=first; j<first+cargoCount; ++j )
			{
				world.zoom_matrix->put_bitmap_clip(x+slot_point_array[j].x, y+slot_point_array[j].y, iconPtr );
			}
		}
	}
}
//--------- End of function FirmMarket::draw -----------//


//--------- Begin of function FirmMarket::input_goods ---------//
//
// Input goods from factories and mines.
//
// <int> maxInputQty - maximum goods can be inputed in this call.
//
void FirmMarket::input_goods(int maxInputQty)
{
	// supplier is a mine or factory; both keep their output in stock_qty.
	auto receive = [this, maxInputQty](Firm* supplier, float& stockQty, short nextOutputFirmRecno, bool isRaw, int goodsId)
	{
		if( !goodsId )
			return;

		MarketGoods* goods = isRaw ? market_raw_array[goodsId-1] : market_product_array[goodsId-1];
		if( !goods )
		{
			if( stockQty > 0 )
				stock_goods(isRaw, goodsId);
			return;
		}

		if( goods->stock_qty == max_stock_qty )
		{
			// A full market still has a direct supplier.
			goods->cur_month_supply++;
			return;
		}

		if( nextOutputFirmRecno != firm_recno || stockQty <= 0 )
			return;

		const float available = MIN(stockQty, maxInputQty);
		const float inputQty = MIN(available, max_stock_qty - goods->stock_qty);
		stockQty -= inputQty;
		goods->stock_qty += inputQty;
		goods->cur_month_supply += inputQty;

		if( supplier->nation_recno != nation_recno )
			nation_array[nation_recno]->import_goods(isRaw ? IMPORT_RAW : IMPORT_PRODUCT,
				supplier->nation_recno, inputQty * (isRaw ? RAW_PRICE : PRODUCT_PRICE));
	};

	for( int t=0; t<linked_firm_count; ++t )
	{
		if( linked_firm_enable_array[t] != LINK_EE )
			continue;

		Firm* supplier = firm_array[linked_firm_array[t]];
		if( supplier->firm_id == FIRM_MINE && is_raw_market() )
		{
			auto* mine = supplier->cast_to_FirmMine();
			receive(mine, mine->stock_qty, mine->next_output_firm_recno, true, mine->raw_id);
		}
		else if( supplier->firm_id == FIRM_FACTORY && is_retail_market() )
		{
			auto* factory = supplier->cast_to_FirmFactory();
			receive(factory, factory->stock_qty, factory->next_output_firm_recno, false, factory->product_raw_id);
		}
	}
}
//----------- End of function FirmMarket::input_goods -----------//


// Keep a good's demand and sales history even while its stock is zero.
// There is room for every distinct good, so a new one never needs to evict another.
MarketGoods* FirmMarket::stock_goods(bool isRaw, int goodsId)
{
	err_when(goodsId < 1 || goodsId > (isRaw ? MAX_RAW : MAX_PRODUCT));
	MarketGoods*& entry = isRaw ? market_raw_array[goodsId-1] : market_product_array[goodsId-1];
	if( entry )
		return entry;

	for( auto& goods : market_goods_array )
	{
		if( goods.raw_id || goods.product_raw_id )
			continue;

		goods = {};
		if( isRaw )
			goods.raw_id = goodsId;
		else
			goods.product_raw_id = goodsId;
		entry = &goods;
		if( firm_array.selected_recno == firm_recno )
			info.disp();
		return entry;
	}

	err_here();
	return nullptr;
}


//------- Begin of function FirmMarket::sell_goods -----------//
//
// Sell products to consumers. Called by Town::sell_goods()
//
void FirmMarket::sell_goods()
{
	//----------- sell products now ------------//

	int   	 		i;
	float			   saleQty;
	MarketGoods*	marketGoods;

	for( i=0, marketGoods=market_goods_array ; i<MAX_MARKET_GOODS ; i++, marketGoods++ )
	{
		if( marketGoods->product_raw_id && marketGoods->stock_qty > 0 )
		{
			saleQty = MIN(marketGoods->month_demand/30, marketGoods->stock_qty);

			marketGoods->stock_qty -= saleQty;

			marketGoods->cur_month_sale_qty += saleQty;
			marketGoods->cur_year_sales  	  += saleQty * CONSUMER_PRICE;

			add_income(INCOME_SELL_GOODS, saleQty * CONSUMER_PRICE);
		}
	}
}
//--------- End of function FirmMarket::sell_goods -----------//


//------- Begin of function FirmMarket::free_unused_slot -----------//
//
// Free up unused slots (those with sales==0 and stock_qty==0)
//
void FirmMarket::free_unused_slot()
{
	int   	 		i;
	MarketGoods*	marketGoods;

	for( i=0, marketGoods=market_goods_array ; i<MAX_MARKET_GOODS ; i++, marketGoods++ )
	{
		if( marketGoods->product_raw_id || marketGoods->raw_id )
		{
			if( marketGoods->sales_365days()==0 &&
				 marketGoods->supply_30days()==0 &&
				 marketGoods->stock_qty==0 )
			{
				clear_market_goods(i+1);
			}
		}
	}
}
//--------- End of function FirmMarket::free_unused_slot -----------//


//------- Begin of function FirmMarket::clear_market_goods ------//
void FirmMarket::clear_market_goods(int position)
{
	if( position < 1 || position > MAX_MARKET_GOODS )
		return;

	MarketGoods& goods = market_goods_array[position-1];
	if( goods.raw_id )
		market_raw_array[goods.raw_id-1] = nullptr;
	else if( goods.product_raw_id )
		market_product_array[goods.product_raw_id-1] = nullptr;
	goods = {};
}
//--------- End of function FirmMarket::clear_market_goods -----------//


//------- Begin of function FirmMarket::set_next_output_firm ------//
//
// Set next_output_firm_recno, the recno of the linked firm
// to which this firm is going to output goods.
//
void FirmMarket::set_next_output_firm()
{
	int i, firmRecno, firmId;

	for( i=0 ; i<linked_firm_count ; i++ )		// MAX tries
	{
		if( ++next_output_link_id > linked_firm_count )    // next firm in the link
			next_output_link_id = 1;

		if( linked_firm_enable_array[next_output_link_id-1] == LINK_EE )
		{
			firmRecno = linked_firm_array[next_output_link_id-1];
			firmId 	 = firm_array[firmRecno]->firm_id;

			if( firmId==FIRM_FACTORY )
			{
				next_output_firm_recno = firmRecno;
				return;
			}
		}
	}

	next_output_firm_recno = 0;		// this mine has no linked output firms
}
//-------- End of function FirmMarket::set_next_output_firm ---------//


//------- Begin of function FirmMarket::stock_value_index ------//
//
// For AI, return a 0-100 index number telling the total value
// of the market's stock.
//
int FirmMarket::stock_value_index()
{
	int   	 		i;
	float				totalValue = (float) 0;
	MarketGoods*	marketGoods;

	for( i=0, marketGoods=market_goods_array ; i<MAX_MARKET_GOODS ; i++, marketGoods++ )
	{
		if( marketGoods->raw_id )
		{
			totalValue += marketGoods->stock_qty * RAW_PRICE;
		}
		else if( marketGoods->product_raw_id )
		{
			totalValue += marketGoods->stock_qty * PRODUCT_PRICE;
		}
	}

	return 100 * (int)totalValue / ((MAX_RAW * RAW_PRICE + MAX_PRODUCT * PRODUCT_PRICE) * MAX_MARKET_STOCK);
}
//-------- End of function FirmMarket::stock_value_index ---------//


//--------- Begin of function FirmMarket::free_slot_count ---------//
//
// Count the number of free slots available in the market.
//
int FirmMarket::free_slot_count()
{
	MarketGoods* marketGoods = market_goods_array;
	int			 freeSlotCount = 0;

	for( int i=0 ; i<MAX_MARKET_GOODS ; i++, marketGoods++ )
	{
		if( !marketGoods->raw_id && !marketGoods->product_raw_id )
			freeSlotCount++;
	}

	return freeSlotCount;
}
//----------- End of function FirmMarket::free_slot_count -----------//


//----- Begin of function FirmMarket::update_trade_link -----//
//
// Update the status of links to harbors and towns based
// on the current trade treaty status. 
//
void FirmMarket::update_trade_link()
{
	Nation* ownNation = nation_array[nation_recno];
	int tradeTreaty;

	//------ update links to harbors -----//

	Firm* firmPtr;

	int i;
	for( i=0 ; i<linked_firm_count ; i++ )
	{
		 firmPtr = firm_array[linked_firm_array[i]];

		 if( firmPtr->firm_id != FIRM_HARBOR )
			 continue;

		 tradeTreaty = ownNation->get_relation(firmPtr->nation_recno)->trade_treaty || firmPtr->nation_recno==nation_recno;

		 if( linked_firm_enable_array[i] != (tradeTreaty ? LINK_EE : LINK_DD) )
			 toggle_firm_link( i+1, tradeTreaty, COMMAND_AUTO, 1 );					// 1-toggle both side
	}

	//------ update links to towns -----//

	Town* townPtr;

	for( i=0 ; i<linked_town_count ; i++ )
	{
		 townPtr = town_array[linked_town_array[i]];

		 if( !townPtr->nation_recno )
			 continue;

		 tradeTreaty = ownNation->get_relation(townPtr->nation_recno)->trade_treaty || townPtr->nation_recno==nation_recno;

		 if( linked_town_enable_array[i] != (tradeTreaty ? LINK_EE : LINK_DD) )
			 toggle_town_link( i+1, tradeTreaty, COMMAND_AUTO, 1 );					// 1-toggle both side
	}
}
//------ End of function FirmMarket::update_trade_link -----//


//----- Begin of function FirmMarket::is_raw_market -----//
//
int FirmMarket::is_raw_market()
{
	if( restock_type == RESTOCK_RAW )
		return 1;
	if( restock_type == RESTOCK_ANY )
		return 1;
	return 0;
}
//------ End of function FirmMarket::is_raw_market -----//


//----- Begin of function FirmMarket::is_retail_market -----//
//
int FirmMarket::is_retail_market()
{
	if( restock_type == RESTOCK_PRODUCT )
		return 1;
	if( restock_type == RESTOCK_ANY )
		return 1;
	return 0;
}
//------ End of function FirmMarket::is_raw_market -----//


//----- Begin of function FirmMarket::switch_restock -----//
//
void FirmMarket::switch_restock()
{
	if( ++restock_type > RESTOCK_NONE )
		restock_type = RESTOCK_ANY;
	if( firm_array.selected_recno == firm_recno )
		info.disp();
}
//------ End of function FirmMarket::switch_restock -----//
