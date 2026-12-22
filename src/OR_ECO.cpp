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

//Filename    : OINFOECO.CPP
//Description : Economy information screen

#include "ambition/7kaaInterface/input.hh"
#include "ambition/7kaaInterface/report.hh"

#include <OSYS.h>
#include <OFONT.h>
#include <OVBROWIF.h>
#include <ONATION.h>
#include <OINFO.h>
#include "gettext.h"

//------------- Define coordinations -----------//

#define INCOME_BROWSE_X1 (ZOOM_X1+6)
#define INCOME_BROWSE_Y1 (ZOOM_Y1+6)
#define INCOME_BROWSE_X2 (ZOOM_X2-6)
#define INCOME_BROWSE_Y2 (INCOME_BROWSE_Y1+report_row(186))

#define EXPENSE_BROWSE_X1 (ZOOM_X1+6)
#define EXPENSE_BROWSE_Y1 (INCOME_BROWSE_Y2+6)
#define EXPENSE_BROWSE_X2 (ZOOM_X2-6)
#define EXPENSE_BROWSE_Y2 (ZOOM_Y2-30)

// Amounts start 20 pixels into the column under their heading.
#define AMOUNT_COLUMN report_col(350)

//----------- Define static variables ----------//

static VBrowseIF browse_income, browse_expense;

// The columns of both lists, by which they can be sorted
enum { ECONOMY_COLUMN_ITEM=1, ECONOMY_COLUMN_AMOUNT };

using Ambition::Input::ReportType;
using Ambition::Report::Order;

//----------- Define static functions ----------//

static void put_income_rec(int recNo, int x, int y, int refreshFlag);
static void put_expense_rec(int recNo, int x, int y, int refreshFlag);
static int  income_filter(int recNo=0);
static int  expense_filter(int recNo=0);
static const char* income_des(int incomeType);
static const char* expense_des(int expenseType);
static void arrange_income();
static void arrange_expense();
static Ambition::Report::Value income_value(int incomeType, int column);
static Ambition::Report::Value expense_value(int expenseType, int column);

static void disp_total();

//--------- Begin of function Info::disp_economy ---------//
//
void Info::disp_economy(int refreshFlag)
{
	arrange_income();
	arrange_expense();

	//------- display the income report -------//

	int x=INCOME_BROWSE_X1+9;
	int y=INCOME_BROWSE_Y1+4;

	vga_back.d3_panel_up(INCOME_BROWSE_X1, INCOME_BROWSE_Y1, INCOME_BROWSE_X2, INCOME_BROWSE_Y1+20 );

	Ambition::Report::printHeading( ReportType::EconomyIncomes, ECONOMY_COLUMN_ITEM, Order::Ascending, x, y, x+AMOUNT_COLUMN, _("Income Item") );
	Ambition::Report::printHeading( ReportType::EconomyIncomes, ECONOMY_COLUMN_AMOUNT, Order::Descending, x+AMOUNT_COLUMN, y, INCOME_BROWSE_X2-4, _("Yearly Income") );

	int incomeCount = income_filter();

	if( refreshFlag == INFO_REPAINT )
	{
		browse_income.init( INCOME_BROWSE_X1, INCOME_BROWSE_Y1+22, INCOME_BROWSE_X2, INCOME_BROWSE_Y2-20,
								0, 16, incomeCount, put_income_rec, 1 );

		browse_income.open(browse_income_recno);		// if refreshFlag is INFO_UPDATE, keep the original top_rec_no of the browser
	}
	else
	{
		browse_income.paint();
		browse_income.open(browse_income_recno, incomeCount);
	}

	//------- display the expense report -------//

	x=EXPENSE_BROWSE_X1+9;
	y=EXPENSE_BROWSE_Y1+4;

	vga_back.d3_panel_up(EXPENSE_BROWSE_X1, EXPENSE_BROWSE_Y1, EXPENSE_BROWSE_X2, EXPENSE_BROWSE_Y1+20 );

	Ambition::Report::printHeading( ReportType::EconomyExpenses, ECONOMY_COLUMN_ITEM, Order::Ascending, x, y, x+AMOUNT_COLUMN, _("Expense Item") );
	Ambition::Report::printHeading( ReportType::EconomyExpenses, ECONOMY_COLUMN_AMOUNT, Order::Descending, x+AMOUNT_COLUMN, y, EXPENSE_BROWSE_X2-4, _("Yearly Expense") );

	if( refreshFlag == INFO_REPAINT )
	{
		browse_expense.init( EXPENSE_BROWSE_X1, EXPENSE_BROWSE_Y1+22, EXPENSE_BROWSE_X2, EXPENSE_BROWSE_Y2-20,
							0, 16, EXPENSE_TYPE_COUNT, put_expense_rec, 1 );

		browse_expense.open(browse_expense_recno);		// if refreshFlag is INFO_UPDATE, keep the original top_rec_no of the browser
	}
	else
	{
		browse_expense.paint();
		browse_expense.open(browse_expense_recno, EXPENSE_TYPE_COUNT);		// if refreshFlag is INFO_UPDATE, keep the original top_rec_no of the browser
	}

	//--------- display total ----------//

	disp_total();
}
//----------- End of function Info::disp_economy -----------//


