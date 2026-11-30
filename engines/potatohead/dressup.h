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

#ifndef POTATOHEAD_DRESSUP_H
#define POTATOHEAD_DRESSUP_H

#include "potatohead/module.h"
#include "potatohead/potatoparts.h"

namespace PotatoHead {

/**
 * Module 2 (scene 16, SCREEN17.BIN): dress up Mr. and Mrs. Potato Head by
 * dragging parts from a tray. Reimplemented from PPC 0x1001b164..0x1001bef0.
 */
class DressUpGame : public Module {
public:
	explicit DressUpGame(PotatoHeadEngine *vm);

	void init(uint8 param) override;
	void leave() override;
	void tick() override;
	void click(const Common::Point &p) override;
	void mouseUp(const Common::Point &p) override;
	void mouseMove(const Common::Point &p) override;
	void drawOverlay(Graphics::Surface &dst) override;

private:
	PotatoParts _parts;
	bool _go = false;           ///< "go" button: keep the outfit, continue to scene 23
	uint32 _nextIdle = 0;

	void updateEyes(const Common::Point *p); // FUN_1001b330
	void finish();                           // FUN_1001b164
	void undress();                          // FUN_1001b294
};

} // End of namespace PotatoHead

#endif
