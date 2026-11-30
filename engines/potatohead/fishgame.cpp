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
#include "graphics/cursorman.h"

#include "potatohead/fishgame.h"
#include "potatohead/potatohead.h"

namespace PotatoHead {

// Data tables from the PPC data section (0x1002a0da..0x1002a1f0)
static const uint16 kFishRes[6] = { 1, 3, 5, 7, 9, 11 };      // layers A, A+1
static const uint16 kIconRes[6] = { 13, 14, 15, 16, 17, 18 }; // fish resting in bowl
static const uint16 kBowlRes[6] = { 0x13, 0x14, 0x15, 0x16, 0x17, 0x18 };
static const uint16 kBowlAnimRes[6] = { 65, 67, 69, 71, 73, 75 }; // fish swimming in bowl

// First / last merged frame per fish type and state (0 right, 1 turn, 2 left, 3 turn)
static const uint16 kStartFrame[6][7] = {
	{ 0, 31, 34, 65, 0, 0, 0 }, { 0, 31, 32, 63, 0, 0, 0 }, { 0, 31, 35, 64, 0, 0, 0 },
	{ 0, 28, 33, 60, 0, 0, 0 }, { 0, 28, 32, 60, 0, 0, 0 }, { 0, 40, 43, 82, 0, 0, 0 }
};
static const uint16 kEndFrame[6][7] = {
	{ 30, 33, 64, 66, 0, 0, 0 }, { 30, 31, 62, 63, 0, 0, 0 }, { 30, 34, 63, 68, 0, 0, 0 },
	{ 27, 31, 59, 63, 0, 0, 0 }, { 27, 31, 59, 63, 0, 0, 0 }, { 39, 41, 81, 82, 0, 0, 0 }
};

enum {
	kResBackground = 0x00,
	kResMusic = 0x51,
	kResNet = 0x1A,
	kResEffectCage = 0x19,
	kResEffectSplash = 0x3F,
	kResEffectBowl = 0x40,
	kResExitButton = 0x53,
	kSndMiss = 0x4D,
	kSndSelect = 0x4E,
	kSndMatch = 0x4F,
	kSndWrong = 0x50,
	kSndBowl = 0x52,
	kLeftLimit = 0x1E,
	kRightLimit = 0x262,
	kIdleTimeout = 0x2A30,       // 3 minutes without a match
	kVarFishWins = 0x63
};

FishGame::FishGame(PotatoHeadEngine *vm) : Module(vm) {
	for (uint i = 0; i < kNumTypes; i++) {
		_bowlAnim[i] = nullptr;
		_typeValid[i] = false;
	}
}

FishGame::~FishGame() {
}

uint32 FishGame::now() const {
	return _vm->getTicks();
}

bool FishGame::modeIs(uint8 m) const {
	return _vm->_mode == m;
}

template<typename Pred>
void FishGame::waitWhile(Pred p) {
	while (!_vm->shouldQuit() && p()) {
		_vm->pollEvents(false);
		step(false);
		_vm->render();
		_vm->_system->delayMillis(10);
	}
}

// ---------------------------------------------------------------------------
// Module hooks

// FUN_10016cd0
void FishGame::init(uint8 param) {
	_state = kStateSetup;
	_vm->stopAllSounds();
	setup();
}

// FUN_10016d30 + FUN_10017914
void FishGame::leave() {
	CursorMan.showMouse(true);
	if (_vm->shouldQuit())
		return;
	addAnim(kResBackground, false);
	_vm->_cursorId = 0xFFFF;
	_vm->setCursor(5);
	Op fadeOut;
	fadeOut.opcode = 0x2C;
	_vm->executeOp(fadeOut);
	_vm->_nextScene = 15;
}

// FUN_10016eb4
void FishGame::tick() {
	if (!_ready)
		return;

	if (!_started) {
		uint32 t = now();
		for (uint i = 0; i < kNumFish; i++)
			_fish[i].nextTime = t + _speed;
		_started = true;
		setNetVisible(true);
		_startTime = now();
	} else {
		step(true);
	}

	if (!_matchedOnce && now() - _startTime > kIdleTimeout) {
		setNetVisible(false);
		_vm->_cursorId = 0xFFFF;
		_vm->setCursor(1);
		CursorMan.showMouse(true);
		_state = kStateExit;
	}

	if (_state == kStatePlaying && _remaining == 0) {
		_startTime = now() - _startTime;
		win();
	} else if (_state == kStateExit) {
		_vm->_pendingModule = 0;
	} else if (_state == kStateReplay) {
		removeAnim(kResExitButton);
		for (int t = kNumTypes - 1; t >= 0; t--)
			stopBowl(t);
		setup();
	}
}

// FUN_100170c4 -> FUN_100180b4
void FishGame::click(const Common::Point &p) {
	if (!_ready)
		return;
	if (_state == kStatePlaying) {
		handlePlayClick(p);
		return;
	}
	int b = bowlAt(p);
	if (b >= 0) {
		playBowl(b);
		return;
	}
	// FUN_100185ac: the exit button leaves, anything else plays again
	Anim *a = _vm->animAt(p);
	uint16 idx = a ? a->index : 0;
	if (idx == kResExitButton)
		_state = kStateExit;
	else if (idx == 0)
		_state = kStateReplay;
}

// FUN_1001821c
void FishGame::mouseMove(const Common::Point &p) {
	if (_state == kStatePlaying)
		return;
	Anim *a = _vm->animAt(p);
	uint16 idx = a ? a->index : 0;
	bool hot = bowlAt(p) >= 0 || idx == kResExitButton || idx == 0;
	_vm->setCursor(hot ? 1 : 0);
}

void FishGame::drawBackground(Graphics::Surface &dst) {
	if (_background)
		dst.copyRectToSurface(*_background, 0, 0, Common::Rect(MIN<int>(_background->w, dst.w), MIN<int>(_background->h, dst.h)));
}

// FUN_1001995c (fish in two passes, then the effects)
void FishGame::drawOverlay(Graphics::Surface &dst) {
	if (!_ready)
		return;
	for (int pass = 1; pass <= 2; pass++) {
		for (uint i = 0; i < kNumFish; i++) {
			const Fish &f = _fish[i];
			bool draw = (pass == 1) ? f.state < kNetted : (f.state == kNetted || f.state == kMatched);
			if (!draw || f.frame >= _frames[f.type].size())
				continue;
			const FishFrame &fr = _frames[f.type][f.frame];
			int y = f.y + fr.yAdjust;
			if (fr.wA && fr.celA)
				blitTransparent(dst, *fr.celA, f.x, y, kTransparentColor);
			if (fr.wB && fr.celB)
				blitTransparent(dst, *fr.celB, f.x + fr.dxB, y + fr.dyB, kTransparentColor);
		}
	}
	for (uint s = 0; s < kNumEffects; s++) {
		const Effect &e = _effects[s];
		if (!e.active || !e.table || e.frame >= e.table->frames.size())
			continue;
		const EffectFrame &ef = e.table->frames[e.frame];
		if (ef.cel)
			blitTransparent(dst, *ef.cel, e.rect.left, e.rect.top, kTransparentColor);
	}
}

// Debug: "clickfish <n>" clicks with the net centred on fish n,
// "fishstate" logs every fish.
bool FishGame::testCommand(const Common::String &cmd, int a, int b) {
	if (cmd == "clickfish" && a >= 0 && a < kNumFish) {
		const Fish &f = _fish[a];
		Common::Point p((f.bounds.left + f.bounds.right) / 2, (f.bounds.top + f.bounds.bottom) / 2);
		_vm->_mouse = p;
		click(p);
		return true;
	}
	if (cmd == "netfish" && a >= 0 && a < kNumFish && _state == kStatePlaying) {
		netFish(a);
		return true;
	}
	if (cmd == "fishstate") {
		for (uint i = 0; i < kNumFish; i++)
			debug(1, "fish %2d type %d state %d pos (%d,%d) frame %d", i, _fish[i].type, _fish[i].state,
			      _fish[i].x, _fish[i].y, _fish[i].frame);
		debug(1, "remaining %d speed %d selected %d state %d", _remaining, _speed, _selected, _state);
		return true;
	}
	return false;
}

// ---------------------------------------------------------------------------
// Setup

// FUN_100171bc
void FishGame::setup() {
	_ready = false;
	_started = false;
	_bowlAnimsPlaying = 0;
	setNetVisible(false);
	bool easy = modeIs(1);

	if (_state == kStateSetup) {
		Anim *bg = _vm->_sceneFile.getAnim(kResBackground);
		if (bg && !bg->frames.empty())
			_background = _vm->_sceneFile.getCel(bg, bg->frames[0].cel);
		_matchedOnce = false;
		_musicRes = easy ? kResBackground : kResMusic;

		for (uint i = 0; i < kNumTypes; i++) {
			addAnim(kBowlRes[i], false);
			Anim *b = _vm->_sceneFile.getAnim(kBowlRes[i]);
			_bowlRect[i] = (b && !b->frames.empty()) ? b->frames[0].rect : Common::Rect();
		}

		buildFishFrames();
		buildEffectTable(_effectTables[0], kResEffectCage, -14);
		buildEffectTable(_effectTables[1], kResEffectSplash, -14);
		buildEffectTable(_effectTables[2], kResEffectBowl, 0);
		for (uint s = 0; s < kNumEffects; s++) {
			_effects[s] = Effect();
			_effects[s].table = (s < 2) ? &_effectTables[1] : (s < 5) ? &_effectTables[0] : &_effectTables[2];
		}

		Anim *net = _vm->_sceneFile.getAnim(kResNet);
		if (net && !net->frames.empty()) {
			_netCel = _vm->_sceneFile.getCel(net, net->frames[0].cel);
			if (_netCel)
				_netHotspot = Common::Point(_netCel->w / 2, _netCel->h / 2);
		}
	}

	_selected = -1;
	_remaining = kNumFish;
	_speed = 15;
	_speedStep = 7;
	_effectPeriod = 7;

	// Place the fish: odd fish (pass 1) on rows 160/240, even fish on 320/400
	byte order[6] = { 0, 1, 2, 3, 4, 5 };
	auto shuffle = [&](byte *arr, uint n) {
		for (int i = n - 1; i >= 0; i--) {
			uint j = _vm->_rnd.getRandomNumber(n - 1);
			SWAP(arr[i], arr[j]);
		}
	};
	int16 y = 0xA0;
	for (int pass = 1; pass >= 0; pass--) {
		if (pass == 0) {
			shuffle(order, 3);
			shuffle(order + 3, 3);
		} else {
			shuffle(order, 6);
		}
		int16 x = 0x3C;
		int col = 3;
		for (uint k = 0; k < 6; k++) {
			Fish &f = _fish[order[k] * 2 + pass];
			f.state = kGone;
			f.x = x + _vm->_rnd.getRandomNumber(0x55);
			f.y = y;
			if (--col == 0) {
				x = 0x3C;
				y += 0x50;
				col = 3;
			} else {
				x += 0xAD;
			}
		}
	}

	// Easy mode: the first games start with some pairs already in their bowls
	uint32 removed = 0;
	if (easy) {
		// Persists across visits (a global in the original)
		_vm->_fishGamesPlayed++;
		int n = 3 - (int)_vm->_fishGamesPlayed;
		for (int t = kNumTypes - 1; t >= 0; t--) {
			if (!_typeValid[t]) {
				n--;
				removed |= 1 << t;
			}
		}
		if (n > 0 && n < 6) {
			byte perm[6] = { 0, 1, 2, 3, 4, 5 };
			for (int i = 5; i >= 0; i--) {
				uint j = _vm->_rnd.getRandomNumber(5);
				SWAP(perm[i], perm[j]);
			}
			int k = 6;
			while (n > 0 && k > 0) {
				uint32 bit = 1 << perm[--k];
				if (!(removed & bit)) {
					removed |= bit;
					n--;
				}
			}
		}
	}

	_ready = true;

	uint32 bits = 0;
	uint16 dir = kSwimRight;
	uint16 speedPx = 8;
	uint type = 0;
	for (uint i = 0; i < kNumFish; i++) {
		bool even = (i & 1) == 0;
		if (bits == 0)
			bits = 0xA52A52A5u >> _vm->_rnd.getRandomNumber(10);
		if (even || !easy)
			dir = (bits & 1) ? kSwimLeft : kSwimRight;
		if (_typeValid[type])
			bits >>= 1;
		if (even)
			speedPx = 8;

		Fish &f = _fish[i];
		if (!(removed & 1)) {
			f.type = type;
			f.speed = speedPx;
			f.interval = (_speed * type) / 6;
			f.nextTime = 0;
			f.bounds = Common::Rect();
			setState(i, dir);
		} else {
			f.type = type;
			f.state = kGone;
			if (!even) {
				_remaining -= 2;
				showIcon(type, true);
			}
		}
		if (!even) {
			if (_state == kStateReplay && !(removed & 1)) {
				showIcon(type, false);
				playSound(kSndBowl, true);
			}
			type++;
			removed >>= 1;
		}
	}

	for (uint t = 0; t < kNumTypes; t++)
		_bowlAnim[t] = nullptr;

	if (_state == kStateSetup) {
		playSound(_musicRes, false);
		Op fadeIn;
		fadeIn.opcode = 0x2B;
		_vm->executeOp(fadeIn);
	}
	_state = kStatePlaying;
}

// FUN_100187c0 / FUN_10018a04: merge the two layer animations of each fish
// type into one frame list, stepping both by their per-frame durations.
void FishGame::buildFishFrames() {
	for (uint t = 0; t < kNumTypes; t++) {
		_frames[t].clear();
		_typeValid[t] = false;
		Anim *a = _vm->_sceneFile.getAnim(kFishRes[t]);
		Anim *b = _vm->_sceneFile.getAnim(kFishRes[t] + 1);
		if (!a || !b || a->frames.empty() || b->frames.empty())
			continue;

		uint ia = 0, ib = 0;
		uint32 endA = 0, endB = 0, pos = 0;
		const Frame *fa = &a->frames[0], *fb = &b->frames[0];
		int prevH = -1;
		bool anyA = false;

		for (uint k = 0; k < a->frames.size(); k++) {
			if (endA <= pos && ia < a->frames.size()) {
				fa = &a->frames[ia++];
				endA += fa->weight;
			}
			if (endB <= pos && ib < b->frames.size()) {
				fb = &b->frames[ib++];
				endB += fb->weight;
			}

			FishFrame r;
			int hA = fa->rect.height(), hB = fb->rect.height();
			if (hA > 1) {
				r.celA = _vm->_sceneFile.getCel(a, fa->cel);
				r.wA = fa->rect.width();
				r.hA = hA;
				anyA = true;
			}
			if (hB > 1) {
				r.celB = _vm->_sceneFile.getCel(b, fb->cel);
				r.wB = fb->rect.width();
				r.hB = hB;
			}
			if (r.wA && r.wB) {
				r.dxB = fb->rect.left - fa->rect.left;
				r.dyB = fb->rect.top - fa->rect.top;
			}
			if (r.wA) {
				int16 adj = 0;
				int h = hA;
				if (r.wB) {
					int16 top = MIN(fa->rect.top, fb->rect.top);
					adj = (fb->rect.top < fa->rect.top) ? fa->rect.top - fb->rect.top : 0;
					h = MAX(fa->rect.bottom, fb->rect.bottom) - top;
				}
				int16 smooth = (prevH >= 0) ? (int16)((prevH - h) >> 1) : 0;
				r.yAdjust = smooth + adj;
				prevH = h;
			}
			_frames[t].push_back(r);
			pos = MIN(endA, endB);
		}
		_typeValid[t] = anyA;
		debugC(2, kDebugGraphics, "fish type %d: %d merged frames", t, _frames[t].size());
	}
}

// FUN_1001921c
void FishGame::buildEffectTable(EffectTable &tbl, uint16 res, int16 yOffset) {
	tbl.frames.clear();
	tbl.yOffset = yOffset;
	Anim *a = _vm->_sceneFile.getAnim(res);
	if (!a || a->frames.empty())
		return;
	int16 cx = (a->frames[0].rect.left + a->frames[0].rect.right) >> 1;
	int16 cy = (a->frames[0].rect.top + a->frames[0].rect.bottom) >> 1;
	for (const Frame &f : a->frames) {
		EffectFrame e;
		e.cel = _vm->_sceneFile.getCel(a, f.cel);
		e.w = f.rect.width();
		e.h = f.rect.height();
		e.dx = f.rect.left - cx;
		e.dy = f.rect.top - cy;
		tbl.frames.push_back(e);
	}
}

// ---------------------------------------------------------------------------
// Per-tick logic

// FUN_10017988
void FishGame::step(bool allowInput) {
	updateFish();
	_vm->animAdvance(now());
	if (_bowlAnimsPlaying) {
		for (int t = kNumTypes - 1; t >= 0 && _bowlAnimsPlaying; t--) {
			if (_bowlAnim[t] && !_bowlAnim[t]->playing)
				stopBowl(t);
		}
	}
}

// FUN_10017ad4
void FishGame::updateFish() {
	if (!_ready)
		return;
	bool easy = modeIs(1);
	for (uint p = 0; p < kNumFish; p += 2) {
		Fish &a = _fish[p], &b = _fish[p + 1];
		computeAction(a);
		computeAction(b);
		if (easy) {
			// Partners turn together
			if (a.action == 2 && b.state < kNetted)
				b.action = 2;
			else if (b.action == 2 && a.state < kNetted)
				a.action = 2;
		}
		applyAction(a);
		applyAction(b);
	}
	updateEffects();
}

// FUN_10017bdc
void FishGame::computeAction(Fish &f) {
	uint16 action = 0;
	if (f.state < kNetted && f.nextTime <= f.interval + now()) {
		action = 3;
		if (f.state == kSwimLeft || f.state == kSwimRight) {
			uint16 s = f.steps--;
			action = (s == 0) ? 2 : 1;
		}
	}
	f.action = action;
}

// FUN_10017c7c
void FishGame::applyAction(Fish &f) {
	int idx = &f - _fish;
	switch (f.action) {
	case 0:
		return;
	case 2:
		setState(idx, f.state == kSwimLeft ? kTurnToRight : kTurnToLeft);
		break;
	case 1:
		f.x += f.dx;
		advanceFrame(idx);
		break;
	default:
		advanceFrame(idx);
		break;
	}
	f.nextTime = f.interval + now() + _speed;
}

// FUN_10017dec
void FishGame::setState(int idx, uint16 s) {
	Fish &f = _fish[idx];
	if (f.state == kNetted) {
		stopEffect(2);
		if (s != kMatched)
			startEffect(0, idx);
	}
	f.state = s;
	f.nextState = -1;
	f.centerX = 0;

	auto setFrames = [&]() {
		f.startFrame = kStartFrame[f.type][s];
		f.endFrame = kEndFrame[f.type][s];
		setFrame(f, f.startFrame);
	};

	switch (s) {
	case kSwimRight:
		setFrames();
		f.dx = f.speed;
		f.steps = (f.bounds.right <= kRightLimit) ? (kRightLimit - f.bounds.right) / f.speed : 0;
		break;
	case kTurnToLeft:
		f.centerX = (f.bounds.left + f.bounds.right) >> 1;
		setFrames();
		f.nextState = kSwimLeft;
		break;
	case kSwimLeft:
		setFrames();
		f.dx = -(int16)f.speed;
		f.steps = (f.bounds.left < kLeftLimit) ? 0 : (f.bounds.left - kLeftLimit) / f.speed;
		break;
	case kTurnToRight:
		f.centerX = (f.bounds.left + f.bounds.right) >> 1;
		setFrames();
		f.nextState = kSwimRight;
		break;
	case kNetted:
		startEffect(2, idx);
		break;
	case kMatched:
		if ((idx & 1) == 0) {
			startEffect(4, idx);
			startEffect(6, idx);
		} else {
			startEffect(3, idx);
			startEffect(5, idx);
			playSound(kSndMatch, false);
		}
		break;
	case kGone:
		stopEffect((idx & 1) == 0 ? 4 : 3);
		if (_remaining & 1) {
			playSound(kSndBowl, false);
			playBowl(f.type);
		}
		_remaining--;
		break;
	default:
		break;
	}
}

// FUN_10018ef0
void FishGame::setFrame(Fish &f, uint16 frame) {
	f.frame = frame;
	if (frame >= _frames[f.type].size())
		return;
	const FishFrame &r = _frames[f.type][frame];
	int16 top = f.y + r.yAdjust;
	int16 left = f.x;
	Common::Rect a(left, top, left + r.wA, top + r.hA);
	Common::Rect b(left + r.dxB, top + r.dyB, left + r.dxB + r.wB, top + r.dyB + r.hB);
	f.bounds = Common::Rect(MIN(a.left, b.left), MIN(a.top, b.top), MAX(a.right, b.right), MAX(a.bottom, b.bottom));
	if (f.centerX != 0) {
		int16 delta = f.centerX - ((f.bounds.left + f.bounds.right) >> 1);
		if (delta) {
			f.x += delta;
			f.bounds.translate(delta, 0);
		}
	}
}

// FUN_10019064
void FishGame::advanceFrame(int idx) {
	Fish &f = _fish[idx];
	uint16 next = f.frame + 1;
	if (next > f.endFrame) {
		if (f.nextState == -1) {
			next = f.startFrame;
		} else {
			setState(idx, f.nextState);
			return;
		}
	}
	setFrame(f, next);
}

// ---------------------------------------------------------------------------
// Input

Common::Rect FishGame::netRect() const {
	if (!_netCel)
		return Common::Rect();
	int16 x = _vm->_mouse.x - _netHotspot.x;
	int16 y = _vm->_mouse.y - _netHotspot.y;
	return Common::Rect(x, y, x + _netCel->w, y + _netCel->h);
}

// FUN_100180b4, playing branch
void FishGame::handlePlayClick(const Common::Point &p) {
	Common::Rect r = netRect();
	r.left += 10;
	r.top += 4;
	r.right -= 10;
	r.bottom -= 4;
	int idx = fishUnderNet(r);
	if (idx >= 0) {
		netFish(idx);
		return;
	}
	int b = bowlAt(p);
	if (b >= 0)
		playBowl(b);
	else
		playSound(kSndMiss, false);
}

// FUN_10018438: the fish with the widest overlap (later fish need 2x)
int FishGame::fishUnderNet(const Common::Rect &net) {
	int best = -1;
	int bestOverlap = 0;
	for (int i = kNumFish - 1; i >= 0; i--) {
		const Fish &f = _fish[i];
		if (f.state == kGone)
			continue;
		const Common::Rect &b = f.bounds;
		if (b.top < net.bottom && net.top < b.bottom && b.left < net.right && net.left < b.right) {
			int ov = net.width();
			if (b.left - net.left > 0)
				ov -= b.left - net.left;
			if (net.right - b.right > 0)
				ov -= net.right - b.right;
			if (ov > bestOverlap) {
				bestOverlap = ov * 2;
				best = i;
			}
		}
	}
	return best;
}

// FUN_10018524
int FishGame::bowlAt(const Common::Point &p) {
	for (int i = kNumTypes - 1; i >= 0; i--)
		if (_bowlRect[i].contains(p))
			return i;
	return -1;
}

// FUN_10018298
void FishGame::netFish(int idx) {
	Fish &f = _fish[idx];
	debugC(1, kDebugScript, "fishgame: net fish %d (state %d, selected %d)", idx, f.state, _selected);
	if (f.state == kNetted) {
		deselect();
		playSound(kSndWrong, false);
	} else if (f.state < kNetted) {
		int partner = idx ^ 1;
		if (_fish[partner].state == kNetted) {
			setState(idx, kMatched);
			setState(partner, kMatched);
			_matchedOnce = true;
			if (modeIs(2) && (_remaining & 3) != 0 && _speedStep <= _speed) {
				_speed -= _speedStep;
				for (uint i = 0; i < kNumFish; i++)
					_fish[i].interval = (_speed * _fish[i].type) / 6;
			}
			select(-1);
		} else if (_selected < 0) {
			select(idx);
			playSound(kSndSelect, false);
		} else {
			deselect();
			startEffect(1, idx);
			playSound(kSndWrong, false);
		}
	}
}

// FUN_10018654
void FishGame::select(int idx) {
	if (idx >= 0) {
		Fish &f = _fish[idx];
		uint16 s = f.state;
		if (s == kTurnToLeft) {
			setState(idx, kSwimLeft);
			s = kSwimLeft;
		} else if (s == kTurnToRight) {
			setState(idx, kSwimRight);
			s = kSwimRight;
		}
		f.savedState = s;
		setState(idx, kNetted);
	}
	_selected = idx;
}

// FUN_100186d8: let the netted fish go again
void FishGame::deselect() {
	if (_selected < 0)
		return;
	int idx = _selected;
	Fish &f = _fish[idx];
	const Fish &partner = _fish[idx ^ 1];
	uint16 resume = modeIs(1) ? partner.state : f.savedState;
	if (f.savedState == resume) {
		f.state = resume;
		stopEffect(2);
		startEffect(0, idx);
	} else {
		if (resume == kSwimLeft)
			resume = kTurnToLeft;
		else if (resume == kSwimRight)
			resume = kTurnToRight;
		setState(idx, resume);
	}
	f.nextTime = partner.nextTime;
	_selected = -1;
}

// ---------------------------------------------------------------------------
// Effects: 0/1 splash (released / wrong fish), 2 net around the selected
// fish, 3/4 net around a matched pair, 5/6 the fish jumping out (fish gone
// a quarter of the way through).

// FUN_100194fc
void FishGame::startEffect(uint slot, int fishIdx) {
	Effect &e = _effects[slot];
	if (e.active)
		stopEffect(slot);
	if (!e.table || e.table->frames.empty() || fishIdx < 0)
		return;

	e.active = (slot >= 2 && slot < 5) ? 1 : 2;
	e.triggerFrame = 0;
	e.nextState = -1;
	e.fish = -1;
	if (slot >= 5) {
		e.triggerFrame = e.table->frames.size() >> 2;
		e.nextState = kGone;
		e.fish = fishIdx;
	}
	const Fish &f = _fish[fishIdx];
	e.frame = 0;
	e.lastFrame = e.table->frames.size() - 1;
	e.cx = (f.bounds.left + f.bounds.right) >> 1;
	e.cy = ((f.bounds.top + f.bounds.bottom) >> 1) + e.table->yOffset;
	e.nextTime = now();
	const EffectFrame &ef = e.table->frames[0];
	e.rect = Common::Rect(e.cx + ef.dx, e.cy + ef.dy, e.cx + ef.dx + ef.w, e.cy + ef.dy + ef.h);
}

// FUN_10019820
void FishGame::stopEffect(uint slot) {
	Effect &e = _effects[slot];
	if (!e.active)
		return;
	e.active = 0;
	if (e.nextState != -1 && e.fish >= 0) {
		int16 s = e.nextState;
		e.nextState = -1;
		setState(e.fish, s);
	}
}

// FUN_100196fc
void FishGame::updateEffects() {
	uint32 t = now();
	for (int s = kNumEffects - 1; s >= 0; s--) {
		Effect &e = _effects[s];
		if (e.active != 2 || e.nextTime > t)
			continue;
		uint16 next = e.frame + 1;
		if (next > e.lastFrame) {
			stopEffect(s);
			continue;
		}
		if (next == e.triggerFrame && e.nextState != -1) {
			int16 ns = e.nextState;
			e.nextState = -1;
			setState(e.fish, ns);
		}
		e.frame = next;
		const EffectFrame &ef = e.table->frames[next];
		e.rect = Common::Rect(e.cx + ef.dx, e.cy + ef.dy, e.cx + ef.dx + ef.w, e.cy + ef.dy + ef.h);
		e.nextTime = t + _effectPeriod;
	}
}

// ---------------------------------------------------------------------------
// Stage helpers

// FUN_10019e54(res, add = 1, wait): returns total ticks when not waiting
uint32 FishGame::addAnim(uint16 res, bool wait) {
	Anim *a = _vm->_sceneFile.getAnim(res);
	if (!a)
		return 0;
	uint32 total = 0;
	if (!wait)
		for (const Frame &f : a->frames)
			total += f.ticks;

	if (!_vm->findStaged(res))
		_vm->stageInsert(a);
	a->curFrame = 0;
	a->playing = false;
	a->held = false;
	if (a->soundSize)
		a->soundLoaded = true;
	if (a->kind == kAnimLoop)
		a->kind = (a->frames.size() == 1) ? kAnimStatic : kAnimOnce;
	if (a->kind != kAnimStatic) {
		_vm->animStart(a, true);
		if (wait) {
			bool net = _netVisible;
			setNetVisible(false);
			waitWhile([&] { return a->playing; });
			setNetVisible(net);
		}
	}
	return total;
}

// FUN_1001a35c
void FishGame::removeAnim(uint16 res) {
	_vm->stageRemove(res);
}

// FUN_1001a160(res, play = 1, wait)
void FishGame::playSound(uint16 res, bool wait) {
	Anim *a = _vm->_sceneFile.getAnim(res);
	if (!a || !a->soundSize)
		return;
	a->soundLoaded = true;
	_vm->playAnimSound(a, res == _musicRes);
	if (wait)
		waitWhile([&] { return _vm->_mixer->isSoundHandleActive(a->soundHandle); });
}

// FUN_1001a58c
bool FishGame::showIcon(uint type, bool show) {
	uint16 res = kIconRes[type];
	bool shown = _vm->findStaged(res) != nullptr;
	if (show != shown) {
		if (show)
			addAnim(res, false);
		else
			removeAnim(res);
	}
	return shown;
}

// FUN_1001a630: the caught pair swims around in its bowl
void FishGame::playBowl(uint type) {
	if (_bowlAnim[type] || _fish[type * 2].state != kGone || _fish[type * 2 + 1].state != kGone)
		return;
	showIcon(type, false);
	uint16 res = kBowlAnimRes[type];
	addAnim(res, false);
	addAnim(res + 1, false);
	_bowlAnim[type] = _vm->_sceneFile.getAnim(res);
	if (_bowlAnim[type])
		_bowlAnimsPlaying++;
}

// FUN_1001a720
void FishGame::stopBowl(uint type) {
	if (!_bowlAnim[type])
		return;
	uint16 res = kBowlAnimRes[type];
	removeAnim(res);
	removeAnim(res + 1);
	showIcon(type, true);
	_bowlAnim[type] = nullptr;
	_bowlAnimsPlaying--;
}

// FUN_1001a7c0: all pairs caught
void FishGame::win() {
	setNetVisible(false);
	waitWhile([&] { return _effects[5].active || _effects[6].active || _bowlAnimsPlaying; });

	static const uint16 kCelebration[3] = { 0x1B, 0x27, 0x33 };
	uint16 r = kCelebration[_vm->_rnd.getRandomNumber(2)];

	for (int t = kNumTypes - 1; t >= 0; t--)
		showIcon(t, false);

	uint32 longest = 0;
	for (uint k = 0; k < 6; k++) {
		longest = MAX(longest, addAnim(r, false));
		longest = MAX(longest, addAnim(r + 1, false));
		r += 2;
	}
	uint32 end = now() + longest + 0x5A;
	waitWhile([&] { return now() < end; });

	for (int t = kNumTypes - 1; t >= 0; t--) {
		removeAnim(r - 1);
		r -= 2;
		removeAnim(r);
		showIcon(t, true);
	}

	_vm->_cursorId = 0xFFFF;
	_vm->setCursor(1);
	CursorMan.showMouse(true);
	Op addButton;
	addButton.opcode = 0x16;
	addButton.arg = kResExitButton;
	_vm->executeOp(addButton);
	_state = kStateFinished;
	if (_vm->getVar(kVarFishWins) < 3)
		_vm->setVar(kVarFishWins, _vm->getVar(kVarFishWins) + 1);
}

// The original draws the net itself and hides the system cursor; we use
// the net as the hardware cursor instead.
void FishGame::setNetVisible(bool v) {
	_netVisible = v;
	_vm->_cursorId = 0xFFFF;
	if (v && _netCel) {
		CursorMan.replaceCursor(*_netCel, _netHotspot.x, _netHotspot.y, kTransparentColor);
		CursorMan.showMouse(true);
	} else {
		CursorMan.showMouse(false);
	}
}

} // End of namespace PotatoHead
