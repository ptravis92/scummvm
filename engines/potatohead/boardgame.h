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

#ifndef POTATOHEAD_BOARDGAME_H
#define POTATOHEAD_BOARDGAME_H

#include "potatohead/actors.h"
#include "potatohead/module.h"

namespace PotatoHead {

class Anim;

/**
 * Module 9 (scene 5): Mr. Potato Head hops across stepping stones to the
 * far bank, turning around where he has to and bumping into the creatures
 * sitting on some stones. PPC 0x1000eec4..0x100108c4.
 */
class BoardGame : public Module, public ActorOwner {
public:
	explicit BoardGame(PotatoHeadEngine *vm);

	void init(uint8 param) override;
	void leave() override;
	void tick() override;
	void click(const Common::Point &p) override;
	void mouseMove(const Common::Point &p) override;
	bool testCommand(const Common::String &cmd, int a, int b) override;

	int actorEvent(uint16 frame, uint actor) override;

	enum {
		kNumActors = 40,
		kNumGroups = 18,
		kNumCells = 27,
		kNumCreatures = 6
	};

private:
	ActorPlayer _actors;
	Actor _table[kNumActors];
	ActorGroup _groups[kNumGroups];

	bool _facing = true;        ///< 0x10028b00: which way he faces
	bool _firstIntro = true;    ///< 0x10028b04
	bool _busyAnim = true;      ///< 0x10028b08: an anim runs, ignore clicks
	bool _won = false;          ///< 0x1002e6a0
	uint8 _row = 0, _col = 6;   ///< 0x1002e696 / 0x1002e694: his stone
	Common::Point _pos;         ///< 0x1002e698: where he stands
	uint16 _playerAnim = 0;     ///< 0x1002e692
	uint16 _exitScene = 4;      ///< 0x1002e690
	uint32 _idleTime = 0;       ///< 0x1002e68c
	uint32 _creaturesBusy = 0;  ///< 0x1002e69c
	Common::Rect _creatureBox[kNumCreatures]; ///< 0x1002e6a4
	Anim *_board = nullptr;     ///< 0x1002e688: stone highlights, one frame per stone

	ActorGroup &group(uint actor);
	Anim *handle(uint actor);
	void hideCursor();
	void showCursor();
	void startTurn();                       ///< FUN_100104cc
	void prepareBoard(uint16 *flashTicks);  ///< FUN_10010640
	void highlight(uint16 cell);            ///< FUN_10010750 (0xFFFF hides)
	uint16 cellAt(const Common::Point &p);  ///< FUN_100108c4
	void setLeft(uint actor, uint16 hops);  ///< FUN_100105fc
};

} // End of namespace PotatoHead

#endif
