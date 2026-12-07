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

#ifndef POTATOHEAD_PIECONTEST_H
#define POTATOHEAD_PIECONTEST_H

#include "potatohead/module.h"

namespace PotatoHead {

/**
 * Module 5 (scene 13): the pie-eating contest. The Potato Heads race the
 * artichokes and the tomatoes to finish their pies: every second click
 * takes a bite, while the others eat as anims at a random speed that adapts
 * to how the player has been doing. Most of what happens is script op lists
 * in the original's data (piecontestdata.h). PPC 0x1001ca10..0x1001fd10.
 */
class PieContest : public Module {
public:
	explicit PieContest(PotatoHeadEngine *vm) : Module(vm) {}

	void init(uint8 param) override;
	void leave() override;
	void tick() override;
	void click(const Common::Point &p) override;
	void mouseMove(const Common::Point &p) override;
	bool testCommand(const Common::String &cmd, int a, int b) override;

private:
	bool _atLine = false;       ///< 0x1002ed0c: racers lined up at the start
	bool _playerDone = false;   ///< 0x1002ed10
	bool _toldHow = false;      ///< 0x1002ed14
	bool _racing = false;       ///< 0x1002ed18
	uint16 _clicks = 0;         ///< 0x1002ed1c
	uint16 _lossStreak = 0;     ///< 0x1002ed1e
	uint16 _winStreak = 0;      ///< 0x1002ed20
	bool _bigFirst = false;     ///< 0x1002ece4
	bool _talked = false;       ///< 0x1002ece8
	bool _raced = false;        ///< 0x1002ecec
	bool _everWon = false;      ///< 0x1002ecf0
	bool _everLost = false;     ///< 0x1002ecf4
	bool _madeHarder = false;   ///< 0x1002ecf8
	bool _madeEasier = false;   ///< 0x1002ecfc
	bool _altB = false;         ///< 0x1002ed04: racer B's second look
	bool _altC = false;         ///< 0x1002ed00: racer C's second look
	bool _fast = true;          ///< 0x1002ba34: the others run faster
	int _cursorHidden = 0;
	int _inScript = 0;

	void run(uint32 addr, uint count);   ///< FUN_100119f8 on a list of the original
	void hideCursor();
	void showCursor();
	int classify(const Common::Point &p); ///< FUN_1001d9c4
	bool inExitStrip(const Common::Point &p) const;

	void talkAtStart();          ///< FUN_1001da74
	void talkC();                ///< FUN_1001dc00
	void talkD();                ///< FUN_1001dc44
	void talkB();                ///< FUN_1001dca4
	void talkCRacer();           ///< FUN_1001dd40
	void startRace();            ///< FUN_1001e668
	void scoreRace(bool won);    ///< FUN_1001f86c
	void endRace(uint32 a1, uint n1, uint32 a2, uint n2, uint32 a3, uint n3, bool skipLast); ///< FUN_1001dddc

	void startRacer(uint16 res, uint slowdown); ///< FUN_1001f950
	void stopRacer(uint16 res);                  ///< FUN_1001faf8
	void runRacer(uint16 res);                   ///< FUN_1001fb38
	bool stepRacer(uint16 res);                  ///< FUN_1001fbac
	bool racerDone(uint16 res, uint32 *when);
};

} // End of namespace PotatoHead

#endif
