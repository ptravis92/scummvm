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

#ifndef POTATOHEAD_POTATOPARTS_H
#define POTATOHEAD_POTATOPARTS_H

#include "common/rect.h"
#include "graphics/surface.h"

namespace PotatoHead {

class PotatoHeadEngine;
class Anim;

/** An op as stored in the executable's data section. */
struct RawOp {
	uint16 opcode, arg, cond, condArg;
};

/** Maps a Potato Head part id to the animation + frame that shows it. */
struct PartMapEntry {
	uint16 part, anim, frame;
};

/** One slot of the parts tray (0x18 bytes in the original). */
struct TrayItem {
	uint8 valid;
	uint8 slot;            ///< which of the 17 part slots it fills
	uint16 part;           ///< part id
	uint8 needsHat;        ///< reaction only plays with the default hat (slot 7)
	const RawOp *opsMr;    ///< reaction when put on Mr. Potato Head (side 1)
	uint16 numOpsMr;
	const RawOp *opsMrs;   ///< reaction when put on Mrs. Potato Head (side 0)
	uint16 numOpsMrs;
};

enum {
	kSideMrs = 0,          ///< slotsA, 0x1002e7f8
	kSideMr = 1,           ///< slotsB, 0x1002e81a
	kPartBackground = 0x58,
	kPartBody = 0x59,
	kPartBody2 = 0x5A,
	kSlotHat = 7,
	kSlotEyes = 8,
	kSlotPupils = 9
};

/**
 * The Potato Head dressing library shared by the build-a-potato mini-games
 * (modules 1, 2 and 8): part tables, rendering both heads from their part
 * slots, the parts tray, dragging parts, and pressable buttons.
 * PPC 0x100153ac..0x10016b38.
 */
class PotatoParts {
public:
	explicit PotatoParts(PotatoHeadEngine *vm);

	// Part tables (FUN_100157ac / FUN_100153ac / FUN_1001542c)
	void setMaps(const PartMapEntry *mr, uint numMr, const PartMapEntry *mrs, uint numMrs);
	uint16 partFor(uint16 anim, uint16 frame, int side) const;
	bool animFor(uint16 part, int side, uint16 &anim, uint16 &frame) const;

	// Heads
	void render(int side);                          ///< FUN_100157d0
	void placePart(uint16 anim, uint16 frame);       ///< FUN_10015920
	void removeAnim(uint16 anim);                    ///< FUN_10015a80 (op 17)
	bool isChanged(int side, bool requireDefaultHat) const; ///< FUN_10016b38
	uint16 *slots(int side);

	// Input
	uint16 hitTest(const Common::Point &p);          ///< FUN_10015acc
	void clickPart(uint16 anim);                     ///< FUN_10015ba0 (pick up / drop)
	bool trayClick(const Common::Point &p);          ///< FUN_10016568
	bool isDragging() const { return _dragCel != nullptr; }
	void moveDrag(const Common::Point &p);

	// Tray (FUN_10015ef0 / FUN_100161ec)
	bool setTray(bool twoPages, uint16 res, uint pages, const TrayItem *items);
	void flipTray(bool left, bool back);

	// Buttons with a highlighted frame 1 (FUN_100169a4 / FUN_100169d4 / FUN_10016a4c)
	void pressButton(uint16 anim);
	bool hoverButton(const Common::Point &p);
	uint16 releaseButton();

	void draw(Graphics::Surface &dst);               ///< tray pages and the dragged part

	void runOps(const RawOp *ops, uint count);

private:
	PotatoHeadEngine *_vm;

	const PartMapEntry *_map[2];
	uint _mapSize[2];
	Common::Rect _dropZone[2];

	// Tray
	uint16 _trayRes = 0;
	const TrayItem *_trayItems = nullptr;
	uint _trayPages = 0;
	uint16 _leftCount = 0, _rightStart = 0, _rightPage = 0, _leftPage = 0;

	// Dragging
	TrayItem _picked;
	bool _hasPicked = false;
	const Graphics::Surface *_dragCel = nullptr;
	Common::Rect _dragRect;
	uint16 _dragPart = 0;

	int _pressed = -1;

	Anim *staged(uint16 anim);
	bool findTrayItem(uint16 anim, int side);        ///< FUN_100154bc
	void startDrag(uint16 anim, uint16 frame);       ///< FUN_100155f4
	bool highlight(uint16 anim, bool on);            ///< FUN_1001685c / FUN_10016904
};

} // End of namespace PotatoHead

#endif
