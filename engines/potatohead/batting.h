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

#ifndef POTATOHEAD_BATTING_H
#define POTATOHEAD_BATTING_H

#include "potatohead/actors.h"
#include "potatohead/module.h"

namespace PotatoHead {

/**
 * Module 4 (scene 17): swing the celery bat at the peas that get pitched.
 * Where a hit lands says how many steps to move along the 1..10 (easy) or
 * 1..20 board; reach the end within six pitches to win.
 * PPC 0x1001fd10..0x1002161c.
 */
class BattingGame : public Module, public ActorOwner {
public:
	explicit BattingGame(PotatoHeadEngine *vm);

	void init(uint8 param) override;
	void leave() override;
	void tick() override;
	void click(const Common::Point &p) override;
	void mouseMove(const Common::Point &p) override;
	bool testCommand(const Common::String &cmd, int a, int b) override;

	int actorEvent(uint16 frame, uint actor) override;

	enum {
		kNumActors = 0x49
	};

private:
	ActorPlayer _actors;
	Actor _table[kNumActors];

	bool _easy = true;          ///< 0x1002ed38: mode 1, the 1..10 board
	bool _waiting = false;      ///< 0x1002ed3c: round over, waiting for a click
	uint16 _swingFrame = 1;     ///< 0x1002ed3e: frame the bat starts its swing on
	uint16 _pitchesLeft = 0;    ///< 0x1002ed40
	uint16 _advance = 0;        ///< 0x1002ed42: steps the last hit is worth
	uint16 _score = 0;          ///< 0x1002ed44: steps made so far
	int _cursorHidden = 0;

	uint16 maxScore() const { return _easy ? 10 : 20; }
	uint firstCard() const;     ///< actor of the "1" card
	void op(uint16 opcode, uint16 arg);
	void hideCursor();
	void showCursor();
	void restartTimer(uint actor);
	void addBoardMarks();       ///< FUN_10020f74
	void nextPitch();           ///< FUN_10021104
	void scoreHit(uint16 where); ///< FUN_10021234
	void startRound();          ///< FUN_100213c4
	void endRound(bool won);    ///< FUN_10021420
	int classify(const Common::Point &p); ///< FUN_1002151c
};

} // End of namespace PotatoHead

#endif
