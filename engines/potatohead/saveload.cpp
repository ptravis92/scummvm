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
#include "common/savefile.h"
#include "common/system.h"
#include "graphics/cursorman.h"

#include "potatohead/potatohead.h"
#include "potatohead/saveload.h"

namespace PotatoHead {

// Scene -> picture anim (frame 0) in SCREEN23.BIN; 0x80 = none (PPC 0x1002e0f8)
static const uint16 kScenePictures[31] = {
	0x80, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 0x80, 32,
	33, 34, 35, 36, 37, 38, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 39
};

// Clickable slot rectangles (PPC 0x1002e174)
static const int16 kSlotRects[12][4] = { // top, left, bottom, right
	{ 66, 53, 144, 156 }, { 66, 197, 144, 302 }, { 66, 332, 144, 434 }, { 66, 468, 144, 575 },
	{ 181, 53, 260, 156 }, { 181, 192, 260, 299 }, { 181, 328, 260, 433 }, { 181, 467, 260, 575 },
	{ 293, 53, 371, 156 }, { 293, 192, 371, 299 }, { 293, 328, 371, 433 }, { 293, 467, 371, 575 }
};

enum {
	kFirstSlotPicture = 19,      // slot i's picture position = anim 19 + i
	kFirstHighlight = 7,         // slot i's highlight = anim 7 + i
	kAnimExitTransition = 6,
	kSaveExitScene = 0x18,
	kLoadDefaultScene = 0x15,
	kVarResumeScene = 0x2D,
	kVarClearedOnLoad = 0x42,

