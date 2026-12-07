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

#include "potatohead/batting.h"
#include "potatohead/boardgame.h"
#include "potatohead/dressup.h"
#include "potatohead/fishgame.h"
#include "potatohead/piecontest.h"
#include "potatohead/saveload.h"
#include "potatohead/solodressup.h"
#include "potatohead/module.h"

namespace PotatoHead {

Module *createModule(PotatoHeadEngine *vm, uint id) {
	switch (id) {
	case 1:
		return new SoloDressUpGame(vm, false);
	case 2:
		return new DressUpGame(vm);
	case 3:
		return new FishGame(vm);
	case 4:
		return new BattingGame(vm);
	case 5:
		return new PieContest(vm);
	case 6:
		return new SaveLoadScreen(vm, false);
	case 7:
		return new SaveLoadScreen(vm, true);
	case 8:
		return new SoloDressUpGame(vm, true);
	case 9:
		return new BoardGame(vm);
	default:
		return nullptr;
	}
}

void blitTransparent(Graphics::Surface &dst, const Graphics::Surface &src, int x, int y, byte key) {
	for (int sy = 0; sy < src.h; sy++) {
		int ty = y + sy;
		if (ty < 0 || ty >= dst.h)
			continue;
		const byte *s = (const byte *)src.getBasePtr(0, sy);
		byte *d = (byte *)dst.getBasePtr(0, ty);
		for (int sx = 0; sx < src.w; sx++) {
			int tx = x + sx;
			if (tx < 0 || tx >= dst.w || s[sx] == key)
				continue;
			d[tx] = s[sx];
		}
	}
}

} // End of namespace PotatoHead
