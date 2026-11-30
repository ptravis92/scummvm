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

#include "potatohead/potatohead.h"
#include "potatohead/potatoparts.h"

namespace PotatoHead {

PotatoParts::PotatoParts(PotatoHeadEngine *vm) : _vm(vm) {
	_map[0] = _map[1] = nullptr;
	_mapSize[0] = _mapSize[1] = 0;
	_picked = TrayItem();
}

uint16 *PotatoParts::slots(int side) {
	return side == kSideMr ? _vm->_slotsB : _vm->_slotsA;
}

Anim *PotatoParts::staged(uint16 anim) {
	return _vm->findStaged(anim);
}

void PotatoParts::runOps(const RawOp *ops, uint count) {
	Common::Array<Op> list;
	for (uint i = 0; i < count; i++) {
		Op op;
		op.opcode = ops[i].opcode;
		op.arg = ops[i].arg;
		op.cond = ops[i].cond;
		op.condArg = ops[i].condArg;
		list.push_back(op);
	}
	_vm->runOps(list);
}

// ---------------------------------------------------------------------------
// Part tables

void PotatoParts::setMaps(const PartMapEntry *mr, uint numMr, const PartMapEntry *mrs, uint numMrs) {
	_map[kSideMr] = mr;
	_mapSize[kSideMr] = numMr;
	_map[kSideMrs] = mrs;
	_mapSize[kSideMrs] = numMrs;
}

uint16 PotatoParts::partFor(uint16 anim, uint16 frame, int side) const {
	for (uint i = 0; i < _mapSize[side]; i++)
		if (_map[side][i].anim == anim && _map[side][i].frame == frame)
			return _map[side][i].part;
	return 0;
}

bool PotatoParts::animFor(uint16 part, int side, uint16 &anim, uint16 &frame) const {
	for (uint i = 0; i < _mapSize[side]; i++) {
		if (_map[side][i].part == part) {
			anim = _map[side][i].anim;
			frame = _map[side][i].frame;
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------------------
// Heads

void PotatoParts::placePart(uint16 anim, uint16 frame) {
	Anim *a = _vm->_sceneFile.getAnim(anim);
	if (!a || frame >= a->frames.size())
		return;
	if (staged(anim)) {
		if (a->curFrame == frame)
			return;
	} else {
		_vm->stageInsert(a);
	}
	a->curFrame = frame;
	a->playing = false;
}

void PotatoParts::removeAnim(uint16 anim) {
	_vm->stageRemove(anim);
}

void PotatoParts::render(int side) {
	uint16 *sl = slots(side);
	uint16 anim, frame;
	for (uint i = 0; i < kNumSlots; i++)
		if (sl[i] && animFor(sl[i], side, anim, frame))
			placePart(anim, frame);

	// Parts dropped near the body land on it
	_dropZone[side] = Common::Rect();
	if (animFor(sl[1], side, anim, frame)) {
		Anim *a = staged(anim);
		if (a && a->currentFrame()) {
			const Common::Rect &r = a->currentFrame()->rect;
			_dropZone[side] = Common::Rect(r.left - 25, r.top - 50, r.right + 25, r.bottom + 50);
		}
	}
}

bool PotatoParts::isChanged(int side, bool requireDefaultHat) const {
	const uint16 *s = (side == kSideMr) ? _vm->_slotsB : _vm->_slotsA;
	if (side == kSideMrs) {
		if (requireDefaultHat && s[7] != 0x18)
			return false;
		return s[4] || s[5] != 0x35 || s[6] || s[8] != 0x16 || s[10] || s[12] != 0x19 || s[11] ||
		       s[7] != 0x18 || s[3] != 0x17 || s[13] || s[15] || s[14] || s[16];
	}
	if (requireDefaultHat && s[7] != 0x13)
		return false;
	return s[4] || s[5] || s[6] || s[8] != 0x11 || s[10] || s[12] != 0x14 || s[11] ||
	       s[7] != 0x13 || s[3] != 0x12 || s[13] || s[15] || s[14] || s[16];
}

// ---------------------------------------------------------------------------
// Input

uint16 PotatoParts::hitTest(const Common::Point &p) {
	Anim *a = _vm->animAt(p);
	uint16 idx = a ? a->index : 0;
	if (idx == 0) {
		uint16 anim, frame;
		if (_dropZone[kSideMr].contains(p)) {
			if (animFor(kPartBody, kSideMr, anim, frame))
				idx = anim;
		} else if (_dropZone[kSideMrs].contains(p)) {
			if (animFor(kPartBody, kSideMrs, anim, frame))
				idx = anim;
		}
	}
	return idx;
}

bool PotatoParts::findTrayItem(uint16 anim, int side) {
	Anim *a = staged(anim);
	if (!a || !_trayItems)
		return false;
	uint16 part = partFor(anim, a->curFrame, side);
	if (!part)
		return false;
	for (uint i = 0; i < _trayPages * 6; i++) {
		if (_trayItems[i].part == part) {
			_picked = _trayItems[i];
			// No reaction when it goes back onto the head it came from
			if (side == kSideMrs)
				_picked.numOpsMrs = 0;
			else
				_picked.numOpsMr = 0;
			_hasPicked = true;
			return true;
		}
	}
	return false;
}

void PotatoParts::startDrag(uint16 anim, uint16 frame) {
	Anim *a = _vm->_sceneFile.getAnim(anim);
	if (!a || frame >= a->frames.size())
		return;
	const Frame &f = a->frames[frame];
	_dragCel = _vm->_sceneFile.getCel(a, f.cel);
	_dragRect = f.rect;
	_dragPart = partFor(anim, frame, kSideMr);
	if (!_dragPart)
		_dragPart = partFor(anim, frame, kSideMrs);
}

void PotatoParts::moveDrag(const Common::Point &p) {
	int16 w = _dragRect.width(), h = _dragRect.height();
	_dragRect.left = p.x - w / 2;
	_dragRect.top = p.y - h / 2;
	_dragRect.setWidth(w);
	_dragRect.setHeight(h);
}

void PotatoParts::clickPart(uint16 anim) {
	Anim *a = staged(anim);
	if (!a)
		return;
	uint16 frame = a->curFrame;
	uint16 part = partFor(anim, frame, kSideMr);
	int side = part ? kSideMr : kSideMrs;
	if (!part)
		part = partFor(anim, frame, kSideMrs);
	uint16 *sl = slots(side);

	// Clicking the pupils means the eyes
	if (part == 0x15 || part == 0x1A) {
		part = (part == 0x15) ? 0x11 : 0x16;
		animFor(part, side, anim, frame);
	}

	if (!isDragging()) {
		if (part == kPartBody || part == kPartBody2)
			return;
		if (!findTrayItem(anim, side))
			return;
		removeAnim(anim);
		sl[_picked.slot] = 0;
		startDrag(anim, frame);
		CursorMan.showMouse(false);
		return;
	}

	// Dropping
	_dragCel = nullptr;
	if (part != kPartBackground && part != 0 && _hasPicked) {
		uint16 old = sl[_picked.slot];
		sl[_picked.slot] = _picked.part;
		uint16 oa, of;
		if (old && animFor(old, side, oa, of))
			removeAnim(oa);

		const RawOp *ops = (side == kSideMr) ? _picked.opsMr : _picked.opsMrs;
		uint16 n = (side == kSideMr) ? _picked.numOpsMr : _picked.numOpsMrs;
		if (ops && n) {
			if (_picked.needsHat) {
				uint16 hat = (side == kSideMr) ? 0x13 : 0x18;
				if (sl[kSlotHat] == hat) {
					if (animFor(hat, side, oa, of))
						removeAnim(oa);
				} else {
					n = 0;
				}
			}
			if (_picked.slot == kSlotEyes && animFor(side == kSideMr ? 0x15 : 0x1A, side, oa, of))
				removeAnim(oa);
			if (animFor(_picked.part, side, oa, of))
				removeAnim(oa);
			debugC(1, kDebugScript, "parts: part %x on side %d, %d reaction ops", _picked.part, side, n);
			runOps(ops, n);
		}
		render(kSideMr);
		render(kSideMrs);
	}
	_hasPicked = false;
}

bool PotatoParts::trayClick(const Common::Point &p) {
	Anim *tray = _vm->_sceneFile.getAnim(_trayRes);
	if (!tray || !_trayItems)
		return false;

	const TrayItem *item = nullptr;
	auto pick = [&](uint16 page) {
		if (page >= tray->frames.size())
			return;
		const Common::Rect &r = tray->frames[page].rect;
		if (!r.contains(p) || r.height() < 6)
			return;
		// Six items stacked vertically
		uint idx = (p.y - r.top) / (r.height() / 6);
		if (page * 6 + idx < _trayPages * 6)
			item = &_trayItems[page * 6 + idx];
	};
	if (_leftCount)
		pick(_leftPage);
	if (!item && _rightStart)
		pick(_rightPage);
	if (!item || !item->valid)
		return false;

	uint16 anim, frame;
	if (!animFor(item->part, kSideMr, anim, frame) && !animFor(item->part, kSideMrs, anim, frame))
		return false;
	_picked = *item;
	_hasPicked = true;
	startDrag(anim, frame);
	moveDrag(p);
	CursorMan.showMouse(false);
	return true;
}

// ---------------------------------------------------------------------------
// Tray

bool PotatoParts::setTray(bool twoPages, uint16 res, uint pages, const TrayItem *items) {
	Anim *tray = _vm->_sceneFile.getAnim(res);
	if (!tray)
		return false;
	_trayRes = res;
	_trayItems = items;
	_trayPages = pages;
	uint16 count = tray->frames.size();
	if (!twoPages) {
		_leftCount = count;
		_rightStart = 0;
	} else {
		_rightStart = count;
		_leftCount = count - (count >> 1);
	}
	_leftPage = 0;
	_rightPage = _leftCount;
	return true;
}

void PotatoParts::flipTray(bool left, bool back) {
	if (!back) {
		if (left) {
			if (++_leftPage == _leftCount)
				_leftPage = 0;
		} else {
			if (++_rightPage == _rightStart)
				_rightPage = _leftCount;
		}
	} else if (left) {
		_leftPage = (_leftPage == 0) ? _leftCount - 1 : _leftPage - 1;
	} else {
		_rightPage = (_rightPage == _leftCount) ? _rightStart - 1 : _rightPage - 1;
	}
}

// ---------------------------------------------------------------------------
// Buttons

bool PotatoParts::highlight(uint16 anim, bool on) {
	Anim *a = staged(anim);
	if (!a)
		return false;
	if (on && a->curFrame == 0 && a->frames.size() > 1) {
		a->curFrame = 1;
		return true;
	}
	if (!on && a->curFrame == 1) {
		a->curFrame = 0;
		return true;
	}
	return false;
}

void PotatoParts::pressButton(uint16 anim) {
	_pressed = anim;
	highlight(anim, true);
}

bool PotatoParts::hoverButton(const Common::Point &p) {
	if (_pressed < 0)
		return false;
	highlight(_pressed, hitTest(p) == _pressed);
	return true;
}

uint16 PotatoParts::releaseButton() {
	if (_pressed < 0)
		return 0;
	uint16 b = _pressed;
	_pressed = -1;
	if (!highlight(b, false))
		return 0;
	// The click sound plays synchronously in the original
	Anim *a = _vm->_sceneFile.getAnim(b);
	if (a && a->soundSize) {
		_vm->render();
		_vm->playAnimSound(a);
		while (!_vm->shouldQuit() && _vm->_mixer->isSoundHandleActive(a->soundHandle)) {
			_vm->pollEvents(false);
			_vm->_system->delayMillis(10);
		}
	}
	return b;
}

// ---------------------------------------------------------------------------

void PotatoParts::draw(Graphics::Surface &dst) {
	Anim *tray = _trayRes ? _vm->_sceneFile.getAnim(_trayRes) : nullptr;
	if (tray) {
		auto drawPage = [&](uint16 page) {
			if (page >= tray->frames.size())
				return;
			const Frame &f = tray->frames[page];
			const Graphics::Surface *cel = _vm->_sceneFile.getCel(tray, f.cel);
			if (cel)
				blitTransparent(dst, *cel, f.rect.left, f.rect.top, kTransparentColor);
		};
		if (_leftCount)
			drawPage(_leftPage);
		if (_rightStart)
			drawPage(_rightPage);
	}
	if (_dragCel)
		blitTransparent(dst, *_dragCel, _dragRect.left, _dragRect.top, kTransparentColor);
}

} // End of namespace PotatoHead