	// POTATO.SAV layout
	kHeaderSize = 0x10,
	kEntrySize = 0x28,
	kEntryPicture = 0x24,
	kBlockSize = 0x400,
	kFirstBlock = kHeaderSize + 12 * kEntrySize   // 0x1F0
};

SaveLoadScreen::SaveLoadScreen(PotatoHeadEngine *vm, bool load) : Module(vm), _load(load) {
	memset(_slotPicture, kNoSlot, sizeof(_slotPicture));
}

void SaveLoadScreen::runOp(uint16 opcode, uint16 arg) {
	Op op;
	op.opcode = opcode;
	op.arg = arg;
	_vm->executeOp(op);
}

// FUN_10022988 (save) / FUN_100232d0 (load)
void SaveLoadScreen::init(uint8 param) {
	_highlight = 0;
	_pictureCursor = false;
	_holding = false;
	if (_load) {
		_started = true;
		_picture = kLoadDefaultScene;
	} else {
		_started = false;
		_picture = _vm->getVar(kVarResumeScene);
	}

	for (uint i = 0; i < kNumSaveSlots; i++) {
		Anim *a = _vm->_sceneFile.getAnim(kFirstSlotPicture + i);
		_pictureRect[i] = (a && !a->frames.empty()) ? a->frames[0].rect : Common::Rect();
	}

	runOp(0x16, 0);
	runOp(0x16, _load ? 4 : 2);
	runOp(0x16, _load ? 2 : 3);
	readSlots();

	_vm->_busy = false;
	if (!_load)
		CursorMan.showMouse(false);
}

// FUN_10022a98 / FUN_100233e0
void SaveLoadScreen::leave() {
	_vm->_cursorId = 0xFFFF;
	_vm->setCursor(0);
	CursorMan.showMouse(true);
	if (!_vm->shouldQuit())
		_vm->_nextScene = _load ? _picture : kSaveExitScene;
}

// FUN_10022b58 / FUN_10023480: the save screen hands you the picture on its first tick
void SaveLoadScreen::tick() {
	if (!_started) {
		setPictureCursor();
		_holding = true;
		_started = true;
		mouseMove(_vm->_mouse);
		CursorMan.showMouse(true);
	}
}

// FUN_10022c38 / FUN_10023508
void SaveLoadScreen::click(const Common::Point &p) {
	uint16 hit = hitTest(p);
	if (hit == kNoSlot || hit == kHitButton)
		return;
	if (hit == kHitExit) {
		runOp(0x16, kAnimExitTransition);
		_vm->render();
		CursorMan.showMouse(false);
		_vm->_pendingModule = 0;
		return;
	}
	if (hit >= kNumSaveSlots)
		return;

	if (_load) {
		if (_slotPicture[hit] == kNoSlot)
			return;
		highlight(hit);
		loadSlot(hit);
		_vm->_pendingModule = 0;
		return;
	}

	highlight(hit);
	_vm->_cursorId = 0xFFFF;
	_vm->setCursor(0);
	_holding = false;
	if (saveSlot(hit))
		_slotPicture[hit] = _picture;
	if (_highlight) {
		runOp(0x17, _highlight);
		_highlight = 0;
	}
}

// FUN_10022db0 / FUN_1002360c
void SaveLoadScreen::mouseMove(const Common::Point &p) {
	uint16 hit = hitTest(p);
	if (hit != kNoSlot && hit >= kNumSaveSlots) {
		_vm->setCursor(1);
		_pictureCursor = false;
		hit = kNoSlot;
	} else if (!_holding) {
		_vm->setCursor(0);
		_pictureCursor = false;
	} else if (!_pictureCursor) {
		setPictureCursor();
		_pictureCursor = true;
	}
	if (_holding || _load)
		highlight(hit);
}

// FUN_10023fd8: the pictures of the used slots
void SaveLoadScreen::drawOverlay(Graphics::Surface &dst) {
	for (uint i = 0; i < kNumSaveSlots; i++) {
		if (_slotPicture[i] == kNoSlot)
			continue;
		const Graphics::Surface *cel = pictureCel(_slotPicture[i]);
		if (cel)
			blitTransparent(dst, *cel, _pictureRect[i].left, _pictureRect[i].top, kTransparentColor);
	}
}

const Graphics::Surface *SaveLoadScreen::pictureCel(uint8 picture) {
	if (picture >= ARRAYSIZE(kScenePictures) || kScenePictures[picture] == 0x80)
		return nullptr;
	Anim *a = _vm->_sceneFile.getAnim(kScenePictures[picture]);
	if (!a || a->frames.empty())
		return nullptr;
	return _vm->_sceneFile.getCel(a, a->frames[0].cel);
}

void SaveLoadScreen::setPictureCursor() {
	const Graphics::Surface *cel = pictureCel(_picture);
	_hasPicture = cel != nullptr;
	if (cel) {
		_vm->_cursorId = 0xFFFF;
		CursorMan.replaceCursor(*cel, cel->w / 2, cel->h / 2, kTransparentColor);
	}
}

uint16 SaveLoadScreen::hitTest(const Common::Point &p) {
	uint16 hit = kNoSlot;
	if (_load || _holding) {
		for (uint i = 0; i < kNumSaveSlots; i++) {
			Common::Rect r(kSlotRects[i][1], kSlotRects[i][0], kSlotRects[i][3], kSlotRects[i][2]);
			if (r.contains(p)) {
				hit = i;
				break;
			}
		}
	}
	if (hit == kNoSlot) {
		Anim *a = _vm->animAt(p);
		if (a && a->index == 2)
			hit = kHitExit;
		else if (a && a->index == 1)
			hit = kHitButton;
	}
	return hit;
}

void SaveLoadScreen::highlight(uint16 slot) {
	if (slot == kNoSlot) {
		if (_highlight) {
			runOp(0x17, _highlight);
			_highlight = 0;
		}
		return;
	}
	if (_load && _slotPicture[slot] == kNoSlot)
		return;
	uint16 anim = slot + kFirstHighlight;
	if (_highlight && _highlight != anim)
		runOp(0x17, _highlight);
	if (_highlight != anim) {
		_highlight = anim;
		runOp(0x16, anim);
	}
}

// ---------------------------------------------------------------------------
// Save file

Common::String SaveLoadScreen::fileName(PotatoHeadEngine *vm) {
	return vm->_targetName + ".sav";
}

bool SaveLoadScreen::saveFileExists(PotatoHeadEngine *vm) {
	Common::Array<byte> buf;
	return readFile(vm, buf);
}

bool SaveLoadScreen::readFile(PotatoHeadEngine *vm, Common::Array<byte> &buf) {
	buf.clear();
	Common::InSaveFile *in = vm->getSaveFileManager()->openForLoading(fileName(vm));
	if (!in)
		return false;
	buf.resize(in->size());
	if (!buf.empty())
		in->read(&buf[0], buf.size());
	delete in;
	if (buf.size() < kFirstBlock || memcmp(&buf[0], "MrPG", 4) != 0 ||
	    READ_BE_UINT16(&buf[4]) != 0 || READ_BE_UINT16(&buf[6]) != 1) {
		warning("Ignoring invalid save file %s", fileName(vm).c_str());
		buf.clear();
		return false;
	}
	return true;
}

void SaveLoadScreen::readSlots() {
	memset(_slotPicture, kNoSlot, sizeof(_slotPicture));
	Common::Array<byte> buf;
	if (!readFile(_vm, buf))
		return;
	for (uint i = 0; i < kNumSaveSlots; i++) {
		byte pic = buf[kHeaderSize + i * kEntrySize + kEntryPicture];
		if (pic)
			_slotPicture[i] = pic;
	}
}

// FUN_100231a4 + FUN_10022f00
bool SaveLoadScreen::saveSlot(uint slot) {
	Common::Array<byte> buf;
	if (!readFile(_vm, buf)) {
		buf.resize(kFirstBlock);
		memset(&buf[0], 0, buf.size());
		memcpy(&buf[0], "MrPG", 4);
		WRITE_BE_UINT16(&buf[6], 1);
		WRITE_BE_UINT32(&buf[8], kFirstBlock);
		WRITE_BE_UINT32(&buf[12], 12);
	}

	byte *entry = &buf[kHeaderSize + slot * kEntrySize];
	uint32 offset = READ_BE_UINT32(entry);
	if (offset == 0) {
		offset = READ_BE_UINT32(&buf[8]);
		WRITE_BE_UINT32(&buf[8], offset + kBlockSize);
		WRITE_BE_UINT32(entry, offset);
	}
	if (buf.size() < offset + kBlockSize) {
		uint old = buf.size();
		buf.resize(offset + kBlockSize);
		memset(&buf[old], 0, buf.size() - old);
		entry = &buf[kHeaderSize + slot * kEntrySize];
	}
	entry[kEntryPicture] = _picture;

	byte *b = &buf[offset];
	memset(b, 0, kBlockSize);
	WRITE_BE_UINT16(b + 0, 0x11);            // part slots per head
	WRITE_BE_UINT16(b + 2, kNumFlagsA);
	WRITE_BE_UINT16(b + 4, kNumFlagsB);
	WRITE_BE_UINT16(b + 6, kNumRnd);
	WRITE_BE_UINT16(b + 8, kNumVars);
	for (uint i = 0; i < 0x11; i++) {
		WRITE_BE_UINT16(b + 0x0A + i * 2, _vm->_slotsB[i]);
		WRITE_BE_UINT16(b + 0x2C + i * 2, _vm->_slotsA[i]);
	}
	memcpy(b + 0x4E, _vm->_flagsA, kNumFlagsA);
	memcpy(b + 0x5A, _vm->_flagsB, kNumFlagsB);
	memcpy(b + 0x76, _vm->_rndSlots, kNumRnd);
	memcpy(b + 0x8D, _vm->_vars, kNumVars);
	b[0xF8] = _vm->_mode;

	Common::OutSaveFile *out = _vm->getSaveFileManager()->openForSaving(fileName(_vm), false);
	if (!out) {
		warning("Could not write %s", fileName(_vm).c_str());
		return false;
	}
	out->write(&buf[0], buf.size());
	out->finalize();
	bool ok = !out->err();
	delete out;
	debugC(1, kDebugScript, "saved slot %d (scene %d)", slot, _picture);
	return ok;
}

// FUN_1002375c
void SaveLoadScreen::loadSlot(uint slot) {
	Common::Array<byte> buf;
	bool ok = readFile(_vm, buf);
	if (ok) {
		const byte *entry = &buf[kHeaderSize + slot * kEntrySize];
		uint32 offset = READ_BE_UINT32(entry);
		ok = offset != 0 && offset + kBlockSize <= buf.size();
		if (ok) {
			const byte *b = &buf[offset];
			uint nSlots = MIN<uint>(READ_BE_UINT16(b), 0x11);
			for (uint i = 0; i < 0x11; i++) {
				_vm->_slotsB[i] = i < nSlots ? READ_BE_UINT16(b + 0x0A + i * 2) : 0;
				_vm->_slotsA[i] = i < nSlots ? READ_BE_UINT16(b + 0x2C + i * 2) : 0;
			}
			memcpy(_vm->_flagsA, b + 0x4E, kNumFlagsA);
			memcpy(_vm->_flagsB, b + 0x5A, kNumFlagsB);
			memcpy(_vm->_rndSlots, b + 0x76, kNumRnd);
			memcpy(_vm->_vars, b + 0x8D, kNumVars);
			_vm->_mode = b[0xF8];
			_vm->setVar(kVarClearedOnLoad, 0);
			_picture = entry[kEntryPicture];
			debugC(1, kDebugScript, "loaded slot %d (scene %d)", slot, _picture);
		}
	}
	if (!ok) {
		_vm->resetSlots(1);
		_vm->resetSlots(0);
		memset(_vm->_flagsA, 0, kNumFlagsA);
		memset(_vm->_flagsB, 0, kNumFlagsB);
		memset(_vm->_rndSlots, 0, kNumRnd);
		memset(_vm->_vars, 0, kNumVars);
		_vm->_mode = 0;
		_picture = 0;
	}
}

} // End of namespace PotatoHead
