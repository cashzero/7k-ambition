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

#include "ambition/7kaaInterface/market.hh"

#include <OINFO.h>
#include <ORAWRES.h>
#include <OTOWN.h>
#include <ONATION.h>
#include <OU_CARA.h>
#include <OWORLD.h>
#include <OF_FACT.h>
#include <OF_MINE.h>
#include <OF_MARK.h>
#include <OREMOTE.h>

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

	Ambition::Market::drawPanel(this, refreshFlag);
}
//----------- End of function FirmMarket::put_info -----------//


//--------- Begin of function FirmMarket::detect_info ---------//
//
int FirmMarket::detect_info()
{
	if( detect_basic_info() )
		return 1;

	return Ambition::Market::detectPanel(this);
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
// Move on to the next restock type, for MSG_F_MARKET_RESTOCK.
//
void FirmMarket::switch_restock()
{
	if( ++restock_type > RESTOCK_NONE )
		restock_type = RESTOCK_ANY;
	if( firm_array.selected_recno == firm_recno )
		info.disp();
}
//------ End of function FirmMarket::switch_restock -----//


//------ Begin of function FirmMarket::set_restock -----//
//
// <int> restockType - where the market restocks from: RESTOCK_ANY,
//                     RESTOCK_PRODUCT, RESTOCK_RAW or RESTOCK_NONE.
//
void FirmMarket::set_restock(int restockType)
{
	if( restockType < RESTOCK_ANY || restockType > RESTOCK_NONE )
		return;

	restock_type = restockType;
	if( firm_array.selected_recno == firm_recno )
		info.disp();
}
//------ End of function FirmMarket::set_restock -----//
