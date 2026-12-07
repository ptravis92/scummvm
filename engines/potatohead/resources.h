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

#ifndef POTATOHEAD_RESOURCES_H
#define POTATOHEAD_RESOURCES_H

#include "common/array.h"
#include "common/file.h"
#include "common/rect.h"
#include "common/str.h"
#include "audio/mixer.h"
#include "graphics/surface.h"

namespace PotatoHead {

enum {
	kTransparentColor = 23
};

enum AnimKind {
	kAnimLoop = 0,   ///< loops forever, (re)starts its sound every loop
	kAnimOnce = 1,   ///< plays once, holds the last frame
	kAnimStatic = 2  ///< never advances
};

struct Frame {
	Common::Rect rect;   ///< where the cel is drawn (left/top are what matter)
	uint16 cel;
	uint16 flags;        ///< bit 0: hold on this frame until restarted (op 3D)
	uint16 weight;       ///< preload weight (unused here)
	uint16 ticks;        ///< duration in 60 Hz ticks
};

struct Cel {
	uint32 offset = 0;   ///< absolute offset in the SCREENxx.BIN
	uint32 size = 0;
	Graphics::Surface *surface = nullptr;  ///< decoded lazily
};

/**
 * One entry of a SCREENxx.BIN container. The on-disk header doubles as
 * the runtime object in the original, so runtime state lives here too.
 */
class Anim {
public:
	~Anim();

	uint16 index = 0;
	uint16 kind = kAnimStatic;
	uint16 z = 0;
	uint32 soundOffset = 0;
	uint32 soundSize = 0;
	uint32 soundDelay = 0;
	Common::Array<Frame> frames;
	Common::Array<Cel> cels;

	// Runtime state (mirrors the flags word at +0 of the original header)
	bool playing = false;     ///< flag 1
	bool held = false;        ///< flag 2
	bool soundStarted = false;///< flag 4
	bool soundLoaded = false; ///< sound prepared (op 3E / looping add); only then does it auto-play
	bool stopSoundAtEnd = false; ///< flag 0x10
	uint16 curFrame = 0;
	uint32 nextTime = 0;
	uint32 startTime = 0;
	Audio::SoundHandle soundHandle;

	/**
	 * The original loads an anim's data when it is first staged and only
	 * rereads it after FUN_10007a78 frees it; code that moves anims around
	 * (the actor player) relies on that to get the original positions back.
	 */
	bool loaded = false;
	uint16 origKind = kAnimStatic;
	Common::Array<Frame> origFrames;

	/** FUN_10007a78: forget runtime changes, as if reread from disk. */
	void unload();

	const Frame *currentFrame() const {
		return curFrame < frames.size() ? &frames[curFrame] : nullptr;
	}
};

/** Decodes a PackBits cel bitmap (u16 w, u16 h, u16 flags, row table, rows). */
Graphics::Surface *decodeCel(Common::SeekableReadStream &s, uint32 size);

/** A SCREENxx.BIN file. Owns the Anim objects. */
class SceneFile {
public:
	~SceneFile();

	bool open(const Common::Path &path);
	void close();

	uint size() const { return _anims.size(); }
	Anim *getAnim(uint index) { return index < _anims.size() ? _anims[index] : nullptr; }

	/** Returns the decoded cel, decoding it on first use. */
	const Graphics::Surface *getCel(Anim *anim, uint cel);

	/** Returns a new stream of the raw sound block (with its 0x1C header), or nullptr. */
	Common::SeekableReadStream *getSound(const Anim *anim);

private:
	Common::File _file;
	Common::Array<Anim *> _anims;
};

/** POTATO.CSR: 47 cursors in the cel format with hotspots. */
struct CursorData {
	Graphics::Surface *surface = nullptr;
	int16 hotX = 0;
	int16 hotY = 0;
};

class CursorFile {
public:
	~CursorFile();
	bool load(const Common::Path &path);
	const CursorData *get(uint index) const { return index < _cursors.size() ? &_cursors[index] : nullptr; }
	uint size() const { return _cursors.size(); }

private:
	Common::Array<CursorData> _cursors;
};

/** Reads the PLTT palette resource out of the Win16 POTATO.EXE. */
bool loadPaletteFromExe(const Common::Path &path, byte *pal768);

} // End of namespace PotatoHead

#endif
