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
 * Dress up one Potato Head from a two-page parts tray.
 *
 * Module 1 (scene 19, SCREEN20.BIN, PPC 0x10014584..0x100153a4): Mr. Potato
 * Head. Free play from most scenes; from scenes 4, 5 and 6 a mission whose
 * outfit is scored on exit.
 *
 * Module 8 (scene 32, SCREEN33.BIN, PPC 0x1001bef8..0x1001c95c): Mrs. Potato
 * Head. Free play, except from scene 30 where she has to be changed before
 * leaving.
 */
class SoloDressUpGame : public Module {
public:
	SoloDressUpGame(PotatoHeadEngine *vm, bool mrs);

	void init(uint8 param) override;
	void leave() override;
	void tick() override;
	void click(const Common::Point &p) override;
	void mouseUp(const Common::Point &p) override;
	void mouseMove(const Common::Point &p) override;
	void drawOverlay(Graphics::Surface &dst) override;

private:
	PotatoParts _parts;
	bool _mrs;                  ///< module 8 (Mrs.) instead of module 1 (Mr.)
	int _side;
	uint16 _firstButton;        ///< left back, left forward, right back, right forward, exit, go, exit (top)
	bool _freePlay = true;
	uint32 _nextIdle = 0;

	uint16 &origin();
	bool &go();
	void updateEyes(const Common::Point *p); // FUN_100146ac / FUN_1001c030
	void finish();                           // FUN_10014584 / FUN_1001bef8
	uint8 scoreOutfit();                     // FUN_10014a7c
};

} // End of namespace PotatoHead

#endif
