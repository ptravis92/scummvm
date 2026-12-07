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

#ifndef POTATOHEAD_H
#define POTATOHEAD_H

#include "common/array.h"
#include "common/random.h"
#include "common/scummsys.h"
#include "common/serializer.h"
#include "common/system.h"
#include "engines/engine.h"
#include "graphics/surface.h"

#include "potatohead/detection.h"
#include "potatohead/module.h"
#include "potatohead/resources.h"
#include "potatohead/script.h"

namespace PotatoHead {

enum {
	kScreenWidth = 640,
	kScreenHeight = 480,
	kStartScene = 40,
	kNoScene = 0xFFFF,
	kNumVars = 0x6B,
	kNumFlagsA = 0x0C,
	kNumFlagsB = 0x1C,
	kNumRnd = 0x17,
	kNumSlots = 0x11,
	kCursorArrow = 5,
	kCursorBusyFirst = 0x26,
	kCursorBusyLast = 0x2D
};

class PotatoHeadEngine : public Engine {
	friend class ActorPlayer;
	friend class BattingGame;
	friend class BoardGame;
	friend class PieContest;
	friend class FishGame;
	friend class DressUpGame;
	friend class SoloDressUpGame;
	friend class SaveLoadScreen;
	friend class PotatoParts;
public:
	PotatoHeadEngine(OSystem *syst, const ADGameDescription *gameDesc);
	~PotatoHeadEngine() override;

	uint32 getFeatures() const;
	Common::String getGameId() const;

	bool hasFeature(EngineFeature f) const override {
		return (f == kSupportsReturnToLauncher);
	}

	// Console helpers
	void debugGotoScene(uint16 scene) { _nextScene = scene; }
	uint16 getCurrentScene() const { return _curScene; }
	uint8 getVar(uint i) const { return i < kNumVars ? _vars[i] : 0; }
	void setVar(uint i, uint8 v) { if (i < kNumVars) _vars[i] = v; }

protected:
	Common::Error run() override;

private:
	const ADGameDescription *_gameDescription;
	Common::RandomSource _rnd;

	// Resources
	ScriptFile _scripts;
	SceneFile _sceneFile;
	CursorFile _cursors;
	byte _palette[256 * 3];

	// Display
	Graphics::Surface _backBuffer;
	Common::Array<Anim *> _stage;   ///< sorted by z
	bool _busy = true;              ///< screen blanked (between op 2C and 2B)
	int _cursorHide = 0;
	uint16 _cursorId = 0xFFFF;
	uint16 _busyCursor = kCursorBusyFirst;
	uint32 _busyCursorTime = 0;
	Common::Point _mouse;

	// Game state
	uint16 _curScene = kNoScene;
	uint16 _prevScene = kNoScene;
	uint16 _nextScene = kNoScene;
	uint16 _trigger = 0xFFFF;        ///< op 26: hi = region, lo = anim
	uint8 _vars[kNumVars];
	uint8 _flagsA[kNumFlagsA];
	uint8 _flagsB[kNumFlagsB];
	uint8 _rndSlots[kNumRnd];
	uint16 _slotsA[kNumSlots];
	uint16 _slotsB[kNumSlots];
	uint8 _mode = 0;
	uint16 _soundAnim = 0xFFFF;
	uint32 _timerBase = 0, _timerStart = 0, _timerLen = 0;
	int _runDepth = 0;
	uint16 _fishGamesPlayed = 0;     ///< module 3, easy mode (0x1002e8ee)
	uint16 _soloOrigin = 0;          ///< module 1: scene to return to (0x1002e850)
	bool _soloGo = false;            ///< module 1: "go" pressed (0x1002e84c)
	uint16 _mrsSoloOrigin = 0;       ///< module 8: scene to return to (0x1002ecd4)
	bool _mrsSoloGo = false;         ///< module 8: "go" pressed (0x1002ecd0)

	// Native mini-game modules (op 1F)
	Module *_module = nullptr;
	int _pendingModule = -1;
	void switchModule(uint id, uint8 param);
	void resetSlots(int side);       ///< FUN_10012648: default Potato Head parts

	// potatohead.cpp
	uint32 getTicks() const;
	void initState();
	void pollEvents(bool allowInput);
	void onMouseMove();
	void onClick();
	void update();                   ///< one engine "tick": animate, triggers, render
	void render();
	void dumpFrame(const char *tag);
	void runTestScript();             ///< debug: scripted input from potatohead_test_script
	Common::Array<Common::String> _testLines;
	uint _testPos = 0;
	uint32 _testWaitUntil = 0;
	Common::Path _dumpDir;
	uint32 _dumpCounter = 0;
	uint32 _nextDumpTime = 0;
	void fade(bool in);
	void setCursor(uint16 id);
	void updateCursorVisibility();
	template<typename Pred> void waitWhile(Pred p) {
		while (!shouldQuit() && p()) {
			pollEvents(false);
			update();
			_system->delayMillis(10);
		}
	}

	// Stage / anims
	Anim *findStaged(uint16 index);
	void stageAdd(uint16 index);     ///< op 16
	void stageRemove(uint16 index);  ///< op 17
	void stageAddOrReset(uint16 index); ///< op 3F
	void stageInsert(Anim *a);       ///< sorted insert, no replacement (FUN_1000930c)
	void animStart(Anim *a, bool fromStart);
	void animAdvance(uint32 now);
	void playAnimSound(Anim *a, bool loop = false);
	void stopAnimSound(Anim *a);
	void stopAllSounds();
	Anim *animAt(const Common::Point &p);
	int findRegion(const Common::Point &p);

	// script.cpp
	void changeScene(uint16 scene);
	void loadScene(uint16 scene);
	bool runOps(const Common::Array<Op> &ops);
	void runRegion(uint16 region);
	bool checkCondition(const Op &op);
	bool executeOp(const Op &op);
};

extern PotatoHeadEngine *g_engine;

} // End of namespace PotatoHead

#endif // POTATOHEAD_H
