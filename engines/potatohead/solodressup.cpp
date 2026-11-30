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

#include "common/debug.h"
#include "graphics/cursorman.h"

#include "potatohead/partsdata.h"
#include "potatohead/potatohead.h"
#include "potatohead/solodressup.h"

namespace PotatoHead {

enum {
	kResTrayFree = 0x3E,
	kResTrayScene4 = 0x3F,
	kResTrayScene56 = 0x40,
	kBtnLeftBack = 0x41,
	kBtnLeftForward = 0x42,
	kBtnRightBack = 0x43,
	kBtnRightForward = 0x44,
	kBtnExit = 0x45,
	kBtnGo = 0x46,
	kBtnExitTop = 0x47,
	kAnimEyes = 0x20,
	kAnimPupils = 0x19,
	kAnimHat = 0x1F,
	kVarOutfitScore = 0x1A,
	kRndMissionScene4 = 0x14,
	kRndMissionScene56 = 0x15
};

SoloDressUpGame::SoloDressUpGame(PotatoHeadEngine *vm) : Module(vm), _parts(vm) {
}

// FUN_10014908
void SoloDressUpGame::init(uint8 param) {
	// Remember where we came from, unless we're back from the "go" detour
	if (!_vm->_soloGo)
		_vm->_soloOrigin = _vm->_prevScene;
	_vm->_soloGo = false;

	_parts.setMaps(kSoloPartMap, ARRAYSIZE(kSoloPartMap), nullptr, 0);
	_parts.render(kSideMr);
	updateEyes(nullptr);

	uint16 origin = _vm->_soloOrigin;
	if (origin == 4) {
		_freePlay = false;
		_parts.setTray(true, kResTrayScene4, ARRAYSIZE(kSoloTrayScene4) / 6, kSoloTrayScene4);
	} else if (origin == 5 || origin == 6) {
		_freePlay = false;
		_parts.setTray(true, kResTrayScene56, ARRAYSIZE(kSoloTrayScene56) / 6, kSoloTrayScene56);
	} else {
		_freePlay = true;
		_parts.setTray(true, kResTrayFree, ARRAYSIZE(kSoloTrayFree) / 6, kSoloTrayFree);
	}
	_nextIdle = _vm->getTicks() + 1200;

	// This module draws even while the screen is blanked, so it shows at once
	_vm->_busy = false;
	_vm->_cursorId = 0xFFFF;
	_vm->setCursor(0);
}

// FUN_10014a7c: score the outfit for missions, then return
void SoloDressUpGame::leave() {
	if (_parts.isDragging())
		CursorMan.showMouse(true);
	uint8 score = scoreOutfit();
	if (_vm->shouldQuit())
		return;
	RawOp ops[2];
	memcpy(ops, kSoloOpsExit, sizeof(ops));
	ops[1].arg = (kVarOutfitScore << 8) | score;
	_parts.runOps(ops, 2);
	_vm->_nextScene = _vm->_soloGo ? 0x17 : _vm->_soloOrigin;
}

// 0 = free play or unchanged, 1 = nothing right, 2 = two or more right,
// 3 = one right (mode 2), 4/5/6 = which single item was right
uint8 SoloDressUpGame::scoreOutfit() {
	if (_freePlay || !_parts.isChanged(kSideMr, false))
		return 0;
	const uint16 *s = _vm->_slotsB;
	bool a = false, b = false, c = false, d = false;
	if (_vm->_soloOrigin == 4) {
		switch (_vm->_rndSlots[kRndMissionScene4]) {
		case 0: a = s[5] == 0x39; b = s[14] == 0x3A; c = s[4] == 0x3B; break;
		case 1: a = s[5] == 0x3C; b = s[13] == 0x3D; c = s[3] == 0x3E; break;
		case 2: a = s[10] == 0x3F; b = s[11] == 0x40; c = s[5] == 0x41; break;
		default: break;
		}
	} else {
		switch (_vm->_rndSlots[kRndMissionScene56]) {
		case 0: a = s[12] == 0x43; b = s[5] == 0x45; c = s[4] == 0x42; d = s[3] == 0x44; break;
		case 1: a = s[5] == 0x46; b = s[6] == 0x47; c = s[3] == 0x48; break;
		case 2: a = s[16] == 0x49; b = s[6] == 0x4A; c = s[12] == 0x4B; break;
		default: break;
		}
	}
	uint8 score;
	if (!a && !b && !c)
		score = 1;
	else if ((a && b) || (a && c) || (a && d) || (b && c) || (b && d) || (c && d))
		score = 2;
	else if (_vm->_mode == 2)
		score = 3;
	else
		score = a ? 4 : (b ? 5 : 6);
	debugC(1, kDebugScript, "solo dress-up: outfit score %d", score);
	return score;
}

// FUN_10014ec0
void SoloDressUpGame::tick() {
	uint32 now = _vm->getTicks();
	_vm->animAdvance(now);
	if (_parts.isDragging() || !_parts.isChanged(kSideMr, true) || now <= _nextIdle)
		return;
	if (_vm->_rnd.getRandomNumber(99) < 10) {
		_parts.removeAnim(kAnimHat);
		_parts.runOps(kSoloOpsIdle, ARRAYSIZE(kSoloOpsIdle));
		_parts.placePart(kAnimHat, 3);
		_nextIdle = _vm->getTicks() + 1200;
	} else {
		_nextIdle = _vm->getTicks() + 300;
	}
}

// FUN_1001502c (mouse down)
void SoloDressUpGame::click(const Common::Point &p) {
	uint16 hit = _parts.hitTest(p);
	if (_parts.isDragging()) {
		_parts.clickPart(hit);
		updateEyes(nullptr);
		_nextIdle = _vm->getTicks() + 300;
		CursorMan.showMouse(true);
		return;
	}
	if (hit == 2) {
		if (_vm->_slotsB[13] == 0)
			_parts.runOps(kSoloOpsClickBody, ARRAYSIZE(kSoloOpsClickBody));
		return;
	}
	if (hit == 0) {
		_parts.trayClick(p);
		return;
	}
	if (hit >= kBtnLeftBack && hit <= kBtnExitTop) {
		_parts.pressButton(hit);
		return;
	}
	_parts.clickPart(hit);
}

// FUN_100152f8 (mouse up)
void SoloDressUpGame::mouseUp(const Common::Point &p) {
	switch (_parts.releaseButton()) {
	case kBtnLeftBack:
		_parts.flipTray(true, true);
		break;
	case kBtnLeftForward:
		_parts.flipTray(true, false);
		break;
	case kBtnRightBack:
		_parts.flipTray(false, true);
		break;
	case kBtnRightForward:
		_parts.flipTray(false, false);
		break;
	case kBtnGo:
		_vm->_soloGo = true;
		finish();
		break;
	case kBtnExit:
	case kBtnExitTop:
		finish();
		break;
	default:
		break;
	}
}

// FUN_10015168
void SoloDressUpGame::mouseMove(const Common::Point &p) {
	if (!_parts.hoverButton(p) && _parts.isDragging()) {
		_parts.moveDrag(p);
		updateEyes(&p);
		return;
	}
	uint16 hit = _parts.hitTest(p);
	if (hit == kBtnExitTop)
		_vm->setCursor(6);
	else if (hit >= kBtnLeftBack && hit < kBtnExitTop)
		_vm->setCursor(1);
	else
		_vm->setCursor(0);
}

void SoloDressUpGame::drawOverlay(Graphics::Surface &dst) {
	_parts.draw(dst);
}

// FUN_10014584: in free play, leaving undoes the outfit (with a comment)
void SoloDressUpGame::finish() {
	if (_freePlay && !_vm->_soloGo && _parts.isChanged(kSideMr, false)) {
		bool hat = _vm->_slotsB[kSlotHat] == 0x13;
		if (hat)
			_parts.removeAnim(kAnimHat);
		_parts.runOps(kSoloOpsLeaveChanged, ARRAYSIZE(kSoloOpsLeaveChanged));
		if (hat)
			_parts.placePart(kAnimHat, 3);
		_vm->_stage.clear();
		_vm->resetSlots(kSideMr);
		_parts.render(kSideMr);
		_parts.runOps(kSoloOpsLeaveReset, ARRAYSIZE(kSoloOpsLeaveReset));
	}
	_vm->_pendingModule = 0;
}

// FUN_100146ac: the pupils follow the dragged part
void SoloDressUpGame::updateEyes(const Common::Point *p) {
	uint16 *sl = _vm->_slotsB;
	if (sl[kSlotEyes] != 0x11) {
		_parts.removeAnim(kAnimPupils);
		sl[kSlotPupils] = 0;
		return;
	}
	uint16 dir = 0x0D;
	Anim *eyes = _vm->findStaged(kAnimEyes);
	if (eyes && eyes->currentFrame() && p) {
		const Common::Rect &r = eyes->currentFrame()->rect;
		int16 dx = p->x - (r.left + r.right) / 2;
		int16 dy = p->y - (r.top + r.bottom) / 2;
		int16 adx = ABS(dx) < r.width() / 2 ? 0 : ABS(dx);
		int16 ady = ABS(dy) < r.height() / 2 ? 0 : ABS(dy);
		if (!adx && !ady)
			dir = 0x0C;
		else if (!adx)
			dir = dy < 0 ? 0 : (dx < 1 ? 6 : 5);
		else if (!ady)
			dir = dx < 0 ? 8 : 3;
		else if (adx < ady)
			dir = dx < 0 ? (dy < 0 ? 10 : 6) : (dy < 0 ? 1 : 5);
		else
			dir = dx < 0 ? (dy < 0 ? 9 : 7) : (dy < 0 ? 2 : 4);
	}
	_parts.placePart(kAnimPupils, dir);
	sl[kSlotPupils] = 0x15;
}

} // End of namespace PotatoHead
