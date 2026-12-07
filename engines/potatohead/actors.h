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

#ifndef POTATOHEAD_ACTORS_H
#define POTATOHEAD_ACTORS_H

#include "common/rect.h"

namespace PotatoHead {

class PotatoHeadEngine;
class Anim;

enum {
	kActorPlaying = 1,
	kActorJustLoaded = 2,   ///< set while the start callback runs on freshly loaded data
	kActorInCallback = 4,

	kActorFrameEnd = 0xFFFF, ///< callback "frame" when the anim has finished

	// What a finished actor's callback asks for
	kActorRemove = 1,
	kActorRewind = 2,       ///< stay on stage, back on frame 0
	kActorReplay = 3
};

/** One entry of an actor table (0x14 bytes in the original). */
struct Actor {
	uint16 flags;
	uint16 anim;
	uint16 trigger;         ///< callback from this frame on (0xFFFF: every frame)
	uint16 lastFrame;
	uint16 callback;        ///< owner-defined, 0 = none
	uint32 data;            ///< owner-defined
	Anim *handle;
};

/**
 * Anims that move along with a main anim: `count` resources following it,
 * e.g. the separate face parts of a talking Potato Head (0xC bytes).
 */
struct ActorGroup {
	uint16 count;
	uint16 first;
	int16 x, y;             ///< where the main anim's frame 0 was
	uint32 value;           ///< owner-defined
};

class ActorOwner {
public:
	virtual ~ActorOwner() {}
	/** Called with the frame reached, 0 on start, or kActorFrameEnd. */
	virtual int actorEvent(uint16 frame, uint actor) = 0;
};

/**
 * The sequence player used by the board game (module 9) and module 4:
 * plays anims and calls back on frames and at the end. PPC 0x1002161c..0x10022860.
 */
class ActorPlayer {
public:
	ActorPlayer(PotatoHeadEngine *vm, ActorOwner *owner) : _vm(vm), _owner(owner) {}

	void setTable(Actor *table, uint count);          ///< FUN_1002161c
	void clearTable();                                ///< FUN_10021648
	Actor &actor(uint i) { return _table[i]; }

	void play(uint i, bool noStart = false);          ///< FUN_10021670
	void stop(uint i);                                ///< FUN_10021af8
	void tick();                                      ///< FUN_10021cec

	// Groups of anims following a main anim
	void attach(Anim *main, ActorGroup &g, Common::Rect *bounds); ///< FUN_100220f8
	void follow(Anim *main, ActorGroup &g);                       ///< FUN_1002237c
	void release(ActorGroup &g, bool remove, bool wait);          ///< FUN_100225e4

	/** FUN_10022024: put frame 0 at `pos` (or move by it), moving all frames alike. */
	static void moveAnim(Anim *a, const Common::Point &pos, bool relative);

	/** Animate and redraw while a callback blocks (the original's idle proc). */
	void idle();

private:
	PotatoHeadEngine *_vm;
	ActorOwner *_owner;
	Actor *_table = nullptr;
	uint _count = 0;
	bool _inTick = false;

	int callback(uint16 frame, uint i);
	void removeLayer(uint16 z);                        ///< FUN_10022860
};

} // End of namespace PotatoHead

#endif
