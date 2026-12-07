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

#include "potatohead/boardgame.h"
#include "potatohead/potatohead.h"

namespace PotatoHead {

enum {
	kCbStand = 1,   // FUN_100101d0: stand still where he is
	kCbHop,         // FUN_1001025c
	kCbTurn,        // FUN_1001031c: turn around, then hop or bump
	kCbCreature,    // FUN_1000fb74
	kCbBump,        // FUN_10010450
	kCbFinale,      // FUN_1000fd10
	kCbIntro,       // FUN_1000fddc
	kCbIdle,        // FUN_1000ffd0
	kCbVictory,     // FUN_100100cc

	kNoGroup = 0xFF,
	kResBackground = 0,
	kResBoard = 1,
	kCellSpecial = 0x19,
	kGoalCell = 0x0800,
	kActorTurnRight = 8,
	kActorTurnLeft = 9,
	kActorFirstCreature = 10,
	kActorFinale = 0x16,
	kActorIntroA = 0x1A,
	kActorIntroB = 0x1D,
	kActorIdleLeft = 0x1F,
	kActorIdleRight = 0x22,
	kActorTalkRight = 0x24,
	kActorTalkLeft = 0x25,
	kActorVictory = 0x26,
	kIdleDelay = 1500,
	kTopEdge = 0x1C
};

// Actor table at 0x10028728 with the data pointers set up by FUN_10010a4c
static const struct {
	uint16 anim;
	uint8 callback;
	uint8 group;     // index into kGroups, or kNoGroup
	uint16 data;
} kActorDefs[BoardGame::kNumActors] = {
	{ 0x64, kCbStand, kNoGroup, 0x66 }, { 0x6B, kCbStand, kNoGroup, 0x6D },
	{ 0x64, kCbHop, kNoGroup, 0 }, { 0x66, kCbHop, kNoGroup, 0 },
	{ 0x68, kCbHop, kNoGroup, 0 }, { 0x6F, kCbHop, kNoGroup, 0 },
	{ 0x6D, kCbHop, kNoGroup, 0 }, { 0x6B, kCbHop, kNoGroup, 0 },
	{ 0x67, kCbTurn, kNoGroup, 0 }, { 0x6E, kCbTurn, kNoGroup, 0 },
	{ 0x7E, kCbCreature, 0, 0 }, { 0x80, kCbCreature, 1, 0 },
	{ 0x84, kCbCreature, 2, 0 }, { 0x86, kCbCreature, 3, 0 },
	{ 0x88, kCbCreature, 4, 0 }, { 0x8A, kCbCreature, 5, 0 },
	{ 0x65, kCbBump, kNoGroup, 0 }, { 0x6A, kCbBump, kNoGroup, 0 },
	{ 0x69, kCbBump, kNoGroup, 0 }, { 0x70, kCbBump, kNoGroup, 0 },
	{ 0x71, kCbBump, kNoGroup, 0 }, { 0x6C, kCbBump, kNoGroup, 0 },
	{ 0x72, kCbFinale, 6, 0 }, { 0x75, kCbFinale, 7, 0 },
	{ 0x78, kCbFinale, 8, 0 }, { 0x7B, kCbFinale, 9, 0 },
	{ 0x02, kCbIntro, 10, 0 }, { 0x09, kCbIntro, 10, 0 },
	{ 0x10, kCbIntro, 10, 0 }, { 0x17, kCbIntro, 10, 0 },
	{ 0x1E, kCbIntro, 10, 0 },
	{ 0x25, kCbIdle, 11, 0 }, { 0x2C, kCbIdle, 12, 0 },
	{ 0x56, kCbIdle, 13, 0 }, { 0x33, kCbIdle, 14, 0 },
	{ 0x5D, kCbIdle, 15, 0 }, { 0x3A, kCbIdle, 16, 0 },
	{ 0x41, kCbIdle, 17, 0 },
	{ 0x48, kCbVictory, 10, 0 }, { 0x4F, kCbVictory, 10, 0 }
};

// Groups at 0x10028650..0x10028727: { count, value }
static const uint16 kGroups[BoardGame::kNumGroups][2] = {
	{ 1, 0 }, { 3, 1 }, { 1, 2 }, { 1, 3 }, { 1, 4 }, { 1, 5 },
	{ 2, 0 }, { 2, 0 }, { 2, 0 }, { 2, 0 },
	{ 6, 0 }, { 6, 0 }, { 6, 0 }, { 6, 0 }, { 6, 0 }, { 6, 0 }, { 6, 0 }, { 6, 0 }
};

// 0x10028a48: each stone (= frame of the board anim) as row << 8 | column
static const uint16 kCells[BoardGame::kNumCells] = {
	0x0006, 0x0206, 0x0406, 0x0305, 0x0204, 0x0103, 0x0303, 0x0503, 0x0606,
	0x0705, 0x0604, 0x0804, 0x0903, 0x0A04, 0x0C04, 0x0D03, 0x0A02, 0x0802,
	0x0602, 0x0501, 0x0301, 0x0600, 0x0800, 0x0A00, 0x0B01, 0x0000, 0x0706
};

// 0x10028a7e: the creature actor sitting on each stone
static const uint16 kCellActor[BoardGame::kNumCells] = {
	0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 12, 0xFFFF, 0xFFFF, 0xFFFF,
	0xFFFF, 13, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 10, 0xFFFF, 15,
	0xFFFF, 0xFFFF, 14, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 11
};

// Actors to play for a step, indexed by (drow + 1) * 3 + (dcol + 1), one
// table per way he faces: hops 0x10028ab4 / 0x10028ac6, bumps 0x10028ada / 0x10028aec
static const uint16 kHopFacing1[9] = { 0xFFFF, 0xFFFF, 0xFFFF, 2, 0xFFFF, 4, 2, 3, 4 };
static const uint16 kHopFacing0[9] = { 7, 6, 5, 7, 0xFFFF, 5, 0xFFFF, 0xFFFF, 0xFFFF };
static const uint16 kBumpFacing1[9] = { 0xFFFF, 0xFFFF, 0xFFFF, 0x10, 0xFFFF, 0x12, 0x10, 0x11, 0x12 };
static const uint16 kBumpFacing0[9] = { 0x15, 0x14, 0x15, 0x15, 0xFFFF, 0x13, 0xFFFF, 0xFFFF, 0xFFFF };

BoardGame::BoardGame(PotatoHeadEngine *vm) : Module(vm), _actors(vm, this) {
	for (uint i = 0; i < kNumGroups; i++) {
		_groups[i].count = kGroups[i][0];
		_groups[i].value = kGroups[i][1];
		_groups[i].first = 0;
		_groups[i].x = _groups[i].y = 0;
	}
	for (uint i = 0; i < kNumActors; i++) {
		Actor &a = _table[i];
		a.flags = 0;
		a.anim = kActorDefs[i].anim;
		a.trigger = 0;
		a.lastFrame = 0;
		a.callback = kActorDefs[i].callback;
		a.data = kActorDefs[i].group != kNoGroup ? kActorDefs[i].group : kActorDefs[i].data;
		a.handle = nullptr;
	}
}

ActorGroup &BoardGame::group(uint actor) {
	return _groups[_table[actor].data % kNumGroups];
}

Anim *BoardGame::handle(uint actor) {
	return _table[actor].handle;
}

void BoardGame::hideCursor() {
	_vm->_cursorHide++;
	_vm->updateCursorVisibility();
}

void BoardGame::showCursor() {
	if (_vm->_cursorHide > 0)
		_vm->_cursorHide--;
	_vm->updateCursorVisibility();
}

static Common::Point lastFramePos(const Anim *a) {
	const Common::Rect &r = a->frames.back().rect;
	return Common::Point(r.left, r.top);
}

// ---------------------------------------------------------------------------
// Module hooks

// FUN_1000eec4
void BoardGame::init(uint8 param) {
	_actors.setTable(_table, kNumActors);
	_vm->stageAdd(kResBackground);
	_creaturesBusy = 0;
	for (uint i = 0; i < kNumCreatures; i++)
		_actors.play(kActorFirstCreature + i);

	uint intro;
	uint16 hops;
	if (_vm->_rnd.getRandomNumber(1) == 0) {
		intro = kActorIntroB;
		hops = 2;
	} else {
		intro = kActorIntroA;
		hops = 3;
	}

	// Show him while the screen fades in
	uint16 first = _table[intro].anim;
	uint16 count = group(intro).count + 1;
	for (uint k = 0; k < count; k++)
		_vm->stageAdd(first + k);

	if (Anim *bg = _vm->findStaged(kResBackground)) {
		if (bg->soundSize)
			_vm->playAnimSound(bg, true);
	}

	Op fadeIn;
	fadeIn.opcode = 0x2B;
	_vm->executeOp(fadeIn);
	hideCursor();

	_facing = true;
	_firstIntro = true;
	_won = false;
	_busyAnim = true;
	_row = 0;
	_col = 6;
	prepareBoard(nullptr);

	// ... then hand him over to the intro actor, freshly loaded
	for (uint k = 0; k < count; k++) {
		_vm->stageRemove(first + k);
		if (Anim *a = _vm->_sceneFile.getAnim(first + k))
			a->unload();
	}
	setLeft(intro, hops);
}

// FUN_1000f27c
void BoardGame::leave() {
	// The original stops the running actors here, but walks the table with
	// the wrong index; their end callbacks would only start new anims anyway.
	_actors.clearTable();
	if (_vm->shouldQuit())
		return;
	if (_busyAnim)
		showCursor();
	Op fadeOut;
	fadeOut.opcode = 0x2C;
	_vm->executeOp(fadeOut);
	_vm->stopAllSounds();
	_vm->_nextScene = _exitScene;
}

// FUN_1000f414
void BoardGame::tick() {
	bool wasBusy = _busyAnim;
	_actors.tick();
	if (_busyAnim)
		return;

	bool waiting = _vm->getTicks() < _idleTime;
	if (wasBusy && waiting)
		showCursor();
	if (!waiting) {
		uint base, n;
		if (!_facing) {
			base = kActorIdleRight;
			n = 2;
		} else {
			base = kActorIdleLeft;
			n = 3;
		}
		uint r = _vm->_rnd.getRandomNumber(n - 1);
		if (!wasBusy)
			hideCursor();
		_busyAnim = true;
		_actors.play(base + r);
	}
}

// FUN_1000f5ac
void BoardGame::click(const Common::Point &p) {
	if (_busyAnim)
		return;
	uint16 cell = cellAt(p);
	debugC(1, kDebugScript, "board: click (%d,%d) -> stone %d, standing on %d,%d", p.x, p.y, cell, _row, _col);
	if (cell == 0xFFFF) {
		if (p.y < kTopEdge) {
			_exitScene = 4;
			_vm->_pendingModule = 0;
		}
		return;
	}

	if (cell == kCellSpecial) {
		_busyAnim = true;
		hideCursor();
		highlight(cell);
		_actors.play(_facing ? kActorTalkRight : kActorTalkLeft);
		return;
	}

	uint16 target = kCells[cell];
	int drow = (target >> 8) - _row;
	int dcol = (target & 0xFF) - _col;
	if (drow == 0 && dcol == 0)
		return;
	int srow = drow < 0 ? -1 : (drow > 0 ? 1 : 0);
	int scol = dcol < 0 ? -1 : (dcol > 0 ? 1 : 0);
	int arow = ABS(drow), acol = ABS(dcol);

	highlight(cell);
	uint16 creature = kCellActor[cell];
	bool canHop = false, farCreature = false;
	if (arow < 3 && acol < 2 && arow + acol < 3)
		canHop = creature == 0xFFFF;
	else
		farCreature = creature != 0xFFFF;

	uint idx = (srow + 1) * 3 + (scol + 1);
	uint16 next = (_facing ? kHopFacing1 : kHopFacing0)[idx];
	bool sameWay = next != 0xFFFF;
	if (canHop) {
		if (!sameWay)
			next = (_facing ? kHopFacing0 : kHopFacing1)[idx];
	} else if (farCreature) {
		next = 0xFFFF;
	} else if (sameWay) {
		next = (_facing ? kBumpFacing1 : kBumpFacing0)[idx];
	} else {
		next = (_facing ? kBumpFacing0 : kBumpFacing1)[idx];
	}

	if (canHop) {
		_row = target >> 8;
		_col = target & 0xFF;
		if (target == kGoalCell) {
			_won = true;
			_exitScene = 0x1B;
		}
	}

	debugC(1, kDebugScript, "board: hop %d creature %d sameWay %d -> actor %d", canHop, creature, sameWay, next);
	if (next != 0xFFFF) {
		_busyAnim = true;
		hideCursor();
		if (sameWay) {
			_actors.play(next);
		} else {
			// Turn around first; the turn plays the step and the creature after
			uint turn = _facing ? kActorTurnRight : kActorTurnLeft;
			if (creature != 0xFFFF)
				group(creature).value &= 0x7FFFFFFF;
			_table[turn].data = ((uint32)creature << 16) | next;
			_actors.play(turn);
			creature = 0xFFFF;
		}
	}

	if (creature != 0xFFFF) {
		// A creature clicked from afar clears the highlight when it's done
		if (next == 0xFFFF)
			group(creature).value |= 0x80000000;
		else
			group(creature).value &= 0x7FFFFFFF;
		_actors.play(creature);
	}
}

// FUN_1000faac
void BoardGame::mouseMove(const Common::Point &p) {
	uint16 cell = cellAt(p);
	uint16 cursor = 0;
	if (cell == 0xFFFF) {
		if (p.y < kTopEdge)
			cursor = 2;
	} else {
		cursor = 1;
		if (cell != kCellSpecial && kCells[cell] == ((_row << 8) | _col))
			cursor = 0;
	}
	_vm->setCursor(cursor);
}

// Debug: "ready" waits until he can be clicked again, "stone <n>" clicks
// a visible spot of stone n
bool BoardGame::testCommand(const Common::String &cmd, int a, int b) {
	if (cmd == "ready") {
		if (_busyAnim)
			_vm->_testPos--;
		return true;
	}
	if (cmd == "stone") {
		if (!_board || a < 0 || a >= (int)_board->frames.size())
			return true;
		const Common::Rect &r = _board->frames[a].rect;
		for (int y = r.top + 2; y < r.bottom; y += 3) {
			for (int x = r.left + 2; x < r.right; x += 3) {
				Common::Point p(x, y);
				if (cellAt(p) == a) {
					_vm->_mouse = p;
					mouseMove(p);
					click(p);
					return true;
				}
			}
		}
		warning("board: stone %d can't be clicked", a);
		return true;
	}
	return false;
}

// ---------------------------------------------------------------------------
// Actor callbacks

int BoardGame::actorEvent(uint16 frame, uint i) {
	Actor &ac = _table[i];
	Anim *a = handle(i);
	bool end = frame == kActorFrameEnd;
	if (!end && frame != 0)
		return 0;

	switch (ac.callback) {
	case kCbStand:
		if (end)
			return kActorRewind;
		if (a) {
			ActorPlayer::moveAnim(a, _pos, false);
			a->playing = false;
		}
		return 0;

	case kCbHop:
		if (end) {
			if (a)
				_pos = lastFramePos(a);
			startTurn();
			return kActorRemove;
		}
		ActorPlayer::moveAnim(a, _pos, false);
		return 0;

	case kCbTurn:
		if (end) {
			if (a)
				_pos = lastFramePos(a);
			uint16 step = ac.data & 0xFFFF, creature = ac.data >> 16;
			if (step != 0xFFFF)
				_actors.play(step);
			if (creature != 0xFFFF)
				_actors.play(creature);
			_facing = !_facing;
			return kActorRemove;
		}
		ActorPlayer::moveAnim(a, _pos, false);
		return 0;

	case kCbCreature: {
		ActorGroup &g = group(i);
		uint32 bit = 1 << (g.value & 0x3F);
		if (end) {
			_actors.release(g, false, false);
			if (g.value & 0x80000000)
				highlight(0xFFFF);
			_creaturesBusy &= ~bit;
			return kActorRewind;
		}
		if (!(_creaturesBusy & bit))
			_creaturesBusy |= bit;
		else
			_actors.release(g, false, false);
		if (a) {
			if (!(ac.flags & kActorJustLoaded)) {
				_actors.follow(a, g);
			} else {
				// First time: sit still, and remember where to click it
				a->playing = false;
				_actors.attach(a, g, &_creatureBox[(g.value & 0x3F) % kNumCreatures]);
			}
		}
		return 0;
	}

	case kCbBump:
		if (end) {
			startTurn();
			return kActorRemove;
		}
		ActorPlayer::moveAnim(a, _pos, false);
		return 0;

	case kCbFinale: {
		ActorGroup &g = group(i);
		if (end) {
			_actors.release(g, true, true);
			_vm->_pendingModule = 0;
			return kActorRemove;
		}
		if (a) {
			if (ac.flags & kActorJustLoaded)
				_actors.attach(a, g, nullptr);
			_actors.follow(a, g);
		}
		return 0;
	}

	case kCbIntro: {
		ActorGroup &g = group(i);
		if (!end) {
			if (a) {
				_actors.attach(a, g, nullptr);
				_actors.follow(a, g);
			}
			return 0;
		}
		g.value--;
		if (g.value == 0 && _firstIntro) {
			if (a)
				_pos = lastFramePos(a);
			_firstIntro = false;
			_idleTime = _vm->getTicks() + kIdleDelay;
		}
		_actors.release(g, true, true);
		if (g.value != 0) {
			_actors.play(i + 1);
			return kActorRemove;
		}
		startTurn();
		// Blink the first stone to show where to go
		uint16 t = 0;
		prepareBoard(&t);
		t <<= 1;
		for (int n = 7; n >= 0 && !_vm->shouldQuit(); n--) {
			highlight((n & 1) ? 1 : 0xFFFF);
			uint32 until = _vm->getTicks() + t;
			while (_vm->getTicks() < until && !_vm->shouldQuit())
				_actors.idle();
		}
		return kActorRemove;
	}

	case kCbIdle: {
		ActorGroup &g = group(i);
		if (end) {
			_actors.release(g, true, true);
			startTurn();
			_idleTime = _vm->getTicks() + kIdleDelay;
			return kActorRemove;
		}
		if (a) {
			if (ac.flags & kActorJustLoaded)
				_actors.attach(a, g, nullptr);
			ActorPlayer::moveAnim(a, _pos, false);
			_actors.follow(a, g);
		}
		return 0;
	}

	case kCbVictory: {
		ActorGroup &g = group(i);
		if (end) {
			uint r = _vm->_rnd.getRandomNumber(3);
			_actors.release(g, true, true);
			_actors.play(kActorFinale + r);
			return kActorRemove;
		}
		if (a) {
			if (ac.flags & kActorJustLoaded)
				_actors.attach(a, g, nullptr);
			ActorPlayer::moveAnim(a, _pos, false);
			_actors.follow(a, g);
		}
		return 0;
	}

	default:
		return 0;
	}
}

// ---------------------------------------------------------------------------
// Helpers

// FUN_100104cc: stand and wait for a click, or celebrate after the goal
void BoardGame::startTurn() {
	uint e = _facing ? 0 : 1;
	highlight(0xFFFF);
	if (!_won) {
		Actor &ac = _table[e];
		if (_vm->findStaged(ac.anim)) {
			// Alternate between two anims, so the one on stage gets reloaded
			uint16 other = ac.data;
			ac.data = ac.anim;
			ac.anim = other;
		}
		_playerAnim = ac.anim;
		_actors.play(e);
		_busyAnim = false;
		return;
	}
	uint16 v = _vm->_rnd.getRandomNumber(1) == 0 ? kActorVictory + 1 : kActorVictory;
	if (!_facing) {
		_table[kActorTurnLeft].data = 0xFFFF0000 | v;
		_actors.play(kActorTurnLeft);
	} else {
		_actors.play(v);
	}
}

// FUN_10010640
void BoardGame::prepareBoard(uint16 *flashTicks) {
	bool added = false;
	if (!_vm->findStaged(kResBoard)) {
		_vm->stageAdd(kResBoard);
		_board = _vm->findStaged(kResBoard);
		added = true;
	}
	if (!_board)
		return;
	if (flashTicks && _board->frames.size() > 1)
		*flashTicks = _board->frames[1].ticks;
	if (added)
		highlight(0xFFFF);
}

// FUN_10010750
void BoardGame::highlight(uint16 cell) {
	if (!_board || !_board->loaded)
		return;
	if (!_vm->findStaged(_board->index)) {
		if (cell == 0xFFFF)
			return;
		_vm->stageInsert(_board);
	} else if (cell == 0xFFFF) {
		_vm->stageRemove(_board->index);
		return;
	}
	if (cell < _board->frames.size())
		_board->curFrame = cell;
}

// FUN_100108c4: the stone under p (or the stone a creature sits on)
uint16 BoardGame::cellAt(const Common::Point &p) {
	Anim *hit = _vm->animAt(p);
	if ((hit && hit->index == _playerAnim) || !_board)
		return 0xFFFF;

	uint n = MIN<uint>(_board->frames.size(), kNumCells);
	for (int i = n - 1; i >= 0; i--)
		if (_board->frames[i].rect.contains(p))
			return i;
	for (int i = n - 1; i >= 0; i--) {
		uint16 actor = kCellActor[i];
		if (actor != 0xFFFF && _creatureBox[(group(actor).value & 0x3F) % kNumCreatures].contains(p))
			return i;
	}
	return 0xFFFF;
}

// FUN_100105fc
void BoardGame::setLeft(uint actor, uint16 hops) {
	group(actor).value = hops;
	_actors.play(actor);
}

} // End of namespace PotatoHead
