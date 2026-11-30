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
	// Module 1 (Mr.)
	kResTrayFree = 0x3E,
	kResTrayScene4 = 0x3F,
	kResTrayScene56 = 0x40,
	kMrFirstButton = 0x41,
	kMrAnimEyes = 0x20,
	kMrAnimPupils = 0x19,
	kMrAnimHat = 0x1F,
	kRndMissionScene4 = 0x14,
	kRndMissionScene56 = 0x15,
	// Module 8 (Mrs.)
	kResMrsTray = 0x36,
	kMrsFirstButton = 0x37,
	kMrsAnimEyes = 0x0F,
	kMrsAnimPupils = 0x1F,
	kMrsAnimIdle = 0x05,
	kMrsMissionScene = 30,

	kVarOutfitScore = 0x1A
};

// Button offsets from _firstButton
enum {
	kBtnLeftBack = 0,
	kBtnLeftForward,
	kBtnRightBack,
	kBtnRightForward,
	kBtnExit,
	kBtnGo,
	kBtnExitTop
};

SoloDressUpGame::SoloDressUpGame(PotatoHeadEngine *vm, bool mrs)
	: Module(vm), _parts(vm), _mrs(mrs), _side(mrs ? kSideMrs : kSideMr),
	  _firstButton(mrs ? kMrsFirstButton : kMrFirstButton) {
}

uint16 &SoloDressUpGame::origin() {
	return _mrs ? _vm->_mrsSoloOrigin : _vm->_soloOrigin;
}

bool &SoloDressUpGame::go() {
	return _mrs ? _vm->_mrsSoloGo : _vm->_soloGo;
}

// FUN_10014908 / FUN_1001c29c
void SoloDressUpGame::init(uint8 param) {
	// Remember where we came from, unless we're back from the "go" detour
	if (!go())
		origin() = _vm->_prevScene;
	go() = false;

	if (_mrs) {
		_parts.setMaps(nullptr, 0, kMrsSoloPartMap, ARRAYSIZE(kMrsSoloPartMap));
		_parts.render(kSideMrs);
		updateEyes(nullptr);
		_freePlay = origin() != kMrsMissionScene;
		_parts.setTray(true, kResMrsTray, ARRAYSIZE(kMrsSoloTray) / 6, kMrsSoloTray);
	} else {
		_parts.setMaps(kSoloPartMap, ARRAYSIZE(kSoloPartMap), nullptr, 0);
		_parts.render(kSideMr);
		updateEyes(nullptr);
		if (origin() == 4) {
			_freePlay = false;
			_parts.setTray(true, kResTrayScene4, ARRAYSIZE(kSoloTrayScene4) / 6, kSoloTrayScene4);
		} else if (origin() == 5 || origin() == 6) {
			_freePlay = false;
			_parts.setTray(true, kResTrayScene56, ARRAYSIZE(kSoloTrayScene56) / 6, kSoloTrayScene56);
		} else {
			_freePlay = true;
			_parts.setTray(true, kResTrayFree, ARRAYSIZE(kSoloTrayFree) / 6, kSoloTrayFree);
		}
	}
	_nextIdle = _vm->getTicks() + 1200;

	// These modules draw even while the screen is blanked, so they show at once
	_vm->_busy = false;
	_vm->_cursorId = 0xFFFF;
	_vm->setCursor(0);
}

// FUN_10014a7c / FUN_1001c3b0: report the outfit to the scene script, then return
void SoloDressUpGame::leave() {
	if (_parts.isDragging())
		CursorMan.showMouse(true);
	if (_vm->shouldQuit())
		return;
	uint8 score;
	RawOp ops[2];
	if (_mrs) {
		score = _parts.isChanged(kSideMrs, false) ? 2 : 0;
		memcpy(ops, kMrsOpsExit, sizeof(ops));
	} else {
		score = scoreOutfit();
		memcpy(ops, kSoloOpsExit, sizeof(ops));
	}
	ops[1].arg = (kVarOutfitScore << 8) | score;
	_parts.runOps(ops, 2);
	_vm->_nextScene = go() ? 0x17 : origin();
}

// 0 = free play or unchanged, 1 = nothing right, 2 = two or more right,
// 3 = one right (mode 2), 4/5/6 = which single item was right
uint8 SoloDressUpGame::scoreOutfit() {
	if (_freePlay || !_parts.isChanged(kSideMr, false))
		return 0;
	const uint16 *s = _vm->_slotsB;
	bool a = false, b = false, c = false, d = false;
	if (origin() == 4) {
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

// FUN_10014ec0 / FUN_1001c524: an occasional comment on the outfit
void SoloDressUpGame::tick() {
	uint32 now = _vm->getTicks();
	_vm->animAdvance(now);
	if (_parts.isDragging() || !_parts.isChanged(_side, true) || now <= _nextIdle)
		return;
	if (_vm->_rnd.getRandomNumber(99) < 10) {
		if (_mrs) {
			_parts.removeAnim(kMrsAnimIdle);
			_parts.runOps(kMrsOpsIdle, ARRAYSIZE(kMrsOpsIdle));
			_parts.placePart(kMrsAnimIdle, 0);
		} else {
			_parts.removeAnim(kMrAnimHat);
			_parts.runOps(kSoloOpsIdle, ARRAYSIZE(kSoloOpsIdle));
			_parts.placePart(kMrAnimHat, 3);
		}
		_nextIdle = _vm->getTicks() + 1200;
	} else {
		_nextIdle = _vm->getTicks() + 300;
	}
}

// FUN_1001502c / FUN_1001c690 (mouse down)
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
		if (_parts.slots(_side)[13] == 0) {
			if (_mrs)
				_parts.runOps(kMrsOpsClickBody, ARRAYSIZE(kMrsOpsClickBody));
			else
				_parts.runOps(kSoloOpsClickBody, ARRAYSIZE(kSoloOpsClickBody));
		}
		return;
	}
	if (hit == 0) {
		_parts.trayClick(p);
		return;
	}
	if (hit >= _firstButton + kBtnLeftBack && hit <= _firstButton + kBtnExitTop) {
		_parts.pressButton(hit);
		return;
	}
	_parts.clickPart(hit);
}

