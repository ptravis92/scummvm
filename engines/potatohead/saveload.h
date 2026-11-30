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

#ifndef POTATOHEAD_SAVELOAD_H
#define POTATOHEAD_SAVELOAD_H

#include "common/array.h"

#include "potatohead/module.h"

namespace PotatoHead {

/**
 * The original save (module 6) and load (module 7) screens in scene 22.
 * Twelve slots, each showing a picture of the scene it was saved in.
 *
 * The data keeps the layout of the original POTATO.SAV ("MrPG" header,
 * 12 slot entries of 0x28 bytes, 0x400-byte state blocks) but lives in a
 * single ScummVM save file, <target>.sav.
 *
 * Reimplemented from PPC 0x10022988..0x10024620.
 */
class SaveLoadScreen : public Module {
public:
	SaveLoadScreen(PotatoHeadEngine *vm, bool load);

	/** Condition 0x15 / FUN_100243fc(1): is there a readable save file? */
	static bool saveFileExists(PotatoHeadEngine *vm);

	void init(uint8 param) override;
	void leave() override;
	void tick() override;
	void click(const Common::Point &p) override;
	void mouseMove(const Common::Point &p) override;
	void drawOverlay(Graphics::Surface &dst) override;

private:
	enum {
		kNumSaveSlots = 12,
		kNoSlot = 0x80,
		kHitButton = 0x82,
		kHitExit = 0x83
	};

	bool _load;
	bool _started = false;        ///< ed58
	bool _holding = false;        ///< ed64: save picture on the cursor
	bool _pictureCursor = false;  ///< ed5c
	bool _hasPicture = false;     ///< ed68
	uint8 _picture = 0;           ///< ed56: scene to save / resume
	uint16 _highlight = 0;        ///< ed54: highlight anim shown (0 = none)
	uint8 _slotPicture[kNumSaveSlots];///< edd0 (kNoSlot = empty)
	Common::Rect _pictureRect[kNumSaveSlots]; ///< ed70

	const Graphics::Surface *pictureCel(uint8 picture);  ///< FUN_10023d50
	void setPictureCursor();                              ///< FUN_10023b64
	uint16 hitTest(const Common::Point &p);               ///< FUN_10024100
	void highlight(uint16 slot);                          ///< FUN_10023da0
	void runOp(uint16 opcode, uint16 arg);

	// Save file (FUN_100243fc, FUN_100242ac, FUN_100241b8, FUN_10022f00, FUN_1002375c)
	static Common::String fileName(PotatoHeadEngine *vm);
	static bool readFile(PotatoHeadEngine *vm, Common::Array<byte> &buf);
	void readSlots();
	bool saveSlot(uint slot);
	void loadSlot(uint slot);
};

} // End of namespace PotatoHead

#endif
