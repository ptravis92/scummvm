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
#include "common/memstream.h"
#include "common/substream.h"
#include "common/textconsole.h"

#include "potatohead/detection.h"
#include "potatohead/resources.h"

namespace PotatoHead {

void Anim::unload() {
	frames = origFrames;
	kind = origKind;
	curFrame = 0;
	playing = held = soundStarted = soundLoaded = stopSoundAtEnd = false;
	loaded = false;
}

Anim::~Anim() {
	for (auto &c : cels) {
		if (c.surface) {
			c.surface->free();
			delete c.surface;
		}
	}
}

Graphics::Surface *decodeCel(Common::SeekableReadStream &s, uint32 size) {
	byte *buf = new byte[size];
	if (s.read(buf, size) != size) {
		delete[] buf;
		return nullptr;
	}

	uint16 w = READ_BE_UINT16(buf);
	uint16 h = READ_BE_UINT16(buf + 2);
	const uint32 table = 6;

	Graphics::Surface *surf = new Graphics::Surface();
	surf->create(w, h, Graphics::PixelFormat::createFormatCLUT8());

	if (table + (h + 1) * 4 > size) {
		warning("decodeCel: truncated row table (%dx%d, %d bytes)", w, h, size);
		surf->fillRect(Common::Rect(w, h), kTransparentColor);
		delete[] buf;
		return surf;
	}

	for (uint y = 0; y < h; y++) {
		uint32 pos = table + READ_BE_UINT32(buf + table + y * 4);
		byte *dst = (byte *)surf->getBasePtr(0, y);
		uint x = 0;
		while (x < w && pos < size) {
			byte c = buf[pos++];
			if (c < 128) {
				uint n = MIN<uint>(c + 1, w - x);
				n = MIN<uint>(n, size - pos);
				memcpy(dst + x, buf + pos, n);
				pos += c + 1;
				x += n;
			} else if (c > 128) {
				uint n = MIN<uint>(257 - c, w - x);
				if (pos < size)
					memset(dst + x, buf[pos], n);
				pos++;
				x += n;
			}
		}
		if (x < w)
			memset(dst + x, kTransparentColor, w - x);
	}

	delete[] buf;
	return surf;
}

// ---------------------------------------------------------------------------

SceneFile::~SceneFile() {
	close();
}

void SceneFile::close() {
	for (auto *a : _anims)
		delete a;
	_anims.clear();
	_file.close();
}

bool SceneFile::open(const Common::Path &path) {
	close();
	if (!_file.open(path))
		return false;

	_file.readUint32BE();
	uint32 count = _file.readUint32BE();
	_file.readUint32BE();

	Common::Array<uint32> offsets;
	for (uint i = 0; i < count; i++) {
		uint32 off = _file.readUint32BE();
		_file.readUint32BE(); // size
		_file.readUint32BE(); // flags
		offsets.push_back(off);
	}

	for (uint i = 0; i < count; i++) {
		Anim *a = new Anim();
		_file.seek(offsets[i]);
		_file.readUint32BE();            // runtime flags
		a->index = _file.readUint16BE();
		a->kind = _file.readUint16BE();
		a->z = _file.readUint16BE();
		_file.skip(2 + 4 + 4);           // cur frame, next time, start time
		uint16 frameCount = _file.readUint16BE();
		uint16 celCount = _file.readUint16BE();
		a->soundOffset = _file.readUint32BE();
		a->soundSize = _file.readUint32BE();
		_file.skip(4 + 4);               // runtime sound handle, unknown
		a->soundDelay = _file.readUint32BE();
		uint32 frameTable = _file.readUint32BE();
		uint32 celTable = _file.readUint32BE();

		_file.seek(offsets[i] + frameTable);
		for (uint f = 0; f < frameCount; f++) {
			Frame fr;
			int16 top = _file.readSint16BE();
			int16 left = _file.readSint16BE();
			int16 bottom = _file.readSint16BE();
			int16 right = _file.readSint16BE();
			fr.rect = Common::Rect(left, top, MAX(left, right), MAX(top, bottom));
			fr.cel = _file.readUint16BE();
			fr.flags = _file.readUint16BE();
			fr.weight = _file.readUint16BE();
			fr.ticks = _file.readUint16BE();
			a->frames.push_back(fr);
		}

		_file.seek(offsets[i] + celTable);
		for (uint c = 0; c < celCount; c++) {
			Cel cel;
			cel.offset = _file.readUint32BE();
			cel.size = _file.readUint32BE();
			_file.readUint32BE();
			a->cels.push_back(cel);
		}

		a->origKind = a->kind;
		a->origFrames = a->frames;

		debugC(2, kDebugResource, "anim %d kind=%d z=%d frames=%d cels=%d sound=%d",
		       a->index, a->kind, a->z, frameCount, celCount, a->soundSize);
		_anims.push_back(a);
	}
	return true;
}

const Graphics::Surface *SceneFile::getCel(Anim *anim, uint cel) {
	if (!anim || cel >= anim->cels.size())
		return nullptr;
	Cel &c = anim->cels[cel];
	if (!c.surface) {
		_file.seek(c.offset);
		c.surface = decodeCel(_file, c.size);
	}
	return c.surface;
}

Common::SeekableReadStream *SceneFile::getSound(const Anim *anim) {
	if (!anim || anim->soundSize <= 0x1C)
		return nullptr;
	_file.seek(anim->soundOffset);
	return _file.readStream(anim->soundSize);
}

// ---------------------------------------------------------------------------

CursorFile::~CursorFile() {
	for (auto &c : _cursors) {
		if (c.surface) {
			c.surface->free();
			delete c.surface;
		}
	}
}

bool CursorFile::load(const Common::Path &path) {
	Common::File f;
	if (!f.open(path))
		return false;

	f.readUint32BE();
	uint32 count = f.readUint32BE();

	struct Entry {
		int16 hotY, hotX;
		uint32 offset, size;
	};
	Common::Array<Entry> entries;
	for (uint i = 0; i < count; i++) {
		Entry e;
		f.readUint32BE();     // flags / unknown
		e.hotY = f.readSint16BE();
		e.hotX = f.readSint16BE();
		e.offset = f.readUint32BE();
		e.size = f.readUint32BE();
		entries.push_back(e);
	}

	for (auto &e : entries) {
		CursorData cd;
		cd.hotX = e.hotX;
		cd.hotY = e.hotY;
		f.seek(e.offset);
		cd.surface = decodeCel(f, e.size);
		_cursors.push_back(cd);
	}
	return true;
}

// ---------------------------------------------------------------------------

bool loadPaletteFromExe(const Common::Path &path, byte *pal) {
	Common::File f;
	if (!f.open(path))
		return false;

	if (f.readUint16LE() != 0x5A4D) // MZ
		return false;
	f.seek(0x3C);
	uint32 ne = f.readUint32LE();
	f.seek(ne);
	if (f.readUint16LE() != 0x454E) // NE
		return false;
	f.seek(ne + 0x24);
	uint32 rt = ne + f.readUint16LE();
	f.seek(rt);
	uint16 shift = f.readUint16LE();

	for (;;) {
		uint16 type = f.readUint16LE();
		if (type == 0)
			break;
		uint16 count = f.readUint16LE();
		f.skip(4);

		Common::String name;
		if (!(type & 0x8000)) {
			int64 here = f.pos();
			f.seek(rt + type);
			byte len = f.readByte();
			for (uint i = 0; i < len; i++)
				name += (char)f.readByte();
			f.seek(here);
		}

		for (uint i = 0; i < count; i++) {
			uint32 off = (uint32)f.readUint16LE() << shift;
			f.skip(10);
			if (name == "PLTT") {
				f.seek(off);
				for (uint c = 0; c < 256; c++) {
					byte b = f.readByte();
					byte g = f.readByte();
					byte r = f.readByte();
					f.readByte();
					pal[c * 3 + 0] = r;
					pal[c * 3 + 1] = g;
					pal[c * 3 + 2] = b;
				}
				return true;
			}
		}
	}
	return false;
}

} // End of namespace PotatoHead
