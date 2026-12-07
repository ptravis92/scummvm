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

#include "potatohead/potatohead.h"
#include "potatohead/piecontest.h"
#include "potatohead/piecontestdata.h"

namespace PotatoHead {

enum {
	// Script variables (vars at 0x1002e74e)
	kVarOtherSide = 0x2C,   // 0x1002e77a: 1 = the other version of the scene
	kVarIntroDone = 0x38,   // 0x1002e786
	kVarFirstGo = 0x39,     // 0x1002e787
	kVarPlayerWon = 0x3A,   // 0x1002e788
	kVarBWon = 0x3B,        // 0x1002e789: racer B has won once
	kVarCWon = 0x3C,        // 0x1002e78a: racer C has won once
	kVarAskedA = 0x3D,      // 0x1002e78b
	kVarWonIntro = 0x3E,    // 0x1002e78c
	kVarTalkPending = 0x3F, // 0x1002e78d
	kVarWonRace = 0x40,     // 0x1002e78e

	// The racers' anims: the player's four parts, and each look of B and C
	kResPlayer1 = 0x14D,
	kResPlayer2 = 0x14E,
	kResPlayer3 = 0x14F,
	kResPlayer4 = 0x150,
	kResBDone = 0x15A,      // the anim whose end is B crossing the line
	kResBAltDone = 0x166,
	kResCDone = 0x170,
	kResCAltDone = 0x179,