//--------- Begin of function Info::detect_economy ---------//
//
void Info::detect_economy()
{
	arrange_income();
	arrange_expense();

	if( Ambition::Report::detectHeadings(ReportType::EconomyIncomes) || Ambition::Report::detectHeadings(ReportType::EconomyExpenses) )
		return;

	Ambition::Input::detectReportScroll(Ambition::Input::ReportType::EconomyIncomes, browse_income, browse_income_recno);

	if( browse_income.detect() )
		browse_income_recno = browse_income.recno();

	Ambition::Input::detectReportScroll(Ambition::Input::ReportType::EconomyExpenses, browse_expense, browse_expense_recno);

	if( browse_expense.detect() )
		browse_expense_recno = browse_expense.recno();
}
//----------- End of function Info::detect_economy -----------//


//--------- Begin of static function disp_total ---------//
//
static void disp_total()
{
	//--- calculate the total income and expense ----//

	float totalIncome  = (float) 0;
	float totalExpense = (float) 0;

	Nation* nationPtr = nation_array[info.viewing_nation_recno];

	int i;
	for( i=0 ; i<INCOME_TYPE_COUNT ; i++ )
		totalIncome  += nationPtr->income_365days(i);

	for( i=0 ; i<EXPENSE_TYPE_COUNT ; i++ )
		totalExpense += nationPtr->expense_365days(i);

	//---------- display total income ----------//

	vga_back.d3_panel_up(INCOME_BROWSE_X1, INCOME_BROWSE_Y2-18, INCOME_BROWSE_X2, INCOME_BROWSE_Y2 );

	int x=INCOME_BROWSE_X1+9;
	int y=INCOME_BROWSE_Y2-16;

	font_san.put( x, y, _("Total Yearly Income") );
	font_san.put( x+AMOUNT_COLUMN+20, y, misc.format( (int) totalIncome, 2 ) );

	//---------- display total expense ----------//

	vga_back.d3_panel_up(EXPENSE_BROWSE_X1, EXPENSE_BROWSE_Y2-18, EXPENSE_BROWSE_X2, EXPENSE_BROWSE_Y2 );

	x=EXPENSE_BROWSE_X1+9;
	y=EXPENSE_BROWSE_Y2-16;

	font_san.put( x, y, _("Total Yearly Expenses") );
	font_san.put( x+AMOUNT_COLUMN+20, y, misc.format( (int) totalExpense, 2 ) );

	//----------- display the balance --------//

	y=EXPENSE_BROWSE_Y2+7;

	vga_back.d3_panel_up(EXPENSE_BROWSE_X1, EXPENSE_BROWSE_Y2+4, EXPENSE_BROWSE_X2, ZOOM_Y2-6 );

	font_san.put( x, y, _("Yearly Balance") );
	font_san.put( x+AMOUNT_COLUMN+20, y, misc.format( (int)(totalIncome-totalExpense), 2 ) );
}
//----------- End of static function disp_total -----------//


//-------- Begin of static function put_income_rec --------//
//
static void put_income_rec(int recNo, int x, int y, int refreshFlag)
{
	int incomeType = Ambition::Report::recordInRow(ReportType::EconomyIncomes, recNo, income_filter);

	x+=3;
	y+=3;

	Nation* nationPtr = nation_array[info.viewing_nation_recno];

	font_san.put( x    , y, income_des(incomeType) );
	font_san.put( x+AMOUNT_COLUMN+20, y, misc.format( (int) nationPtr->income_365days(incomeType-1), 2 ) );
}
//----------- End of static function put_income_rec -----------//


