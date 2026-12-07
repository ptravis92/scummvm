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

#include "audio/audiostream.h"
#include "audio/decoders/raw.h"
#include "common/config-manager.h"
#include "common/debug-channels.h"
#include "common/events.h"
#include "common/file.h"
#include "common/tokenizer.h"
#include "common/fs.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/cursorman.h"
#include "graphics/paletteman.h"
#include "image/bmp.h"

#include "potatohead/console.h"
#include "potatohead/potatohead.h"

namespace PotatoHead {

PotatoHeadEngine *g_engine;

PotatoHeadEngine::PotatoHeadEngine(OSystem *syst, const ADGameDescription *gameDesc)
	: Engine(syst), _gameDescription(gameDesc), _rnd("potatohead") {
	g_engine = this;
	memset(_palette, 0, sizeof(_palette));
	initState();

	const Common::FSNode gameDataDir(ConfMan.getPath("path"));
	SearchMan.addSubDirectoryMatching(gameDataDir, "DATA");
}

PotatoHeadEngine::~PotatoHeadEngine() {
	delete _module;
	_backBuffer.free();
}

uint32 PotatoHeadEngine::getFeatures() const {
	return _gameDescription->flags;
}

Common::String PotatoHeadEngine::getGameId() const {
	return _gameDescription->gameId;
}

uint32 PotatoHeadEngine::getTicks() const {
	return (uint32)((uint64)_system->getMillis() * 60 / 1000);
}

// Mirrors FUN_100111c0 (game init)
void PotatoHeadEngine::initState() {
	memset(_vars, 0, sizeof(_vars));
	memset(_flagsA, 0, sizeof(_flagsA));
	memset(_flagsB, 0, sizeof(_flagsB));
	memset(_rndSlots, 0xFF, sizeof(_rndSlots));
	resetSlots(1);
	resetSlots(0);
	_mode = 0;
	_trigger = 0xFFFF;
}

Common::Error PotatoHeadEngine::run() {
	initGraphics(kScreenWidth, kScreenHeight);
	_backBuffer.create(kScreenWidth, kScreenHeight, Graphics::PixelFormat::createFormatCLUT8());
	setDebugger(new Console());
	if (ConfMan.hasKey("potatohead_dump_dir"))
		_dumpDir = ConfMan.getPath("potatohead_dump_dir");
	if (ConfMan.hasKey("potatohead_test_script")) {
		Common::FSNode node(ConfMan.getPath("potatohead_test_script"));
		Common::SeekableReadStream *ts = node.createReadStream();
		if (ts) {
			while (!ts->eos()) {
				Common::String line = ts->readLine();
				line.trim();
				if (!line.empty() && line[0] != '#')
					_testLines.push_back(line);
			}
			delete ts;
		}
	}

	if (!loadPaletteFromExe("POTATO.EXE", _palette))
		return Common::Error(Common::kNoGameDataFoundError, "POTATO.EXE (palette)");
	if (!_scripts.load("POTATO.DAT"))
		return Common::Error(Common::kNoGameDataFoundError, "POTATO.DAT");
	if (!_cursors.load("POTATO.CSR"))
		return Common::Error(Common::kNoGameDataFoundError, "POTATO.CSR");

	// Start black; op 2B fades the palette in.
	byte black[256 * 3];
	memset(black, 0, sizeof(black));
	_system->getPaletteManager()->setPalette(black, 0, 256);
	CursorMan.replaceCursorPalette(_palette, 0, 256);
	setCursor(kCursorArrow);
	CursorMan.showMouse(true);

	changeScene(kStartScene);

	while (!shouldQuit()) {
		pollEvents(true);
		runTestScript();
		if (_nextScene != kNoScene) {
			uint16 s = _nextScene;
			_nextScene = kNoScene;
			changeScene(s);
		}
		update();
		_system->delayMillis(10);
	}

	stopAllSounds();
	return Common::kNoError;
}

// ---------------------------------------------------------------------------
// Events

void PotatoHeadEngine::pollEvents(bool allowInput) {
	Common::Event e;
	while (_system->getEventManager()->pollEvent(e)) {
		switch (e.type) {
		case Common::EVENT_MOUSEMOVE:
			_mouse = e.mouse;
			if (_module)
				_module->mouseMove(_mouse);
			else if (allowInput)
				onMouseMove();
			break;
		case Common::EVENT_LBUTTONDOWN:
			_mouse = e.mouse;
			if (!allowInput || _busy)
				break;
			if (_module)
				_module->click(_mouse);
			else if (_cursorHide == 0)
				onClick();
			break;
		case Common::EVENT_LBUTTONUP:
			_mouse = e.mouse;
			if (allowInput && !_busy && _module)
				_module->mouseUp(_mouse);
			break;
		default:
			break;
		}
	}
}

// FUN_10011928: region cursor, unless a special (>= 9) cursor is active
void PotatoHeadEngine::onMouseMove() {
	if (_busy || _cursorId >= 9)
		return;
	int r = findRegion(_mouse);
	uint16 c = 0;
	if (r >= 0)
		c = _scripts.get(_curScene)->regions[r].cursor;
	setCursor(c);
}

// FUN_10011800
void PotatoHeadEngine::onClick() {
	int r = findRegion(_mouse);
	if (r < 0)
		return;
	debugC(1, kDebugScript, "click (%d,%d) -> region %d", _mouse.x, _mouse.y, r);
	runRegion(r);
	if (_nextScene != kNoScene) {
		uint16 s = _nextScene;
		_nextScene = kNoScene;
		changeScene(s);
	}
	onMouseMove();
}

// FUN_10011074
int PotatoHeadEngine::findRegion(const Common::Point &p) {
	SceneScript *sc = _scripts.get(_curScene);
	if (!sc)
		return -1;
	for (uint i = 0; i < sc->regions.size(); i++) {
		const Region &r = sc->regions[i];
		if (r.flags & kRegionDisabled)
			continue;
		if (!r.rect.contains(p))
			continue;
		if (r.flags & kRegionPixelHit) {
			Anim *a = animAt(p);
			if (!a || (a->kind == kAnimStatic && a->frames.size() <= 1))
				continue;
		}
		return i;
	}
	return -1;
}

// FUN_100087a8: topmost staged anim with an opaque pixel under p
Anim *PotatoHeadEngine::animAt(const Common::Point &p) {
	for (int i = _stage.size() - 1; i >= 0; i--) {
		Anim *a = _stage[i];
		const Frame *f = a->currentFrame();
		if (!f)
			continue;
		const Graphics::Surface *cel = _sceneFile.getCel(a, f->cel);
		if (!cel)
			continue;
		int x = p.x - f->rect.left, y = p.y - f->rect.top;
		if (x < 0 || y < 0 || x >= cel->w || y >= cel->h)
			continue;
		if (*(const byte *)cel->getBasePtr(x, y) != kTransparentColor)
			return a;
	}
	return nullptr;
}

// ---------------------------------------------------------------------------
// Main tick (FUN_10011658)

void PotatoHeadEngine::update() {
	if (_module) {
		_module->tick();
		if (_pendingModule >= 0) {
			uint m = _pendingModule;
			_pendingModule = -1;
			switchModule(m, 0);
		}
		render();
		return;
	}

	animAdvance(getTicks());

	if (_trigger != 0xFFFF) {
		Anim *a = findStaged(_trigger & 0xFF);
		if (a && !a->playing) {
			uint16 region = _trigger >> 8;
			_trigger = 0xFFFF;
			debugC(1, kDebugScript, "trigger: anim %d done -> region %d", a->index, region);
			runRegion(region);
			if (_nextScene != kNoScene && _runDepth == 0) {
				uint16 s = _nextScene;
				_nextScene = kNoScene;
				changeScene(s);
			}
		}
	}

	if (_busy && _cursorHide == 0) {
		uint32 now = getTicks();
		if (now >= _busyCursorTime) {
			setCursor(_busyCursor);
			if (++_busyCursor > kCursorBusyLast)
				_busyCursor = kCursorBusyFirst;
			_busyCursorTime = now + 15;
		}
	}

	render();
}

// FUN_10008168
void PotatoHeadEngine::animAdvance(uint32 now) {
	for (uint i = 0; i < _stage.size(); i++) {
		Anim *a = _stage[i];

		if (a->kind == kAnimStatic || !a->playing || a->held) {
			if (a->stopSoundAtEnd && !a->playing) {
				a->stopSoundAtEnd = false;
				stopAnimSound(a);
			}
			continue;
		}

		uint count = a->frames.size();
		if (now >= a->nextTime && a->curFrame < count) {
			uint f = a->curFrame;
			for (;;) {
				f++;
				if (f == count) {
					if (a->kind == kAnimOnce) {
						f = count - 1;
						a->playing = false;
						a->held = false;
						a->nextTime = now + 1;
					} else {
						if (a->soundLoaded && a->soundSize) {
							stopAnimSound(a);
							a->startTime = now;
							a->soundStarted = false;
						}
						f = 0;
					}
				} else if (f + 1 == count && a->kind == kAnimOnce && a->stopSoundAtEnd) {
					stopAnimSound(a);
				}
				a->nextTime += a->frames[f].ticks;
				if (a->frames[f].flags & 1) {
					a->held = true;
					break;
				}
				if (now < a->nextTime || f >= count)
					break;
			}
			a->curFrame = f;
		}

		if (!a->soundStarted && a->soundLoaded && a->soundSize &&
		    a->startTime + a->soundDelay <= now) {
			playAnimSound(a);
			a->soundStarted = true;
		}
	}
}

// ---------------------------------------------------------------------------
// Stage

Anim *PotatoHeadEngine::findStaged(uint16 index) {
	for (auto *a : _stage)
		if (a->index == index)
			return a;
	return nullptr;
}

// Insert sorted by z; an anim with the same z is replaced (FUN_10009398 / op 16).
void PotatoHeadEngine::stageAdd(uint16 index) {
	Anim *a = _sceneFile.getAnim(index);
	if (!a)
		return;

	uint pos = 0;
	while (pos < _stage.size() && _stage[pos]->z < a->z)
		pos++;
	if (pos < _stage.size() && _stage[pos]->z == a->z) {
		Anim *old = _stage[pos];
		if (old != a) {
			old->playing = old->held = false;
			stopAnimSound(old);
			_stage[pos] = a;
		}
	} else {
		_stage.insert_at(pos, a);
	}

	a->loaded = true;
	a->curFrame = 0;
	a->playing = false;
	a->held = false;
	if (a->kind == kAnimLoop) {
		if (a->soundSize)
			a->soundLoaded = true;
		animStart(a, true);
	}
}

void PotatoHeadEngine::stageInsert(Anim *a) {
	uint pos = 0;
	while (pos < _stage.size() && _stage[pos]->z < a->z)
		pos++;
	_stage.insert_at(pos, a);
	a->loaded = true;
}

// FUN_10012648: side 1 = Mr. Potato Head (slotsB), side 0 = Mrs. (slotsA)
void PotatoHeadEngine::resetSlots(int side) {
	uint16 *s = side ? _slotsB : _slotsA;
	memset(s, 0, kNumSlots * sizeof(uint16));
	s[0] = 0x58;
	s[1] = 0x59;
	s[2] = 0x5A;
	if (side == 0) {
		s[8] = 0x16;
		s[12] = 0x19;
		s[7] = 0x18;
		s[3] = 0x17;
		s[9] = 0x1A;
		s[5] = 0x35;
	} else {
		s[8] = 0x11;
		s[12] = 0x14;
		s[7] = 0x13;
		s[3] = 0x12;
		s[9] = 0x15;
	}
}

// Op 1F (FUN_1000c7cc): leave the current module, enter the new one
void PotatoHeadEngine::switchModule(uint id, uint8 param) {
	if (_module) {
		Module *old = _module;
		_module = nullptr;
		old->leave();
		delete old;
	}
	if (id == 0)
		return;
	_module = createModule(this, id);
	if (!_module) {
		warning("Mini-game module %d (param %d) not implemented, scene %d", id, param, _curScene);
		return;
	}
	debugC(1, kDebugScript, "entering module %d", id);
	_module->init(param);
}

void PotatoHeadEngine::stageRemove(uint16 index) {
	for (uint i = 0; i < _stage.size(); i++) {
		if (_stage[i]->index == index) {
			Anim *a = _stage[i];
			a->playing = a->held = a->stopSoundAtEnd = false;
			stopAnimSound(a);
			_stage.remove_at(i);
			return;
		}
	}
}

void PotatoHeadEngine::stageAddOrReset(uint16 index) {
	Anim *a = findStaged(index);
	if (!a) {
		stageAdd(index);
		return;
	}
	a->curFrame = 0;
	a->playing = false;
}

// FUN_10007b38
void PotatoHeadEngine::animStart(Anim *a, bool fromStart) {
	if (fromStart)
		a->curFrame = 0;
	uint32 now = getTicks();
	a->startTime = now;
	a->nextTime = now + (a->curFrame < a->frames.size() ? a->frames[a->curFrame].ticks : 0);
	a->playing = true;
	a->held = false;
	a->soundStarted = false;
	a->stopSoundAtEnd = false;
}

void PotatoHeadEngine::playAnimSound(Anim *a, bool loop) {
	Common::SeekableReadStream *s = _sceneFile.getSound(a);
	if (!s)
		return;
	s->readUint32BE();
	uint32 len = s->readUint32BE();
	uint32 rate = s->readUint32BE();
	s->seek(0x1C);
	// Some sounds (e.g. the fish game music) have 0 in the length field
	if (len == 0 || len > s->size() - 0x1C)
		len = s->size() - 0x1C;
	byte *data = (byte *)malloc(len);
	s->read(data, len);
	delete s;

	_mixer->stopHandle(a->soundHandle);
	Audio::SeekableAudioStream *raw = Audio::makeRawStream(data, len, rate, Audio::FLAG_UNSIGNED);
	Audio::AudioStream *as = loop ? Audio::makeLoopingAudioStream(raw, 0) : raw;
	// Only background music loops
	Audio::Mixer::SoundType type = loop ? Audio::Mixer::kMusicSoundType : Audio::Mixer::kSFXSoundType;
	_mixer->playStream(type, &a->soundHandle, as);
	debugC(1, kDebugSound, "sound anim %d (%d bytes @ %d Hz)", a->index, len, rate);
}

void PotatoHeadEngine::stopAnimSound(Anim *a) {
	_mixer->stopHandle(a->soundHandle);
}

void PotatoHeadEngine::stopAllSounds() {
	for (uint i = 0; i < _sceneFile.size(); i++)
		stopAnimSound(_sceneFile.getAnim(i));
}

// ---------------------------------------------------------------------------
// Rendering

void PotatoHeadEngine::render() {
	_backBuffer.fillRect(Common::Rect(kScreenWidth, kScreenHeight), 0);
	if (_module)
		_module->drawBackground(_backBuffer);

	for (auto *a : _stage) {
		const Frame *f = a->currentFrame();
		if (!f)
			continue;
		const Graphics::Surface *cel = _sceneFile.getCel(a, f->cel);
		if (!cel)
			continue;
		int dx = f->rect.left, dy = f->rect.top;
		for (int y = 0; y < cel->h; y++) {
			int ty = dy + y;
			if (ty < 0 || ty >= kScreenHeight)
				continue;
			const byte *src = (const byte *)cel->getBasePtr(0, y);
			byte *dst = (byte *)_backBuffer.getBasePtr(0, ty);
			for (int x = 0; x < cel->w; x++) {
				int tx = dx + x;
				if (tx < 0 || tx >= kScreenWidth || src[x] == kTransparentColor)
					continue;
				dst[tx] = src[x];
			}
		}
	}

	if (_module)
		_module->drawOverlay(_backBuffer);

	if (!_dumpDir.empty() && !_busy) {
		uint32 now = getTicks();
		if (now >= _nextDumpTime) {
			_nextDumpTime = now + 120;
			dumpFrame("t");
		}
	}

	if (!_busy)
		_system->copyRectToScreen(_backBuffer.getPixels(), _backBuffer.pitch, 0, 0, kScreenWidth, kScreenHeight);
	_system->updateScreen();
}

// Debug aid: scripted input. Lines: "wait <ticks>", "click <x> <y>",
// "scene <n>", "var <n> <v>", "dump <tag>", "quit". Runs only when idle.
void PotatoHeadEngine::runTestScript() {
	if (_testPos >= _testLines.size() || getTicks() < _testWaitUntil)
		return;
	Common::StringTokenizer tok(_testLines[_testPos++], " ");
	Common::String cmd = tok.nextToken();
	int a = atoi(tok.nextToken().c_str());
	int b = atoi(tok.nextToken().c_str());
	debug(1, "test: %s %d %d", cmd.c_str(), a, b);
	if (cmd == "wait") {
		_testWaitUntil = getTicks() + a;
	} else if (cmd == "waitscene") {
		if (_curScene != a)
			_testPos--; // retry next tick
	} else if (cmd == "click") {
		_mouse = Common::Point(a, b);
		_system->warpMouse(a, b);
		if (_module) {
			_module->mouseMove(_mouse);
			_module->click(_mouse);
		} else {
			onMouseMove();
			onClick();
		}
	} else if (cmd == "move" || cmd == "up") {
		_mouse = Common::Point(a, b);
		_system->warpMouse(a, b);
		if (_module) {
			_module->mouseMove(_mouse);
			if (cmd == "up")
				_module->mouseUp(_mouse);
		} else {
			onMouseMove();
		}
	} else if (_module && _module->testCommand(cmd, a, b)) {
		// handled by the mini-game
	} else if (cmd == "scene") {
		_nextScene = a;
	} else if (cmd == "mode") {
		_mode = a;
	} else if (cmd == "var") {
		setVar(a, b);
	} else if (cmd == "dump") {
		dumpFrame(tok.nextToken().empty() ? "mark" : "mark");
	} else if (cmd == "quit") {
		quitGame();
	}
}

// Debug aid: write the back buffer as BMP when potatohead_dump_dir is set
void PotatoHeadEngine::dumpFrame(const char *tag) {
	if (_dumpDir.empty())
		return;
	Common::String name = Common::String::format("%04d_s%02d_%s.bmp", _dumpCounter++, _curScene, tag);
	Common::DumpFile f;
	if (f.open(_dumpDir.appendComponent(name), true))
		Image::writeBMP(f, _backBuffer, _palette);
}

// FUN_10011fd8 (fade in) / FUN_10011cf0 (fade out): 3% palette steps
void PotatoHeadEngine::fade(bool in) {
	byte pal[256 * 3];
	if (in) {
		_busy = false;
		render();
		dumpFrame("fadein");
	}
	for (int step = 0; step <= 100 && !shouldQuit(); step += 3) {
		int level = in ? step : 100 - step;
		for (int i = 0; i < 256 * 3; i++)
			pal[i] = _palette[i] * level / 100;
		_system->getPaletteManager()->setPalette(pal, 0, 256);
		_system->updateScreen();
		pollEvents(false);
		_system->delayMillis(16);
	}
	_system->getPaletteManager()->setPalette(in ? _palette : pal, 0, 256);
	if (!in) {
		_system->fillScreen(0);
		_system->getPaletteManager()->setPalette(_palette, 0, 256);
		_busy = true;
		_busyCursorTime = 0;
	}
	_system->updateScreen();
}

// ---------------------------------------------------------------------------
// Cursor (FUN_1000d450)

void PotatoHeadEngine::setCursor(uint16 id) {
	if (id == _cursorId)
		return;
	const CursorData *cd = _cursors.get(id);
	if (!cd || !cd->surface)
		return;
	_cursorId = id;
	CursorMan.replaceCursor(*cd->surface, cd->hotX, cd->hotY, kTransparentColor);
}

void PotatoHeadEngine::updateCursorVisibility() {
	CursorMan.showMouse(_cursorHide == 0);
}

} // End of namespace PotatoHead
