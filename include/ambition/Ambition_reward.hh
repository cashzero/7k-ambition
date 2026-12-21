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
 * Header file for Ambition::Reward.
 *
 * Buttons on the Military report that reward the player's Generals for what
 * they have earned by fighting, without having to open each Fort.
 *
 * Unit::update_loyalty() holds down the loyalty of a General whose contribution
 * has not been rewarded.  These buttons give the same rewards as the Reward
 * button of the General, as many as it takes to make up for that.
 */

#pragma once

class Unit;


namespace Ambition::Reward {

/** Call once each time the report is drawn, before drawing the buttons. */
void beginReport(
);

/**
 * Draw the button that rewards all the Generals of the player who are owed a
 * reward, if there are any.
 *
 * @return Whether there is a button.
 */
bool drawAllButton(
  const int centre,
  const int top
);

/** Draw the button that rewards a General, if they are owed a reward. */
void drawGeneralButton(
  const ::Unit* _7kaaUnit,
  const int left,
  const int top
);

/**
 * Attach the tooltips of the buttons that were last drawn.  The report is only
 * drawn every other frame, but tooltips must be attached every frame.
 */
void attachTooltips(
);

/**
 * Reward the Generals whose button is clicked.
 *
 * @return Whether the mouse is over a button, so nothing else should react.
 */
bool detectButtons(
);

} // namespace Ambition::Reward