//-------- Begin of static function put_expense_rec --------//
//
static void put_expense_rec(int recNo, int x, int y, int refreshFlag)
{
	int expenseType = Ambition::Report::recordInRow(ReportType::EconomyExpenses, recNo, expense_filter);

	x+=3;
	y+=3;

	Nation* nationPtr = nation_array[info.viewing_nation_recno];

	font_san.put( x    , y, expense_des(expenseType) );
	font_san.put( x+AMOUNT_COLUMN+20, y, misc.format( (int) nationPtr->expense_365days(expenseType-1), 2 ) );
}
//----------- End of static function put_expense_rec -----------//


//-------- Begin of static function income_filter --------//
//
// Return the no. of income types to display, or when <int> recNo is given, the
// income type of that record. The types are counted from 1.
//
static int income_filter(int recNo)
{
	int incomeCount = INCOME_TYPE_COUNT-1;		// only display the cheat income if it amount is > 0

	if( nation_array[info.viewing_nation_recno]->income_365days(INCOME_CHEAT) > 0 &&
		 (sys.testing_session || info.viewing_nation_recno == nation_array.player_recno) )		// only display cheat amount in debug mode or cheat amount of the player's kingdom, do not display cheat amount on AI kingdoms
	{
		incomeCount = INCOME_TYPE_COUNT;
	}

	return recNo ? recNo : incomeCount;
}
//----------- End of static function income_filter -----------//


//-------- Begin of static function income_des --------//
//
static const char* income_des(int incomeType)
{
	//----- define income descriptions ------//

	static const char* income_des_array[INCOME_TYPE_COUNT] =
	{
		N_("Sale of Goods"),
		N_("Exports"),
		N_("Taxes"),
		N_("Recovered Treasure"),
		N_("Worker Income"),
		N_("Sale of Buildings"),
		N_("Aid/Tribute from Other Kingdoms"),
		N_("Cheating"),
	};

	return _(income_des_array[incomeType-1]);
}
//----------- End of static function income_des -----------//


//-------- Begin of static function arrange_income --------//
//
static void arrange_income()
{
	Ambition::Report::arrange( ReportType::EconomyIncomes, browse_income, info.browse_income_recno, income_filter(), income_filter, income_value );
}
//----------- End of static function arrange_income -----------//


//-------- Begin of static function income_value --------//
//
// Return what the income list is sorted by when it is sorted by the column.
//
static Ambition::Report::Value income_value(int incomeType, int column)
{
	if( column == ECONOMY_COLUMN_AMOUNT )
		return (int) nation_array[info.viewing_nation_recno]->income_365days(incomeType-1);

	return income_des(incomeType);
}
//----------- End of static function income_value -----------//


//-------- Begin of static function expense_filter --------//
//
// Return the no. of expense types to display, or when <int> recNo is given, the
// expense type of that record. The types are counted from 1.
//
static int expense_filter(int recNo)
{
	return recNo ? recNo : EXPENSE_TYPE_COUNT;
}
//----------- End of static function expense_filter -----------//


//-------- Begin of static function expense_des --------//
//
static const char* expense_des(int expenseType)
{
	//----- define expense descriptions -------//

	static const char* expense_des_array[EXPENSE_TYPE_COUNT] =
	{
		N_("General Costs"),
		N_("Spy Costs"),
		N_("Other Mobile Human Unit Costs"),
		N_("Caravan Costs"),
		N_("Weapons Costs"),
		N_("Ship Costs"),
		N_("Buildings Costs"),
		N_("Training Units"),
		N_("Hiring Units"),
		N_("Honoring Units"),
		N_("Foreign Worker Salaries"),
		N_("Grants to Your Villagers"),
		N_("Grants to Other Villagers"),
		N_("Imports"),
		N_("Aid/Tribute to Other Kingdoms"),
		N_("Bribes"),
	};

	return _(expense_des_array[expenseType-1]);
}
//----------- End of static function expense_des -----------//


//-------- Begin of static function arrange_expense --------//
//
static void arrange_expense()
{
	Ambition::Report::arrange( ReportType::EconomyExpenses, browse_expense, info.browse_expense_recno, expense_filter(), expense_filter, expense_value );
}
//----------- End of static function arrange_expense -----------//


//-------- Begin of static function expense_value --------//
//
// Return what the expense list is sorted by when it is sorted by the column.
//
static Ambition::Report::Value expense_value(int expenseType, int column)
{
	if( column == ECONOMY_COLUMN_AMOUNT )
		return (int) nation_array[info.viewing_nation_recno]->expense_365days(expenseType-1);

	return expense_des(expenseType);
}
//----------- End of static function expense_value -----------//
