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

#include "potatohead/batting.h"
#include "potatohead/potatohead.h"

namespace PotatoHead {

enum {
	kCbSwing = 1,   // FUN_1002055c: the bat; a hit if the pea is in reach
	kCbPitch,       // FUN_1002069c: the pea flying past
	kCbHomeRun,     // FUN_10020b24: the tomato cheers
	kCbHit,         // FUN_10020734: the pea flying off the bat
	kCbPitcher,     // FUN_1002048c
	kCbPod,         // FUN_100204b0: the pod showing the peas left
	kCbPoints,      // FUN_100207c0: where the pea landed
	kCbCard,        // FUN_10020a08: a number card on the board lights up
	kCbCount,       // FUN_10020930
	kCbStars,       // FUN_10020e14: the end of the board is reached
	kCbIntro,       // FUN_10020db8

	kResBackground = 0,
	kResStarsA = 6,
	kResStarsB = 7,
	kResBoardEasy = 5,
	kResBoardHard = 0x25,
	kResLeftVoice = 0x83,
	kResRightVoice = 0x84,
	kResExit = 0x87,

	kActorBatEasy = 0,
	kActorBatHard = 1,
	kActorPeaEasy = 2,
	kActorPeaHard = 3,
	kActorHomeRunEasy = 4,
	kActorHomeRunHard = 5,
	kActorPitcher = 0x14,
	kActorFirstPod = 0x15,
	kActorLastPod = 0x19,
	kActorPointsEasy = 0x1A,
	kActorPointsHard = 0x1F,
	kActorCardsEasy = 0x24,
	kActorExtraCardEasy = 0x2E,
	kActorCardsHard = 0x2F,
	kActorExtraCardHard = 0x43,
	kActorCount = 0x44,
	kActorStars = 0x45,
	kActorIntro = 0x46,

