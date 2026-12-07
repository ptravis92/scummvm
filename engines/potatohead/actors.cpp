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

#include "potatohead/actors.h"
#include "potatohead/potatohead.h"

namespace PotatoHead {

void ActorPlayer::setTable(Actor *table, uint count) {
	_table = table;
	_count = count;
}

void ActorPlayer::clearTable() {
	_table = nullptr;
	_count = 0;
}

int ActorPlayer::callback(uint16 frame, uint i) {
	if (!_table[i].callback)
		return 0;
	return _owner->actorEvent(frame, i);
}

// Take whatever anim holds layer z off the stage and forget its changes
void ActorPlayer::removeLayer(uint16 z) {
	for (int i = _vm->_stage.size() - 1; i >= 0; i--) {
		Anim *a = _vm->_stage[i];
		if (a->z == z) {
			_vm->stageRemove(a->index);
			a->unload();
			return;
		}
	}
}

void ActorPlayer::play(uint i, bool noStart) {
	if (!_table || i >= _count)
		return;
	Actor &ac = _table[i];
	Anim *a = _vm->_sceneFile.getAnim(ac.anim);
	if (!a)
		return;
	debugC(2, kDebugScript, "actor %d: play anim %d%s", i, ac.anim, noStart ? " (stage only)" : "");

	if ((ac.flags & kActorPlaying) && !_vm->findStaged(ac.anim))
		ac.flags &= ~kActorPlaying;

	if (ac.flags & kActorPlaying) {
		// Already running: restart it
		if (noStart)
			return;
		_vm->stopAnimSound(a);
		_vm->animStart(a, true);
		if (ac.trigger == 0 || ac.trigger == 0xFFFF)
			callback(0, i);
		return;
	}

	bool fresh = false;
	if (!_vm->findStaged(ac.anim)) {
		fresh = !a->loaded;
		removeLayer(a->z);
		_vm->stageInsert(a);
	}
	ac.handle = a;
	if (noStart)
		return;

	if (a->kind == kAnimStatic)
		a->kind = kAnimOnce;
	ac.flags |= kActorPlaying;
	ac.lastFrame = 0xFFFF;
	_vm->stageAdd(ac.anim);   // op 21
	a->soundLoaded = a->soundSize != 0;
	_vm->animStart(a, true);
	if (fresh)
		ac.flags |= kActorJustLoaded;
	if (ac.trigger == 0 || ac.trigger == 0xFFFF)
		callback(0, i);
	ac.flags &= ~kActorJustLoaded;
}

void ActorPlayer::stop(uint i) {
	if (!_table || i >= _count)
		return;
	Actor &ac = _table[i];
	if (!(ac.flags & kActorPlaying))
		return;
	ac.flags &= ~kActorPlaying;
	Anim *a = _vm->findStaged(ac.anim);
	if (!a)
		return;

	int r = 0;
	if (ac.callback) {
		ac.flags |= kActorInCallback;
		r = callback(kActorFrameEnd, i);
		ac.flags &= ~kActorInCallback;
	}
	if (r == 0)
		r = kActorRemove;
	else
		a = _vm->findStaged(ac.anim);

	if (a) {
		_vm->stopAnimSound(a);
		a->curFrame = 0;
		a->playing = a->held = false;
		if (r == kActorRemove)
			_vm->stageRemove(ac.anim);
	}
	ac.flags &= ~kActorPlaying;
}

void ActorPlayer::tick() {
	_vm->animAdvance(_vm->getTicks());
	if (_inTick || !_table)
		return;
	_inTick = true;

	// Actors whose anim was taken off the stage behind their back
	for (uint i = 0; i < _count; i++) {
		Actor &ac = _table[i];
		if ((ac.flags & kActorPlaying) && !_vm->findStaged(ac.anim)) {
			ac.flags &= ~kActorPlaying;
			ac.handle = nullptr;
			callback(kActorFrameEnd, i);
		}
	}

	for (uint i = 0; i < _count && _table; i++) {
		Actor &ac = _table[i];
		if (!(ac.flags & kActorPlaying) || !ac.handle)
			continue;
		Anim *a = ac.handle;
		uint16 f = a->curFrame;

		if (a->playing) {
			if (f != 0 && f != ac.lastFrame) {
				bool fire = ac.trigger == 0xFFFF ||
				            ((ac.lastFrame < ac.trigger || ac.lastFrame == 0xFFFF) && ac.trigger <= f);
				if (fire)
					callback(f, i);
				ac.lastFrame = f;
			}
			continue;
		}

		int r = callback(kActorFrameEnd, i);
		// A callback that dropped the handle keeps the anim as it is
		if (r != 0 && (!ac.handle || !_vm->findStaged(ac.anim))) {
			ac.flags &= ~kActorPlaying;
			continue;
		}
		if (r == 0 || r == kActorRemove)
			_vm->stageRemove(ac.anim);
		else if (r == kActorRewind)
			a->curFrame = 0;

		if (r == kActorReplay)
			play(i);
		else
			ac.flags &= ~kActorPlaying;
	}
	_inTick = false;
}

void ActorPlayer::moveAnim(Anim *a, const Common::Point &pos, bool relative) {
	if (!a || a->frames.empty())
		return;
	int dx = pos.x, dy = pos.y;
	if (!relative) {
		dx -= a->frames[0].rect.left;
		dy -= a->frames[0].rect.top;
	}
	if (dx == 0 && dy == 0)
		return;
	for (auto &f : a->frames)
		f.rect.translate(dx, dy);
}

void ActorPlayer::attach(Anim *main, ActorGroup &g, Common::Rect *bounds) {
	if (!main || main->frames.empty())
		return;
	const Common::Rect &r0 = main->frames[0].rect;
	g.x = r0.left;
	g.y = r0.top;
	g.first = main->index + 1;

	Common::Rect box;
	bool have = false;
	if (bounds && r0.height() > 1) {
		box = r0;
		have = true;
	}

	for (uint k = 0; k < g.count; k++) {
		uint16 idx = g.first + k;
		Anim *c = _vm->_sceneFile.getAnim(idx);
		if (!c)
			continue;
		if (_vm->findStaged(idx))
			_vm->stageRemove(idx);   // op 17
		else
			c->unload();
		_vm->stageAdd(idx);          // ops 16, 21
		c->soundLoaded = c->soundSize != 0;

		if (bounds && !c->frames.empty() && c->frames[0].rect.height() > 1) {
			if (have)
				box.extend(c->frames[0].rect);
			else
				box = c->frames[0].rect;
			have = true;
		}
	}
	if (bounds)
		*bounds = have ? box : Common::Rect();
}

void ActorPlayer::follow(Anim *main, ActorGroup &g) {
	if (!main || main->frames.empty())
		return;
	const Common::Rect &r0 = main->frames[0].rect;
	Common::Point delta(r0.left - g.x, r0.top - g.y);
	g.x = r0.left;
	g.y = r0.top;

	Common::Array<Anim *> restart;
	for (uint k = 0; k < g.count; k++) {
		uint16 idx = g.first + k;
		Anim *c = _vm->_sceneFile.getAnim(idx);
		if (!c)
			continue;
		if (!_vm->findStaged(idx)) {
			// op 38: clear its layer, then put it back as it was
			for (auto *s : _vm->_stage) {
				if (s->z == c->z) {
					_vm->stageRemove(s->index);
					break;
				}
			}
			_vm->stageInsert(c);
		}
		if (c->kind == kAnimOnce)
			restart.push_back(c);
		moveAnim(c, delta, true);
	}

	if (_vm->findStaged(main->index) && main->kind == kAnimOnce)
		_vm->animStart(main, true);
	for (auto *c : restart)
		_vm->animStart(c, true);
}

void ActorPlayer::release(ActorGroup &g, bool remove, bool wait) {
	if (wait) {
		for (;;) {
			bool busy = false;
			for (uint k = 0; k < g.count && !busy; k++) {
				Anim *c = _vm->findStaged(g.first + k);
				busy = c && c->playing && c->kind != kAnimLoop;
			}
			if (!busy || _vm->shouldQuit())
				break;
			idle();
		}
	}
	for (uint k = 0; k < g.count; k++) {
		uint16 idx = g.first + k;
		Anim *c = _vm->findStaged(idx);
		if (!c)
			continue;
		if (c->playing) {
			_vm->stopAnimSound(c);
			c->playing = c->held = false;
		}
		if (remove)
			_vm->stageRemove(idx);
	}
}

void ActorPlayer::idle() {
	_vm->pollEvents(false);
	_vm->animAdvance(_vm->getTicks());
	_vm->render();
	_vm->_system->delayMillis(10);
}

} // End of namespace PotatoHead
