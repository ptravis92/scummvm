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

#include "graphics/cursorman.h"

#include "potatohead/dressup.h"
#include "potatohead/partsdata.h"
#include "potatohead/potatohead.h"

namespace PotatoHead {

enum {
	kResTray = 0x57,
	kButtonBack = 0x50,
	kButtonForward = 0x51,
	kButtonGo = 0x52,
	kButtonExit = 0x53,
	kButtonJoke = 0x56,
	kAnimMrEyes = 0x29,
	kAnimMrPupils = 0x1D,
	kAnimMrsEyes = 0x5E,
	kAnimMrsPupils = 0x76
};

DressUpGame::DressUpGame(PotatoHeadEngine *vm) : Module(vm), _parts(vm) {
}

// FUN_1001b7c0
void DressUpGame::init(uint8 param) {
	_parts.setMaps(kPartMap1, ARRAYSIZE(kPartMap1), kPartMap0, ARRAYSIZE(kPartMap0));
	_parts.render(kSideMr);
	_parts.render(kSideMrs);
	updateEyes(nullptr);
	_parts.setTray(false, kResTray, ARRAYSIZE(kDressUpTray) / 6, kDressUpTray);
	_nextIdle = _vm->getTicks() + 1200;
	if (_vm->_prevScene == 15)
		_parts.runOps(kOpsIntro, ARRAYSIZE(kOpsIntro));
	_vm->_cursorId = 0xFFFF;
	_vm->setCursor(0);
}

// FUN_1001b8c4
void DressUpGame::leave() {
	if (_parts.isDragging())
		CursorMan.showMouse(true);
	if (!_vm->shouldQuit())
		_vm->_nextScene = _go ? 0x17 : 0x0F;
	_go = false;
}

// FUN_1001b9ec: animate, and now and then comment on Mrs. Potato Head's outfit
void DressUpGame::tick() {
	uint32 now = _vm->getTicks();
	_vm->animAdvance(now);
	if (_parts.isDragging() || !_parts.isChanged(kSideMrs, true) || now <= _nextIdle)
		return;
	if (_vm->_rnd.getRandomNumber(99) < 10) {
		_parts.removeAnim(0x5D);
		_parts.removeAnim(0x28);
		_parts.runOps(kOpsIdle, ARRAYSIZE(kOpsIdle));
		_parts.render(kSideMr);
		_parts.render(kSideMrs);
		_nextIdle = _vm->getTicks() + 1200;
	} else {
		_nextIdle = _vm->getTicks() + 300;
	}
}

// FUN_1001bb78 (mouse down)
void DressUpGame::click(const Common::Point &p) {
	uint16 hit = _parts.hitTest(p);
	if (_parts.isDragging()) {
		_parts.clickPart(hit);
		updateEyes(nullptr);
		_nextIdle = _vm->getTicks() + 300;
		CursorMan.showMouse(true);
		return;
	}
	if (hit == 0x10)
		return;
	if (hit == 3) {
		if (_vm->_slotsB[13] == 0)
			_parts.runOps(kOpsClickHat, ARRAYSIZE(kOpsClickHat));
		return;
	}
	if (hit == 0) {
		_parts.trayClick(p);
		return;
	}
	if ((hit >= kButtonBack && hit <= kButtonExit) || hit == kButtonJoke) {
		_parts.pressButton(hit);
		return;
	}
	_parts.clickPart(hit);
}

// FUN_1001be54 (mouse up)
void DressUpGame::mouseUp(const Common::Point &p) {
	switch (_parts.releaseButton()) {
	case kButtonJoke:
		undress();
		break;
	case kButtonForward:
		_parts.flipTray(true, false);
		break;
	case kButtonBack:
		_parts.flipTray(true, true);
		break;
	case kButtonGo:
		_go = true;
		finish();
		break;
	case kButtonExit:
		finish();
		break;
	default:
		break;
	}
}

// FUN_1001bccc
void DressUpGame::mouseMove(const Common::Point &p) {
	if (!_parts.hoverButton(p) && _parts.isDragging()) {
		_parts.moveDrag(p);
		updateEyes(&p);
		return;
	}
	uint16 hit = _parts.hitTest(p);
	bool button = (hit >= kButtonBack && hit <= kButtonExit) || hit == kButtonJoke;
	_vm->setCursor(button ? 1 : 0);
}

void DressUpGame::drawOverlay(Graphics::Surface &dst) {
	_parts.draw(dst);
}

// FUN_1001b164: leaving resets the outfits unless "go" was pressed
void DressUpGame::finish() {
	if (!_go && (_parts.isChanged(kSideMr, false) || _parts.isChanged(kSideMrs, false))) {
		if (_vm->_slotsB[kSlotHat] == 0x13) {
			_parts.removeAnim(0x28);
			_parts.removeAnim(0x5D);
		}
		_parts.runOps(kOpsLeaveChanged, ARRAYSIZE(kOpsLeaveChanged));
		_vm->_stage.clear();
		_vm->resetSlots(kSideMr);
		_parts.render(kSideMr);
		_vm->resetSlots(kSideMrs);
		_parts.render(kSideMrs);
		_parts.runOps(kOpsLeaveReset, ARRAYSIZE(kOpsLeaveReset));
	}
	_vm->_pendingModule = 0;
}

// FUN_1001b294
void DressUpGame::undress() {
	if (_vm->_slotsB[kSlotHat] == 0x13) {
		_parts.removeAnim(0x28);
		_parts.removeAnim(0x5D);
		_parts.runOps(kOpsResetMr, ARRAYSIZE(kOpsResetMr));
		_parts.render(kSideMr);
		_parts.render(kSideMrs);
	}
	_parts.runOps(kOpsUndress, ARRAYSIZE(kOpsUndress));
}

// FUN_1001b330: both heads' pupils follow the dragged part (14 directions)
void DressUpGame::updateEyes(const Common::Point *p) {
	struct Head {
		int side;
		uint16 eyesPart, pupilPart, eyesAnim, pupilAnim;
	};
	static const Head kHeads[2] = {
		{ kSideMr, 0x11, 0x15, kAnimMrEyes, kAnimMrPupils },
		{ kSideMrs, 0x16, 0x1A, kAnimMrsEyes, kAnimMrsPupils }
	};

	for (const Head &h : kHeads) {
		uint16 *sl = _parts.slots(h.side);
		if (sl[kSlotEyes] != h.eyesPart) {
			_parts.removeAnim(h.pupilAnim);
			sl[kSlotPupils] = 0;
			continue;
		}
		uint16 dir = (h.side == kSideMr) ? 0x0D : 0x0C;
		Anim *eyes = _vm->findStaged(h.eyesAnim);
		if (eyes && eyes->currentFrame() && p) {
			const Common::Rect &r = eyes->currentFrame()->rect;
			int16 dx = p->x - (r.left + r.right) / 2;
			int16 dy = p->y - (r.top + r.bottom) / 2;
			int16 adx = ABS(dx) < r.width() / 2 ? 0 : ABS(dx);
			int16 ady = ABS(dy) < r.height() / 2 ? 0 : ABS(dy);
			if (h.side == kSideMr) {
				if (!adx && !ady)
					dir = 0x0C;
				else if (!adx)
					dir = dy < 0 ? 0 : (dy == 0 ? (dx < 1 ? 5 : 4) : 0x0B);
				else if (!ady)
					dir = dx < 0 ? 6 : 2;
				else if (adx < ady)
					dir = dx < 0 ? (dy < 0 ? 8 : 5) : (dy < 0 ? 9 : 4);
				else
					dir = dx < 0 ? (dy < 0 ? 7 : 5) : (dy < 0 ? 1 : 3);
			} else {
				if (!adx && !ady)
					dir = 0x0B;
				else if (!adx)
					dir = dy < 0 ? 0 : (dy == 0 ? (dx < 1 ? 7 : 5) : 6);
				else if (!ady)
					dir = dx < 0 ? 9 : 3;
				else if (adx < ady)
					dir = dx < 0 ? (dy < 0 ? 10 : 7) : (dy < 0 ? 1 : 5);
				else
					dir = dx < 0 ? (dy < 0 ? 10 : 8) : (dy < 0 ? 2 : 4);
			}
		}
		_parts.placePart(h.pupilAnim, dir);
		sl[kSlotPupils] = h.pupilPart;
	}
}

} // End of namespace PotatoHead
