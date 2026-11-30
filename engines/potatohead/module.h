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

#ifndef POTATOHEAD_MODULE_H
#define POTATOHEAD_MODULE_H

#include "common/rect.h"
#include "common/str.h"
#include "graphics/surface.h"

namespace PotatoHead {

class PotatoHeadEngine;

/**
 * A native mini-game. The original keeps a table of 11 modules at PPC
 * 0x100278f0 with 8 hooks each (init, exit, draw, tick, click, ?, mouse
 * move, key). Module 0 is the normal script-driven scene. Op 1F switches.
 */
class Module {
public:
	explicit Module(PotatoHeadEngine *vm) : _vm(vm) {}
	virtual ~Module() {}

	virtual void init(uint8 param) {}
	virtual void leave() {}
	virtual void tick() {}
	virtual void click(const Common::Point &p) {}
	virtual void mouseUp(const Common::Point &p) {}
	virtual void mouseMove(const Common::Point &p) {}
	/** Drawn before the stage (e.g. a custom background). */
	virtual void drawBackground(Graphics::Surface &dst) {}
	/** Drawn after the stage (sprites the module manages itself). */
	virtual void drawOverlay(Graphics::Surface &dst) {}
	/** Debug: scripted-test commands specific to this module. */
	virtual bool testCommand(const Common::String &cmd, int a, int b) { return false; }

protected:
	PotatoHeadEngine *_vm;
};

Module *createModule(PotatoHeadEngine *vm, uint id);

/** Blit a CLUT8 surface with colour-key transparency, clipped to dst. */
void blitTransparent(Graphics::Surface &dst, const Graphics::Surface &src, int x, int y, byte key);

} // End of namespace PotatoHead

#endif
