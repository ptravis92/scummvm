/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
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

#ifndef POTATOHEAD_SOLODRESSUP_H
#define POTATOHEAD_SOLODRESSUP_H

#include "potatohead/module.h"
#include "potatohead/potatoparts.h"

namespace PotatoHead {

/**
 * Module 1 (scene 19, SCREEN20.BIN): dress up Mr. Potato Head from a
 * two-page parts tray. From the midway and most scenes it is free play;
 * from scenes 4, 5 and 6 it is a mission whose outfit is scored on exit.
 * Reimplemented from PPC 0x10014584..0x100153a4.
 */
class SoloDressUpGame : public Module {
public:
	explicit SoloDressUpGame(PotatoHeadEngine *vm);

	void init(uint8 param) override;
	void leave() override;
	void tick() override;
	void click(const Common::Point &p) override;
	void mouseUp(const Common::Point &p) override;
	void mouseMove(const Common::Point &p) override;
	void drawOverlay(Graphics::Surface &dst) override;

private:
	PotatoParts _parts;
	bool _freePlay = true;
	uint32 _nextIdle = 0;

	void updateEyes(const Common::Point *p); // FUN_100146ac
	void finish();                           // FUN_10014584
	uint8 scoreOutfit();                     // FUN_10014a7c
};

} // End of namespace PotatoHead

#endif
