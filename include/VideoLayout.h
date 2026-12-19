// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

namespace VideoLayout {

struct Size {
	int width;
	int height;
};

constexpr Size classic{800, 600};
constexpr Size fullHD{1920, 1080};
constexpr int sidebarWidth = 224;
constexpr int headerHeight = 56;

// The world uses the selected size. Full-screen menu artwork stays at 800x600.
extern Size game;
extern Size screen;

inline bool fullHDEnabled()
{
	return game.width == fullHD.width;
}

inline int sidebarOffset()
{
	return game.width - classic.width;
}

// Reports cover the whole world view, which is 576x544 in the classic layout.
constexpr Size classicReport{classic.width - sidebarWidth, classic.height - headerHeight};

inline Size report()
{
	return {game.width - sidebarWidth, game.height - headerHeight};
}

// Report layouts give their sizes and column positions for the classic view.
// These stretch such a distance across a larger view in proportion to the
// space inside the report panels, which keep a 6-pixel margin on each side.
// In the classic view they return the distance unchanged.
inline int reportColumn(int classicOffset)
{
	return classicOffset * (report().width - 12) / (classicReport.width - 12);
}

inline int reportRow(int classicOffset)
{
	return classicOffset * (report().height - 12) / (classicReport.height - 12);
}

}