// FUN_100152f8 / FUN_1001c95c (mouse up)
void SoloDressUpGame::mouseUp(const Common::Point &p) {
	uint16 b = _parts.releaseButton();
	if (!b)
		return;
	switch (b - _firstButton) {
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
		go() = true;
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

// FUN_10015168 / FUN_1001c7cc
void SoloDressUpGame::mouseMove(const Common::Point &p) {
	if (!_parts.hoverButton(p) && _parts.isDragging()) {
		_parts.moveDrag(p);
		updateEyes(&p);
		return;
	}
	uint16 hit = _parts.hitTest(p);
	if (hit == _firstButton + kBtnExitTop)
		_vm->setCursor(6);
	else if (hit >= _firstButton && hit < _firstButton + kBtnExitTop)
		_vm->setCursor(1);
	else
		_vm->setCursor(0);
}

void SoloDressUpGame::drawOverlay(Graphics::Surface &dst) {
	_parts.draw(dst);
}

// FUN_10014584 / FUN_1001bef8: in free play, leaving undoes the outfit
void SoloDressUpGame::finish() {
	if (_mrs) {
		if (!go()) {
			bool changed = _parts.isChanged(kSideMrs, false);
			if (!_freePlay && !changed) {
				// Mission: she has to be changed first; stay
				_parts.runOps(kMrsOpsUnchanged, ARRAYSIZE(kMrsOpsUnchanged));
				_parts.render(kSideMrs);
				return;
			}
			if (_freePlay && changed) {
				_vm->_stage.clear();
				_vm->resetSlots(kSideMrs);
				_parts.render(kSideMrs);
				_parts.runOps(kMrsOpsLeaveReset, ARRAYSIZE(kMrsOpsLeaveReset));
			}
		}
		_vm->_pendingModule = 0;
		return;
	}

	if (_freePlay && !go() && _parts.isChanged(kSideMr, false)) {
		bool hat = _vm->_slotsB[kSlotHat] == 0x13;
		if (hat)
			_parts.removeAnim(kMrAnimHat);
		_parts.runOps(kSoloOpsLeaveChanged, ARRAYSIZE(kSoloOpsLeaveChanged));
		if (hat)
			_parts.placePart(kMrAnimHat, 3);
		_vm->_stage.clear();
		_vm->resetSlots(kSideMr);
		_parts.render(kSideMr);
		_parts.runOps(kSoloOpsLeaveReset, ARRAYSIZE(kSoloOpsLeaveReset));
	}
	_vm->_pendingModule = 0;
}

// FUN_100146ac / FUN_1001c030: the pupils follow the dragged part
void SoloDressUpGame::updateEyes(const Common::Point *p) {
	uint16 *sl = _parts.slots(_side);
	uint16 eyesPart = _mrs ? 0x16 : 0x11;
	uint16 pupilPart = _mrs ? 0x1A : 0x15;
	uint16 pupilAnim = _mrs ? kMrsAnimPupils : kMrAnimPupils;
	if (sl[kSlotEyes] != eyesPart) {
		_parts.removeAnim(pupilAnim);
		sl[kSlotPupils] = 0;
		return;
	}
	uint16 dir = _mrs ? 0x0B : 0x0D;
	Anim *eyes = _vm->findStaged(_mrs ? kMrsAnimEyes : kMrAnimEyes);
	if (eyes && eyes->currentFrame() && p) {
		const Common::Rect &r = eyes->currentFrame()->rect;
		int16 dx = p->x - (r.left + r.right) / 2;
		int16 dy = p->y - (r.top + r.bottom) / 2;
		int16 adx = ABS(dx) < r.width() / 2 ? 0 : ABS(dx);
		int16 ady = ABS(dy) < r.height() / 2 ? 0 : ABS(dy);
		if (_mrs) {
			if (!adx && !ady)
				dir = 0x0C;
			else if (!adx)
				dir = dy < 0 ? 0 : (dy == 0 ? (dx < 1 ? 7 : 5) : 6);
			else if (!ady)
				dir = dx < 0 ? 9 : 3;
			else if (adx < ady)
				dir = dx < 0 ? (dy < 0 ? 10 : 7) : (dy < 0 ? 1 : 5);
			else
				dir = dx < 0 ? (dy < 0 ? 10 : 8) : (dy < 0 ? 2 : 4);
		} else {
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
	}
	_parts.placePart(pupilAnim, dir);
	sl[kSlotPupils] = pupilPart;
}

} // End of namespace PotatoHead
