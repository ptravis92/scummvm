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
#include "common/file.h"
#include "common/textconsole.h"
#include "graphics/cursorman.h"

#include "potatohead/potatohead.h"
#include "potatohead/saveload.h"
#include "potatohead/script.h"

namespace PotatoHead {

// ---------------------------------------------------------------------------
// POTATO.DAT

static void readOps(Common::SeekableReadStream &s, uint32 base, uint32 off, uint count, Common::Array<Op> &out) {
	s.seek(base + off);
	for (uint i = 0; i < count; i++) {
		Op op;
		op.opcode = s.readUint16BE();
		op.arg = s.readUint16BE();
		op.cond = s.readUint16BE();
		op.condArg = s.readUint16BE();
		out.push_back(op);
	}
}

bool ScriptFile::load(const Common::Path &path) {
	Common::File f;
	if (!f.open(path))
		return false;
	if (f.readUint32BE() != MKTAG('$', 'R', 'S', '$'))
		return false;
	f.readUint16BE();
	uint16 count = f.readUint16BE();

	Common::Array<uint32> offsets;
	f.seek(0x1FC);
	for (uint i = 0; i < count; i++) {
		f.readUint32BE(); // marker
		offsets.push_back(f.readUint32BE());
		f.readUint32BE(); // size
	}

	_scenes.resize(count);
	for (uint i = 0; i < count; i++) {
		uint32 base = offsets[i];
		f.seek(base);
		uint16 regionCount = f.readUint16BE();
		uint16 initCount = f.readUint16BE();
		uint32 regionOff = f.readUint32BE();
		uint32 initOff = f.readUint32BE();

		SceneScript &sc = _scenes[i];
		readOps(f, base, initOff, initCount, sc.init);

		for (uint r = 0; r < regionCount; r++) {
			f.seek(base + regionOff + r * 20);
			Region reg;
			int16 top = f.readSint16BE();
			int16 left = f.readSint16BE();
			int16 bottom = f.readSint16BE();
			int16 right = f.readSint16BE();
			reg.rect = Common::Rect(left, top, MAX(left, right), MAX(top, bottom));
			reg.cursor = f.readUint16BE();
			uint16 opCount = f.readUint16BE();
			reg.flags = f.readUint32BE();
			uint32 opsOff = f.readUint32BE();
			readOps(f, base, opsOff, opCount, reg.ops);
			sc.regions.push_back(reg);
		}
	}
	return true;
}

const char *opcodeName(uint16 op) {
	switch (op) {
	case 0x01: return "playSound";
	case 0x02: return "playSoundWait";
	case 0x03: return "playSoundLoop";
	case 0x04: return "animStart";
	case 0x05: return "animStartWait";
	case 0x08: return "playSoundLoopRemember";
	case 0x09: return "setFlagA";
	case 0x0A: return "clearFlagA";
	case 0x11: return "gotoScene";
	case 0x12: return "stopSounds";
	case 0x15: return "stop";
	case 0x16: return "stageAdd";
	case 0x17: return "stageRemove";
	case 0x18: return "varClear";
	case 0x19: return "varInc";
	case 0x1A: return "setFlagB";
	case 0x1B: return "clearFlagB";
	case 0x1C: return "showCursor";
	case 0x1D: return "hideCursor";
	case 0x1E: return "random";
	case 0x20: return "flush";
	case 0x21: return "stageAddLoad";
	case 0x22: return "stageReAdd";
	case 0x23: return "varDec";
	case 0x24: return "printerCheck";
	case 0x25: return "print";
	case 0x26: return "setTrigger";
	case 0x27: return "animSetFrame";
	case 0x28: return "callRegion";
	case 0x29: return "varSet";
	case 0x2B: return "fadeIn";
	case 0x2C: return "fadeOut";
	case 0x2D: return "setCursor";
	case 0x32: return "gotoSceneVar";
	case 0x33: return "quit";
	case 0x34: return "enableRegion";
	case 0x35: return "disableRegion";
	case 0x39: return "setMode";
	case 0x3B: return "wait";
	case 0x3C: return "animPrepare";
	case 0x3D: return "animGo";
	case 0x3E: return "loadSound";
	case 0x3F: return "stageAddOrReset";
	case 0x36: return "varCopy";
	case 0x38: return "removeLayerOf";
	case 0x40: return "animStop";
	case 0x47: return "preload2";
	case 0x48: return "preload";
	default: return "?";
	}
}

// ---------------------------------------------------------------------------
// Scene changes (FUN_10011a78 / FUN_10010d98)

void PotatoHeadEngine::loadScene(uint16 scene) {
	if (_module) {
		// Leaving a mini-game by other means (e.g. the debugger): drop it silently
		delete _module;
		_module = nullptr;
		CursorMan.showMouse(true);
		_cursorId = 0xFFFF;
	}
	stopAllSounds();
	_stage.clear();
	Common::String name = Common::String::format("SCREEN%02d.BIN", scene + 1);
	if (Common::File::exists(Common::Path(name))) {
		if (!_sceneFile.open(Common::Path(name)))
			warning("Could not open %s", name.c_str());
	} else {
		// Some scenes are script-only; keep the previous graphics loaded
		debugC(1, kDebugResource, "scene %d has no %s", scene, name.c_str());
	}
	if (_curScene != scene)
		_prevScene = _curScene;
	_curScene = scene;
}

void PotatoHeadEngine::changeScene(uint16 scene) {
	if (scene == _curScene)
		return;

	_trigger = 0xFFFF;
	while (!shouldQuit()) {
		debugC(1, kDebugScript, "=== scene %d (from %d)", scene, _curScene);
		loadScene(scene);
		SceneScript *sc = _scripts.get(scene);
		if (!sc) {
			warning("No script for scene %d", scene);
			return;
		}
		_trigger = 0xFFFF;
		runOps(sc->init);
		if (_nextScene == kNoScene)
			break;
		scene = _nextScene;
		_nextScene = kNoScene;
	}
	onMouseMove();
}

void PotatoHeadEngine::runRegion(uint16 region) {
	SceneScript *sc = _scripts.get(_curScene);
	if (!sc || region >= sc->regions.size()) {
		warning("runRegion: bad region %d in scene %d", region, _curScene);
		return;
	}
	_trigger = 0xFFFF;
	// Copy: ops may change scene / script state while running
	Common::Array<Op> ops = sc->regions[region].ops;
	runOps(ops);
}

// FUN_100119f8
bool PotatoHeadEngine::runOps(const Common::Array<Op> &ops) {
	_runDepth++;
	bool cont = true;
	for (uint i = 0; cont && i < ops.size() && !shouldQuit(); i++)
		cont = executeOp(ops[i]);
	_runDepth--;
	return cont;
}

// ---------------------------------------------------------------------------
// Conditions (FUN_10013f54)

bool PotatoHeadEngine::checkCondition(const Op &op) {
	uint16 c = op.cond;
	if (c & 0x8000) {
		if (_mode != 1)
			return false;
	} else if (c & 0x4000) {
		if (_mode != 2)
			return false;
	}
	c &= 0x3FFF;
	uint16 a = op.condArg;
	uint8 hi = a >> 8, lo = a & 0xFF;

	switch (c) {
	case 0x00: return true;
	case 0x01: return a < kNumFlagsB && _flagsB[a];
	case 0x05: return !(a < kNumFlagsB && _flagsB[a]);
	case 0x02: return a < kNumFlagsA && _flagsA[a];
	case 0x06: return !(a < kNumFlagsA && _flagsA[a]);
	case 0x03: return hi < kNumSlots && _slotsB[hi] == lo;
	case 0x0E: return !(hi < kNumSlots && _slotsB[hi] == lo);
	case 0x08: return hi < kNumSlots && _slotsA[hi] == lo;
	case 0x0F: return !(hi < kNumSlots && _slotsA[hi] == lo);
	case 0x04: return getVar(hi) == lo;
	case 0x10: return getVar(hi) != lo;
	case 0x07: return hi < kNumRnd && _rndSlots[hi] == lo;
	case 0x09: return _prevScene == a;
	case 0x0A:
	case 0x0B: {
		Anim *an = findStaged(a);
		bool playing = an && an->playing;
		if (playing != (c == 0x0A))
			return false;
		return _mode == 1;
	}
	case 0x0C: return _mode == 1;
	case 0x0D: return _mode == 2;
	case 0x11: return _cursorId == a;
	case 0x12: return _cursorId != a;
	case 0x13: return getVar(hi) > getVar(lo);
	case 0x14: return getVar(hi) < getVar(lo);
	case 0x15: return SaveLoadScreen::saveFileExists(this);
	case 0x16: return getVar(hi) > lo;
	case 0x17: return getVar(hi) < lo;
	default:
		warning("Unknown condition %x", c);
		return false;
	}
}

// ---------------------------------------------------------------------------
// Opcodes (FUN_100128f0). Returns false to stop the op list.

bool PotatoHeadEngine::executeOp(const Op &op) {
	if (!checkCondition(op)) {
		debugC(3, kDebugScript, "  skip %02x %s(%d)", op.opcode, opcodeName(op.opcode), op.arg);
		return true;
	}
	debugC(2, kDebugScript, "  op %02x %s(%d) [cond %04x %04x]", op.opcode, opcodeName(op.opcode),
	       op.arg, op.cond, op.condArg);

	uint16 arg = op.arg;
	uint8 hi = arg >> 8, lo = arg & 0xFF;

	switch (op.opcode) {
	case 0x01:
	case 0x02:
	case 0x03: {
		// FUN_100136ec: play the sound attached to a staged anim
		Anim *a = findStaged(arg);
		if (!a || !a->soundSize)
			break;
		a->soundLoaded = true;
		playAnimSound(a);
		if (op.opcode == 0x02) {
			_cursorHide++;
			updateCursorVisibility();
			waitWhile([&] { return _mixer->isSoundHandleActive(a->soundHandle); });
			_cursorHide--;
			updateCursorVisibility();
		}
		break;
	}
	case 0x04:
	case 0x05: {
		// FUN_100135e4
		Anim *a = findStaged(arg);
		if (!a || a->playing)
			break;
		animStart(a, true);
		if (op.opcode == 0x05) {
			_cursorHide++;
			updateCursorVisibility();
			waitWhile([&] { return a->playing; });
			_cursorHide--;
			updateCursorVisibility();
		}
		break;
	}
	case 0x08: {
		_soundAnim = arg;
		Anim *a = findStaged(arg);
		if (a && a->soundSize) {
			a->soundLoaded = true;
			playAnimSound(a);
		}
		break;
	}
	case 0x09: if (arg < kNumFlagsA) _flagsA[arg] = 1; break;
	case 0x0A: if (arg < kNumFlagsA) _flagsA[arg] = 0; break;
	case 0x11:
		_nextScene = arg;
		return false;
	case 0x12:
		stopAllSounds();
		break;
	case 0x15:
		return false;
	case 0x16:
		stageAdd(arg);
		break;
	case 0x17:
		stageRemove(arg);
		break;
	case 0x18: setVar(arg, 0); break;
	case 0x19: setVar(arg, getVar(arg) + 1); break;
	case 0x23: setVar(arg, getVar(arg) - 1); break;
	case 0x1A: if (arg < kNumFlagsB) _flagsB[arg] = 1; break;
	case 0x1B: if (arg < kNumFlagsB) _flagsB[arg] = 0; break;
	case 0x1C:
		if (_cursorHide > 0)
			_cursorHide--;
		updateCursorVisibility();
		break;
	case 0x1D:
		_cursorHide++;
		updateCursorVisibility();
		break;
	case 0x1E: {
		// FUN_10012c98: random 0..lo-1, never the same as last time
		if (hi >= kNumRnd || lo == 0)
			break;
		uint8 v;
		int guard = 0;
		do {
			v = _rnd.getRandomNumber(lo - 1);
		} while (v == _rndSlots[hi] && lo > 1 && ++guard < 100);
		_rndSlots[hi] = v;
		break;
	}
	case 0x20:
		render();
		break;
	case 0x21:
		stageAdd(arg);
		if (Anim *a = findStaged(arg))
			a->soundLoaded = a->soundSize != 0;
		break;
	case 0x22:
		stageRemove(arg);
		stageAdd(arg);
		break;
	case 0x26:
		_trigger = arg;
		break;
	case 0x27: {
		Anim *a = findStaged(arg & 0x7FF);
		if (a) {
			uint16 f = arg >> 11;
			if (f < a->frames.size())
				a->curFrame = f;
		}
		break;
	}
	case 0x28: {
		// Subroutine call: run region ops, keep the current trigger
		SceneScript *sc = _scripts.get(_curScene);
		if (sc && arg < sc->regions.size()) {
			// FUN_10012514: the callee's result is ignored, the caller continues
			Common::Array<Op> ops = sc->regions[arg].ops;
			runOps(ops);
		}
		break;
	}
	case 0x29: setVar(hi, lo); break; // FUN_10013b50: vars[hi] = lo
	case 0x2A:
		// FUN_10012648(1), (0): both Potato Heads back to their default parts
		resetSlots(1);
		resetSlots(0);
		break;
	case 0x2B:
		_cursorId = 0xFFFF;
		setCursor(kCursorArrow);
		fade(true);
		break;
	case 0x2C:
		fade(false);
		break;
	case 0x2D:
		setCursor(arg);
		break;
	case 0x2E: setVar(arg, _cursorId & 0xFF); break;
	case 0x2F:
		if (Anim *a = findStaged(arg))
			stopAnimSound(a);
		break;
	case 0x30: setVar(arg, _prevScene & 0xFF); break;
	case 0x31:
		break;
	case 0x32:
		_nextScene = getVar(arg);
		return false;
	case 0x33:
		quitGame();
		return false;
	case 0x34:
	case 0x35: {
		SceneScript *sc = _scripts.get(_curScene);
		if (sc && arg < sc->regions.size()) {
			if (op.opcode == 0x34)
				sc->regions[arg].flags &= ~kRegionDisabled;
			else
				sc->regions[arg].flags |= kRegionDisabled;
		}
		break;
	}
	case 0x36: setVar(lo, getVar(hi)); break;
	case 0x37: setCursor(getVar(arg)); break;
	case 0x38: {
		// FUN_10013498: remove whatever occupies the z layer of res `arg`
		Anim *ref = _sceneFile.getAnim(arg);
		if (!ref)
			break;
		for (auto *a : _stage) {
			if (a->z == ref->z) {
				stageRemove(a->index);
				break;
			}
		}
		break;
	}
	case 0x39:
		_mode = arg;
		break;
	case 0x3A:
		if (Anim *a = findStaged(arg))
			a->stopSoundAtEnd = true;
		break;
	case 0x3B: {
		uint32 end = getTicks() + arg * 15;
		waitWhile([&] { return getTicks() < end; });
		break;
	}
	case 0x3C: {
		// FUN_1001316c: add + load sound, start, then hold until op 3D
		stageAdd(arg);
		Anim *a = findStaged(arg);
		if (a) {
			a->soundLoaded = a->soundSize != 0;
			animStart(a, true);
			a->held = true;
		}
		break;
	}
	case 0x3D: {
		uint32 now = getTicks();
		for (auto *a : _stage) {
			if (a->held) {
				a->held = false;
				a->playing = true;
				a->startTime = now;
				a->nextTime = now + (a->currentFrame() ? a->currentFrame()->ticks : 0);
				a->soundStarted = false;
			}
		}
		break;
	}
	case 0x3E:
		if (Anim *a = findStaged(arg))
			a->soundLoaded = a->soundSize != 0;
		break;
	case 0x3F:
		stageAddOrReset(arg);
		break;
	case 0x40:
		if (Anim *a = findStaged(arg)) {
			a->playing = a->held = false;
			stopAnimSound(a);
		}
		break;
	case 0x41: _timerBase = arg; break;
	case 0x42: _timerStart = _timerBase * arg; break;
	case 0x43: _timerLen = _timerBase * arg; break;
	case 0x44: {
		// FUN_10012728: drop the part of anim `arg` that lies in
		// [timerStart, timerStart + timerLen) (positions in frame-ms units),
		// folding the skipped ticks into the last kept frame.
		Anim *a = findStaged(arg);
		if (!a)
			break;
		uint32 start = _timerStart, end = _timerStart + _timerLen;
		uint32 pos = 0, removed = 0;
		Frame *lastKept = nullptr;
		bool done = false;
		for (auto &f : a->frames) {
			uint16 w = f.weight;
			if (!done && pos >= start) {
				if (pos < end) {
					removed += f.ticks;
					f.ticks = 0;
				} else {
					done = true;
					if (lastKept)
						lastKept->ticks += removed;
				}
			}
			if (removed == 0)
				lastKept = &f;
			pos += w;
		}
		break;
	}
	case 0x46:
		// TODO: vars[arg] = word at 0x1002e74c (writer not identified yet)
		setVar(arg, 0);
		break;
	case 0x49:
		// FUN_10011520(0) without the fade: blank the screen, busy cursor
		if (!_busy) {
			_busy = true;
			_busyCursorTime = 0;
		}
		break;
	case 0x24:
		// FUN_1000daa8: open the printer driver; vars[arg] = error (0 = ready).
		// ScummVM can't print, so report no printer.
		setVar(arg, 1);
		break;
	case 0x25:
		// FUN_10013958: print the Potato Head picture selected by vars[1];
		// vars[arg] = success. Printing is not supported.
		setVar(arg, 0);
		break;
	case 0x45: if (hi < kNumRnd) _rndSlots[hi] = lo; break; // FUN_10013b60
	case 0x47:
	case 0x48:
		// preload budget: irrelevant on modern machines
		break;
	case 0x1F:
		switchModule(lo, hi);
		break;
	default:
		warning("Unimplemented opcode %02x (%d) in scene %d", op.opcode, arg, _curScene);
		break;
	}
	return true;
}

} // End of namespace PotatoHead