	kPitches = 6,
	kMaxWins = 3,
	kVarBattingWins = 0x62  // 0x1002e7b0
};

// Actor table at 0x1002da1c; the bats' data points at the hit tables below
static const struct {
	uint16 anim;
	uint8 callback;
	uint32 data;
} kActorDefs[BattingGame::kNumActors] = {
	{ 32, kCbSwing, 0x0 }, { 72, kCbSwing, 0x0 }, { 31, kCbPitch, 0x0 },
	{ 71, kCbPitch, 0x0 }, { 121, kCbHomeRun, 0x40047 }, { 126, kCbHomeRun, 0x40048 },
	{ 24, kCbHit, 0x5 }, { 25, kCbHit, 0x4 }, { 26, kCbHit, 0x3 },
	{ 27, kCbHit, 0x4 }, { 28, kCbHit, 0x1 }, { 29, kCbHit, 0x2 },
	{ 30, kCbHit, 0x0 }, { 64, kCbHit, 0x5 }, { 65, kCbHit, 0x1 },
	{ 66, kCbHit, 0x2 }, { 67, kCbHit, 0x4 }, { 68, kCbHit, 0x4 },
	{ 69, kCbHit, 0x3 }, { 70, kCbHit, 0x0 }, { 78, kCbPitcher, 0x0 },
	{ 73, kCbPod, 0x0 }, { 74, kCbPod, 0x0 }, { 75, kCbPod, 0x0 },
	{ 76, kCbPod, 0x0 }, { 77, kCbPod, 0x0 }, { 8, kCbPoints, 0x0 },
	{ 9, kCbPoints, 0x0 }, { 10, kCbPoints, 0x0 }, { 11, kCbPoints, 0x0 },
	{ 12, kCbPoints, 0x0 }, { 38, kCbPoints, 0x0 }, { 39, kCbPoints, 0x0 },
	{ 40, kCbPoints, 0x0 }, { 41, kCbPoints, 0x0 }, { 42, kCbPoints, 0x0 },
	{ 13, kCbCard, 0x0 }, { 14, kCbCard, 0x0 }, { 15, kCbCard, 0x0 },
	{ 16, kCbCard, 0x0 }, { 17, kCbCard, 0x0 }, { 18, kCbCard, 0x0 },
	{ 19, kCbCard, 0x0 }, { 20, kCbCard, 0x0 }, { 21, kCbCard, 0x0 },
	{ 22, kCbCard, 0x0 }, { 23, kCbCard, 0x0 }, { 43, kCbCard, 0x0 },
	{ 44, kCbCard, 0x0 }, { 45, kCbCard, 0x0 }, { 46, kCbCard, 0x0 },
	{ 47, kCbCard, 0x0 }, { 48, kCbCard, 0x0 }, { 49, kCbCard, 0x0 },
	{ 50, kCbCard, 0x0 }, { 51, kCbCard, 0x0 }, { 52, kCbCard, 0x0 },
	{ 53, kCbCard, 0x0 }, { 54, kCbCard, 0x0 }, { 55, kCbCard, 0x0 },
	{ 56, kCbCard, 0x0 }, { 57, kCbCard, 0x0 }, { 58, kCbCard, 0x0 },
	{ 59, kCbCard, 0x0 }, { 60, kCbCard, 0x0 }, { 61, kCbCard, 0x0 },
	{ 62, kCbCard, 0x0 }, { 63, kCbCard, 0x0 }, { 120, kCbCount, 0x0 },
	{ 79, kCbStars, 0x50 }, { 119, kCbIntro, 0x0 }, { 133, kCbPoints, 0x0 },
	{ 134, kCbPoints, 0x0 }
};

enum { kHitTableSize = 27 };

// 0x1002d9b0 / 0x1002d9e6: the pea actor, then for each of its frames the
// actor that flies off the bat when it's hit there
static const uint16 kHitsEasy[kHitTableSize] = {
	kActorPeaEasy,
	0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
	7, 7, 7, 7, 0x0C, 0x0A, 8, 0x0B, 9, 6, 6, 0xFFFF, 0xFFFF, 0xFFFF
};
static const uint16 kHitsHard[kHitTableSize] = {
	kActorPeaHard,
	0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
	0x11, 0x11, 0x11, 0x13, 0x0E, 0x12, 0x0F, 0x10, 0x0D, 0x0D, 0xFFFF, 0xFFFF, 0xFFFF
};

// FUN_1002151c: the people at the sides say something when clicked
// (left, top, right, bottom)
static const int16 kLeftPerson[4] = { 8, 192, 105, 291 };
static const int16 kRightPerson[4] = { 520, 180, 615, 292 };

static bool inside(const int16 *r, const Common::Point &p) {
	return Common::Rect(r[0], r[1], r[2], r[3]).contains(p);
}

enum {
	kClickPlayAgain = 2,
	kClickExit = 3,
	kClickLeft = 4,
	kClickRight = 5
};

BattingGame::BattingGame(PotatoHeadEngine *vm) : Module(vm), _actors(vm, this) {
	for (uint i = 0; i < kNumActors; i++) {
		Actor &a = _table[i];
		a.flags = 0;
		a.anim = kActorDefs[i].anim;
		a.trigger = 0;
		a.lastFrame = 0;
		a.callback = kActorDefs[i].callback;
		a.data = kActorDefs[i].data;
		a.handle = nullptr;
	}
	// The bats are called back on every frame
	_table[kActorBatEasy].trigger = 0xFFFF;
	_table[kActorBatHard].trigger = 0xFFFF;
}

uint BattingGame::firstCard() const {
	return _easy ? kActorCardsEasy : kActorCardsHard;
}

void BattingGame::op(uint16 opcode, uint16 arg) {
	Op o;
	o.opcode = opcode;
	o.arg = arg;
	_vm->executeOp(o);
}

void BattingGame::hideCursor() {
	_cursorHidden++;
	_vm->_cursorHide++;
	_vm->updateCursorVisibility();
}

void BattingGame::showCursor() {
	if (_cursorHidden > 0) {
		_cursorHidden--;
		if (_vm->_cursorHide > 0)
			_vm->_cursorHide--;
	}
	_vm->updateCursorVisibility();
}

// Count an anim's frames from now, after loading its parts took a while
void BattingGame::restartTimer(uint actor) {
	Anim *a = _table[actor].handle;
	if (!a)
		return;
	uint32 now = _vm->getTicks();
	a->startTime = now;
	a->nextTime = now + (a->currentFrame() ? a->currentFrame()->ticks : 0);
}

// ---------------------------------------------------------------------------
// Module hooks

// FUN_1001fd10
void BattingGame::init(uint8 param) {
	_actors.setTable(_table, kNumActors);
	_easy = _vm->_mode == 1;

	_vm->stageAdd(kResBackground);
	_vm->stageAdd(kResStarsA);
	_vm->stageAdd(kResStarsB);
	_actors.play(kActorFirstPod, true);
	_actors.play(kActorPitcher, true);
	_vm->stageAdd(_easy ? kResBoardEasy : kResBoardHard);
	addBoardMarks();
	_actors.play(_easy ? kActorBatEasy : kActorBatHard, true);

	if (Anim *bg = _vm->findStaged(kResBackground)) {
		if (bg->soundSize)
			_vm->playAnimSound(bg, true);
	}
	op(0x2B, 0);

	for (uint i = 0; i < kNumActors; i++)
		_table[i].flags = 0;
	startRound();
}

// FUN_1001ffe4
void BattingGame::leave() {
	_actors.clearTable();
	while (_cursorHidden > 0)
		showCursor();
	if (_vm->shouldQuit())
		return;
	op(0x2C, 0);
	_vm->stopAllSounds();
	_vm->_nextScene = 15;
}

// FUN_100200c4
void BattingGame::tick() {
	_actors.tick();
}

// FUN_10020154
void BattingGame::click(const Common::Point &p) {
	if (!_waiting) {
		// Swing; a click during the follow-through starts one frame later
		uint bat = _easy ? kActorBatEasy : kActorBatHard;
		Anim *a = _table[bat].handle;
		_swingFrame = 1;
		if ((_table[bat].flags & kActorPlaying) && a && a->curFrame == 1)
			_swingFrame = 2;
		_actors.play(bat);
		return;
	}

	int what = classify(p);
	debugC(1, kDebugScript, "batting: click (%d,%d) -> %d", p.x, p.y, what);
	switch (what) {
	case kClickPlayAgain:
		if (_score) {
			uint16 first = _table[firstCard()].anim;
			uint16 n = _easy ? 11 : 21;
			for (uint k = 0; k < n; k++)
				_vm->stageRemove(first + k);
		}
		_vm->stageRemove(kResExit);
		startRound();
		break;
	case kClickExit:
		_vm->setCursor(5);
		_vm->_pendingModule = 0;
		break;
	case kClickLeft:
		op(0x21, kResLeftVoice);
		op(0x05, kResLeftVoice);
		break;
	case kClickRight:
		op(0x21, kResRightVoice);
		op(0x05, kResRightVoice);
		break;
	default:
		break;
	}
}

// FUN_10020410
void BattingGame::mouseMove(const Common::Point &p) {
	// classify() always finds something, so this is always the hand
	if (_waiting)
		_vm->setCursor(1);
}

// Debug: "ready" waits for the end of a round; "swingat <n>" waits until
// the pea is on frame n, then swings
bool BattingGame::testCommand(const Common::String &cmd, int a, int b) {
	if (cmd == "ready") {
		if (!_waiting)
			_vm->_testPos--;
		return true;
	}
	if (cmd == "swingat") {
		const Actor &pea = _table[_easy ? kActorPeaEasy : kActorPeaHard];
		if (_waiting || !(pea.flags & kActorPlaying) || pea.lastFrame != a) {
			_vm->_testPos--;
			return true;
		}
		click(Common::Point(320, 240));
		return true;
	}
	return false;
}

// ---------------------------------------------------------------------------
// Actor callbacks

int BattingGame::actorEvent(uint16 frame, uint i) {
	Actor &ac = _table[i];
	Anim *a = ac.handle;
	bool end = frame == kActorFrameEnd;

	switch (ac.callback) {
	case kCbSwing: {
		if (end)
			return kActorRewind;
		if (frame == 0 && a && _swingFrame < a->frames.size()) {
			a->curFrame = _swingFrame;
			a->nextTime += a->frames[_swingFrame].ticks;
		}
		if (frame < 2) {
			const uint16 *hits = i == kActorBatEasy ? kHitsEasy : kHitsHard;
			Actor &pea = _table[hits[0]];
			if (pea.flags & kActorPlaying) {
				uint16 f = pea.lastFrame;
				uint16 next = f + 1 < kHitTableSize ? hits[f + 1] : 0xFFFF;
				if (next != 0xFFFF) {
					debugC(1, kDebugScript, "batting: hit on pea frame %d -> actor %d", f, next);
					_actors.stop(hits[0]);
					_actors.play(next);
				}
			}
		}
		return 0;
	}

	case kCbPitch:
		if (!end)
			return 0;
		if (!(ac.flags & kActorInCallback)) {
			// Missed it
			int r = _pitchesLeft == 0 ? kActorRemove : kActorReplay;
			nextPitch();
			return r;
		}
		return kActorRemove;

	case kCbHit:
		if (ac.flags & kActorInCallback)
			return kActorRemove;
		if (!end)
			return 0;
		if (ac.data == 5)
			_actors.stop(i);
		scoreHit(ac.data);
		return kActorRemove;

	case kCbPitcher:
		return end ? kActorRewind : 0;

	case kCbPod:
		if (!end)
			return 0;
		// Stay on the last frame, out of the player's hands
		if (a && !a->frames.empty())
			a->curFrame = a->frames.size() - 1;
		ac.handle = nullptr;
		return kActorRemove;

	case kCbPoints: {
		if (!end)
			return 0;
		if (_advance == 0) {
			nextPitch();
			return kActorRewind;
		}
		uint16 max = maxScore();
		uint16 total = _score + _advance;
		uint16 card;
		if (total > max) {
			total = max;
			card = _easy ? kActorExtraCardEasy : kActorExtraCardHard;
		} else {
			card = firstCard() + total - 1;
		}
		uint16 before = total > _score ? total - _score - 1 : 0;
		_table[kActorCount].data = ((uint32)before << 16) | card;
		_actors.play(kActorCount);
		_score = total;
		if (total == max)
			_pitchesLeft = 0;
		return kActorRewind;
	}

	case kCbCount:
		if (end) {
			uint16 card = ac.data & 0xFFFF;
			_table[card].data = ac.data >> 16;
			_actors.play(card);
			return kActorRemove;
		}
		if (frame == 0 && _score == 0) {
			// The first cards go up without a word
			if (a)
				a->playing = false;
			ac.data = ((ac.data >> 16 | 0x8000) << 16) | (ac.data & 0xFFFF);
		}
		return 0;

	case kCbCard:
		if (end) {
			addBoardMarks();
			nextPitch();
			return kActorRewind;
		}
		if (frame == 0) {
			// Light the cards passed on the way
			uint16 n = ac.data & 0x7FFF;
			if (n) {
				uint16 res = ac.anim - n;
				if (i == kActorExtraCardEasy || i == kActorExtraCardHard)
					res--;
				for (uint k = 0; k < n; k++)
					_vm->stageAdd(res + k);
			}
			if ((ac.data & 0x8000) && a)
				a->playing = false;
		}
		return 0;

	case kCbHomeRun: {
		uint16 first = _table[_easy ? kActorCardsEasy : kActorCardsHard].anim;
		if (end) {
			addBoardMarks();
			for (uint k = 0; k < _score; k++)
				_vm->stageAdd(first + k);
			_actors.play(ac.data & 0xFFFF);
			return kActorRemove;
		}
		if (frame == 0) {
			uint16 parts = ac.data >> 16;
			for (uint k = 1; k <= parts; k++)
				op(0x3C, ac.anim + k);
			for (uint k = 0; k < _score; k++)
				_vm->stageAdd(first + k);
			restartTimer(i);
			op(0x3D, 0);
		}
		return 0;
	}

	case kCbStars:
		if (end) {
			_vm->stageAdd(kResStarsA);
			_vm->stageAdd(kResStarsB);
			endRound(true);
			return kActorRewind;
		}
		if (frame == 0) {
			op(0x3C, ac.data);
			restartTimer(i);
			op(0x3D, 0);
		}
		return 0;

	case kCbIntro:
		if (!end)
			return 0;
		_score = 0;
		_pitchesLeft = kPitches;
		nextPitch();
		return kActorRemove;

	default:
		return 0;
	}
}

// ---------------------------------------------------------------------------
// Helpers

// FUN_10020f74
void BattingGame::addBoardMarks() {
	uint16 first = _easy ? 1 : 0x21;
	for (uint k = 0; k < 4; k++)
		_vm->stageAdd(first + k);
}

// FUN_10021104
void BattingGame::nextPitch() {
	debugC(1, kDebugScript, "batting: next pitch, %d left, score %d", _pitchesLeft, _score);
	if (_pitchesLeft == 0) {
		if (_score == maxScore())
			_actors.play(kActorStars);
		else
			endRound(false);
		return;
	}
	if (_pitchesLeft < 2)
		_vm->stageRemove(_table[kActorLastPod].anim);
	else
		_actors.play(kActorFirstPod + kPitches - _pitchesLeft);
	_actors.play(kActorPitcher);
	_actors.play(_easy ? kActorPeaEasy : kActorPeaHard);
	_pitchesLeft--;
}

// FUN_10021234: how far a hit goes, by where it landed
void BattingGame::scoreHit(uint16 where) {
	static const struct {
		uint8 steps;
		uint8 actor;
	} kEasy[6] = {
		{ 0, 0x1A }, { 1, 0x1B }, { 1, 0x1C }, { 3, 0x1D }, { 2, 0x1E }, { 3, kActorHomeRunEasy }
	}, kHard[6] = {
		{ 0, 0x1F }, { 2, 0x20 }, { 2, 0x21 }, { 4, 0x22 }, { 3, 0x23 }, { 4, kActorHomeRunHard }
	};
	if (where >= 6) {
		nextPitch();
		return;
	}
	const auto &e = (_easy ? kEasy : kHard)[where];
	_advance = e.steps;
	_actors.play(e.actor);
}

// FUN_100213c4
void BattingGame::startRound() {
	_actors.play(kActorFirstPod, true);
	hideCursor();
	_waiting = false;
	_actors.play(kActorIntro);
}

// FUN_10021420
void BattingGame::endRound(bool won) {
	debugC(1, kDebugScript, "batting: round over, %s", won ? "won" : "lost");
	if (won && _vm->getVar(kVarBattingWins) < kMaxWins)
		_vm->setVar(kVarBattingWins, _vm->getVar(kVarBattingWins) + 1);
	_vm->stageAdd(kResExit);
	_vm->setCursor(1);
	showCursor();
	_waiting = true;
}

// FUN_1002151c
int BattingGame::classify(const Common::Point &p) {
	Anim *hit = _vm->animAt(p);
	if (hit && hit->index == kResExit)
		return kClickExit;
	if (inside(kLeftPerson, p))
		return kClickLeft;
	if (inside(kRightPerson, p))
		return kClickRight;
	return kClickPlayAgain;
}

} // End of namespace PotatoHead