	kExitRight = 0x1C,
	kExitBottom = 0xDF
};

// 0x1002ba38: click areas (left, top, right, bottom)
static const int16 kAreas[12][4] = {
	{ 539, 304, 638, 403 }, { 5, 235, 88, 342 }, { 513, 14, 587, 85 },
	{ 342, 166, 466, 278 }, { 133, 168, 606, 247 }, { 146, 119, 278, 167 },
	{ 95, 21, 184, 151 }, { 29, 48, 97, 180 }, { 283, 81, 375, 160 },
	{ 384, 125, 428, 160 }, { 433, 100, 522, 157 }, { 530, 126, 580, 157 }
};

// 0x1002ba98 / 0x1002baac / 0x1002bac4 / 0x1002bad8: the parts of racers B and C
static const uint16 kRacerB[10] = { 0x151, 0x152, 0x153, 0x154, 0x155, 0x156, 0x157, 0x158, 0x159, 0x15A };
static const uint16 kRacerBAlt[12] = { 0x15B, 0x15C, 0x15D, 0x15E, 0x15F, 0x160, 0x161, 0x162, 0x163, 0x164, 0x165, 0x166 };
static const uint16 kRacerC[10] = { 0x167, 0x168, 0x169, 0x16A, 0x16B, 0x16C, 0x16D, 0x16E, 0x16F, 0x170 };
static const uint16 kRacerCAlt[11] = { 0x171, 0x172, 0x176, 0x173, 0x174, 0x175, 0x177, 0x16D, 0x16E, 0x178, 0x179 };

void PieContest::run(uint32 addr, uint count) {
	const PieOp *ops = pieOpsAt(addr);
	if (!ops) {
		warning("pie: no op list at %08x", addr);
		return;
	}
	Common::Array<Op> list;
	for (uint i = 0; i < count; i++) {
		Op o;
		o.opcode = ops[i].opcode;
		o.arg = ops[i].arg;
		o.cond = ops[i].cond;
		o.condArg = ops[i].condArg;
		list.push_back(o);
	}
	_inScript++;
	_vm->runOps(list);
	_inScript--;
}

void PieContest::hideCursor() {
	_cursorHidden++;
	_vm->_cursorHide++;
	_vm->updateCursorVisibility();
}

void PieContest::showCursor() {
	if (_cursorHidden > 0) {
		_cursorHidden--;
		if (_vm->_cursorHide > 0)
			_vm->_cursorHide--;
	}
	_vm->updateCursorVisibility();
}

int PieContest::classify(const Common::Point &p) {
	for (int i = 0; i < 12; i++) {
		Common::Rect r(kAreas[i][0], kAreas[i][1], kAreas[i][2], kAreas[i][3]);
		if (r.contains(p))
			return i;
	}
	return -1;
}

bool PieContest::inExitStrip(const Common::Point &p) const {
	return p.x < kExitRight && p.y < kExitBottom;
}

// ---------------------------------------------------------------------------
// Module hooks

// FUN_1001ca10
void PieContest::init(uint8 param) {
	_altC = _vm->getVar(kVarCWon) != 0;
	_altB = _vm->getVar(kVarBWon) != 0;
	_fast = true;

	run(0x1002D4B6, 6);
	if (!_altC)
		run(0x1002D526, 6);
	else
		run(0x1002D4E6, 8);
	if (!_altB)
		run(0x1002D596, 6);
	else
		run(0x1002D556, 8);

	run(0x1002D5C6, 1);         // fade in
	if (_vm->getVar(kVarOtherSide) != 1)
		run(0x1002D5CE, 3);
	run(0x1002D5E6, 3);

	hideCursor();
	if (_vm->getVar(kVarOtherSide) == 1)
		run(0x1002BBAE, 9);
	else
		run(0x1002BAEE, 0x18);
	showCursor();
}

// FUN_1001d2a4
void PieContest::leave() {
	if (_talked)
		_vm->setVar(kVarTalkPending, 1);
	while (_cursorHidden > 0)
		showCursor();
	if (_vm->shouldQuit())
		return;
	run(0x1002D5FE, 1);         // fade out
	_vm->stopAllSounds();
	_vm->_nextScene = 7;
}

// FUN_1001d394: watch for the end of a race
void PieContest::tick() {
	_vm->animAdvance(_vm->getTicks());
	// The original's op 05 waits on the normal scene tick, not this one
	if (!_racing || _inScript)
		return;

	uint32 a1 = 0, a2 = 0, a3 = 0;
	uint n1 = 0, n2 = 0, n3 = 0;
	bool over = false, skipLast = false;

	if (!_playerDone) {
		uint32 bTime = 0;
		if (racerDone(_vm->getVar(kVarBWon) ? kResBAltDone : kResBDone, &bTime)) {
			scoreRace(false);
			skipLast = _vm->getVar(kVarBWon) != 0;
			if (!skipLast)
				_vm->setVar(kVarBWon, 1);
			a1 = 0x1002C9DE; n1 = 0x16;
			a2 = 0x1002CC86; n2 = 4;
			a3 = 0x1002CD4E; n3 = 0x11;
			over = true;
		}
		uint32 cTime = 0;
		if (racerDone(_vm->getVar(kVarCWon) ? kResCAltDone : kResCDone, &cTime) && (!over || cTime < bTime)) {
			scoreRace(false);
			if (!_vm->getVar(kVarCWon))
				_vm->setVar(kVarCWon, 1);
			else
				skipLast = true;
			a1 = 0x1002C936; n1 = 0x15;
			a2 = 0x1002CCA6; n2 = 4;
			a3 = 0x1002CCC6; n3 = 0x11;
			over = true;
		}
	} else {
		scoreRace(true);
		a1 = 0x1002CA8E; n1 = 0x3B;
		a2 = 0x1002CC66; n2 = 4;
		if (!_vm->getVar(kVarPlayerWon)) {
			a3 = 0x1002CDD6; n3 = 0x49;
			_vm->setVar(kVarPlayerWon, 1);
		} else {
			a3 = 0x1002D01E; n3 = 0xB;
		}
		over = true;
	}

	if (over) {
		debugC(1, kDebugScript, "pie: over, %s", _playerDone ? "player won" : "player lost");
		// The end sequence waits on anims, which ticks this again
		_racing = false;
		endRace(a1, n1, a2, n2, a3, n3, skipLast);
	}
}

// FUN_1001d5ec
void PieContest::click(const Common::Point &p) {
	if (_racing) {
		if (!_toldHow) {
			run(0x1002C90E, 5);
			_toldHow = true;
		}
		// Every second click moves the player's racer on
		if (_clicks == 1) {
			_clicks = 0;
			stepRacer(kResPlayer1);
			stepRacer(kResPlayer2);
			stepRacer(kResPlayer3);
			if (stepRacer(kResPlayer4))
				_playerDone = true;
		} else {
			_clicks++;
		}
		return;
	}

	if (inExitStrip(p)) {
		if (_atLine) {
			run(0x1002D606, 1);
			run(0x1002BBF6, 0xE);
		}
		_vm->_pendingModule = 0;
		return;
	}

	int area = classify(p);
	debugC(1, kDebugScript, "pie: click (%d,%d) -> area %d", p.x, p.y, area);
	if (area < 0)
		return;
	hideCursor();
	switch (area) {
	case 0:
		run(0x1002C37E, 8);
		break;
	case 1:
		if (!_atLine) {
			if (!_vm->getVar(kVarAskedA)) {
				run(0x1002C2DE, 10);
				_vm->setVar(kVarAskedA, 1);
			} else {
				run(0x1002C32E, 10);
			}
		}
		break;
	case 2:
		if (!_atLine)
			run(0x1002C3BE, 8);
		break;
	case 3:
		if (!_atLine)
			talkAtStart();
		else
			startRace();
		break;
	case 4:
		startRace();
		break;
	case 5:
		if (!_atLine)
			startRace();
		break;
	case 6:
		if (!_atLine)
			talkC();
		break;
	case 7:
		if (!_atLine)
			talkD();
		break;
	case 8:
	case 9:
		talkB();
		break;
	default:
		talkCRacer();
		break;
	}
	showCursor();
}

// FUN_1001d8c4
void PieContest::mouseMove(const Common::Point &p) {
	if (_racing)
		return;
	int area = classify(p);
	uint16 cursor = 0;
	if (area < 0) {
		if (inExitStrip(p))
			cursor = 2;
	} else if (!_atLine) {
		cursor = 1;
	} else if (area == 0 || area == 3 || area == 4 || area >= 8) {
		cursor = 1;
	}
	_vm->setCursor(cursor);
}

// Debug: "ready" waits until the game takes clicks again,
// "racing" waits for a race to be under way
bool PieContest::testCommand(const Common::String &cmd, int a, int b) {
	if (cmd == "ready") {
		if (_racing || _cursorHidden > 0)
			_vm->_testPos--;
		return true;
	}
	if (cmd == "racing") {
		if (!_racing)
			_vm->_testPos--;
		return true;
	}
	return false;
}

// ---------------------------------------------------------------------------
// Talk

// FUN_1001da74
void PieContest::talkAtStart() {
	if (_vm->getVar(kVarOtherSide) == 1) {
		if (!_talked) {
			if (!_vm->getVar(kVarTalkPending))
				run(0x1002BE66, 0x26);
			else
				run(0x1002BF96, 0x19);
			_talked = true;
		} else {
			run(0x1002C05E, 10);
		}
	} else if (!_vm->getVar(kVarTalkPending)) {
		if (!_vm->getVar(kVarPlayerWon) || _vm->getVar(kVarIntroDone) != 1) {
			if (_vm->getVar(kVarIntroDone) == 1) {
				run(0x1002BDC6, 10);
			} else {
				run(0x1002BCF6, 0x1A);
				_vm->setVar(kVarIntroDone, 1);
			}
		} else {
			run(0x1002BE16, 10);
		}
	} else {
		run(0x1002C0AE, 0x13);
		_vm->setVar(kVarTalkPending, 0);
	}
}

// FUN_1001dc00
void PieContest::talkC() {
	if (_vm->getVar(kVarOtherSide) != 1)
		run(0x1002C146, 9);
}

// FUN_1001dc44
void PieContest::talkD() {
	run(_vm->getVar(kVarOtherSide) == 1 ? 0x1002C1CE : 0x1002C18E, 8);
}

// FUN_1001dca4
void PieContest::talkB() {
	if (_altB)
		run(0x1002D640, 2);
	run(0x1002C20E, 0xE);
}

// FUN_1001dd40
void PieContest::talkCRacer() {
	if (_altC)
		run(0x1002D650, 2);
	run(0x1002C27E, 0xC);
}

// ---------------------------------------------------------------------------
// The race

// FUN_1001e668
void PieContest::startRace() {
	if (_vm->getVar(kVarOtherSide) == 1) {
		run(0x1002BC66, 0x12);
		return;
	}
	_racing = true;
	_playerDone = false;
	_clicks = 0;
	hideCursor();

	if (_atLine && _vm->getVar(kVarPlayerWon) && !_vm->getVar(kVarWonRace)) {
		run(0x1002D760, 12);
		if (!_raced)
			run(0x1002C5EE, 0x1D);
		else
			run(0x1002C53E, 0x16);
		run(0x1002D7C0, 1);
		_vm->setVar(kVarWonRace, 1);
	}
	if (!_atLine && _vm->getVar(kVarPlayerWon) && !_vm->getVar(kVarWonIntro)) {
		run(0x1002D7C8, 1);
		run(0x1002C6D6, 0x1B);
		run(0x1002C44E, 0x1E);
		_atLine = true;
		_vm->setVar(kVarWonIntro, 1);
		_vm->setVar(kVarWonRace, 1);
	} else if (!_atLine && !_vm->getVar(kVarWonIntro)) {
		run(0x1002C3FE, 10);
		run(0x1002D7D0, 1);
		run(0x1002C6D6, 0x1B);
		_atLine = true;
		_vm->setVar(kVarIntroDone, 1);
	} else if (!_atLine) {
		run(0x1002D7D8, 1);
		run(0x1002C6D6, 0x1B);
		_atLine = true;
	}

	if (_atLine) {
		if (!_raced) {
			run(0x1002C7AE, 0x14);
			_raced = true;
		} else {
			run(0x1002D7E0, 12);
			run(0x1002C84E, 0x12);
		}
	}

	if (!_vm->getVar(kVarFirstGo)) {
		_vm->setVar(kVarFirstGo, 1);
		run(0x1002D3FE, 0x17);
		run(0x1002D840, 1);
	}

	// Say so when the others got faster or slower
	if (!_madeHarder) {
		if (_madeEasier) {
			if (_altC)
				run(0x1002D868, 2);
			if (_altB)
				run(0x1002D878, 2);
			_madeEasier = false;
			run(0x1002D076, 0x32);
		}
	} else {
		if (_altC)
			run(0x1002D848, 2);
		if (_altB)
			run(0x1002D858, 2);
		_madeHarder = false;
		run(0x1002D206, 0x3F);
	}

	for (uint16 res = 0x148; res <= 0x14C; res++)
		startRacer(res, 100);
	run(0x1002D888, 4);

	bool bWon = _vm->getVar(kVarBWon) != 0, cWon = _vm->getVar(kVarCWon) != 0;
	const uint16 *b = bWon ? kRacerBAlt : kRacerB;
	uint nb = bWon ? ARRAYSIZE(kRacerBAlt) : ARRAYSIZE(kRacerB);
	const uint16 *c = cWon ? kRacerCAlt : kRacerC;
	uint nc = cWon ? ARRAYSIZE(kRacerCAlt) : ARRAYSIZE(kRacerC);

	uint slow = (_fast ? 0x7D : 0x96) + _vm->_rnd.getRandomNumber(49);
	for (uint k = 0; k < nb; k++)
		startRacer(b[k], slow);
	slow = (_fast ? 0x7D : 0x96) + _vm->_rnd.getRandomNumber(49);
	for (uint k = 0; k < nc; k++)
		startRacer(c[k], slow);
	debugC(1, kDebugScript, "pie: start, %s", _fast ? "fast" : "slow");

	if (_vm->getVar(kVarWonRace))
		run(0x1002D8A8, 2);
	if (!_bigFirst) {
		_bigFirst = true;
		run(0x1002D8B8, 23);
	}
	run(0x1002C8DE, 6);
	if (cWon)
		run(0x1002D970, 6);

	for (uint k = 0; k < nb; k++)
		runRacer(b[k]);
	for (uint k = 0; k < nc; k++)
		runRacer(c[k]);
}

// FUN_1001f86c: the others get slower after two (or three) losses in a
// row, and faster again after the player wins
void PieContest::scoreRace(bool won) {
	if (won) {
		_everWon = true;
		_winStreak++;
		_lossStreak = 0;
		if (_everLost && !_fast) {
			_fast = true;
			_madeHarder = true;
		}
		return;
	}
	_everLost = true;
	_winStreak = 0;
	_lossStreak++;
	if (_lossStreak == (_everWon ? 3 : 2)) {
		_fast = false;
		_madeEasier = true;
	}
}

// FUN_1001dddc
void PieContest::endRace(uint32 a1, uint n1, uint32 a2, uint n2, uint32 a3, uint n3, bool skipLast) {
	if (!_altB) {
		for (uint16 r = 0x151; r <= 0x15A; r++)
			stopRacer(r);
	} else {
		for (uint16 r = 0x15B; r <= 0x166; r++)
			stopRacer(r);
	}
	if (!_altC) {
		for (uint16 r = 0x167; r <= 0x170; r++)
			stopRacer(r);
	} else {
		for (uint k = 0; k < ARRAYSIZE(kRacerCAlt); k++)
			stopRacer(kRacerCAlt[k]);
	}

	// Everyone back on their first frame
	run(0x1002D660, 2);
	stepRacer(kResPlayer3);
	if (!_altB) {
		run(0x1002D670, 2);
		stepRacer(0x159);
	} else {
		run(0x1002D680, 2);
		stepRacer(0x165);
	}
	if (!_altC) {
		run(0x1002D690, 2);
		stepRacer(0x16F);
	} else {
		run(0x1002D6A0, 2);
		stepRacer(0x178);
	}

	run(a1, n1);
	run(a2, n2);
	if (!skipLast)
		run(a3, n3);

	run(0x1002D6B0, 4);
	if (!_altB) {
		run(0x1002D6D0, 4);
		if (_vm->getVar(kVarBWon))
			_altB = true;
	} else {
		run(0x1002D6F0, 4);
	}
	if (!_altC) {
		run(0x1002D710, 4);
		if (_vm->getVar(kVarCWon))
			_altC = true;
	} else {
		run(0x1002D730, 6);
	}
	_racing = false;
	_toldHow = false;
	showCursor();
}

// FUN_1001f950: (re)load a racer's anim and slow it down by a percentage
void PieContest::startRacer(uint16 res, uint slowdown) {
	// Op 17 frees the anim's data in the original, so it starts from the file's timing
	_vm->stageRemove(res);
	if (Anim *a = _vm->_sceneFile.getAnim(res))
		a->unload();
	_vm->stageAdd(res);
	Anim *a = _vm->findStaged(res);
	if (!a)
		return;
	for (auto &f : a->frames)
		f.ticks += f.ticks * slowdown / 100;
	a->soundLoaded = a->soundSize != 0;
}

// FUN_1001faf8
void PieContest::stopRacer(uint16 res) {
	Anim *a = _vm->_sceneFile.getAnim(res);
	if (!a)
		return;
	a->playing = a->held = false;
	_vm->stopAnimSound(a);
}

// FUN_1001fb38
void PieContest::runRacer(uint16 res) {
	if (Anim *a = _vm->findStaged(res))
		_vm->animStart(a, true);
}

// FUN_1001fbac: on to the next frame that shows something; true at the end
bool PieContest::stepRacer(uint16 res) {
	Anim *a = _vm->_sceneFile.getAnim(res);
	if (!a || a->frames.empty())
		return false;
	for (;;) {
		if (a->curFrame + 1u < a->frames.size()) {
			a->curFrame++;
		} else {
			return true;
		}
		if (a->frames[a->curFrame].rect.height() > 1)
			return false;
	}
}

bool PieContest::racerDone(uint16 res, uint32 *when) {
	Anim *a = _vm->_sceneFile.getAnim(res);
	if (!a || a->playing)
		return false;
	*when = a->nextTime;
	return true;
}

} // End of namespace PotatoHead
