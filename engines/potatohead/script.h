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

#ifndef POTATOHEAD_SCRIPT_H
#define POTATOHEAD_SCRIPT_H

#include "common/array.h"
#include "common/path.h"
#include "common/rect.h"

namespace PotatoHead {

struct Op {
	uint16 opcode = 0;
	uint16 arg = 0;
	uint16 cond = 0;
	uint16 condArg = 0;
};

enum {
	kRegionPixelHit = 0x01,  ///< only hits where a non-static anim is drawn
	kRegionDisabled = 0x80
};

struct Region {
	Common::Rect rect;
	uint16 cursor = 0;
	uint32 flags = 0;
	Common::Array<Op> ops;
};

struct SceneScript {
	Common::Array<Op> init;
	Common::Array<Region> regions;
};

/**
 * POTATO.DAT. The original keeps the loaded scripts cached for the whole
 * session, so region enable/disable state persists across scene changes.
 */
class ScriptFile {
public:
	bool load(const Common::Path &path);
	uint size() const { return _scenes.size(); }
	SceneScript *get(uint scene) { return scene < _scenes.size() ? &_scenes[scene] : nullptr; }

private:
	Common::Array<SceneScript> _scenes;
};

const char *opcodeName(uint16 opcode);

} // End of namespace PotatoHead

#endif
