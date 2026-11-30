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

#ifndef POTATOHEAD_FISHGAME_H
#define POTATOHEAD_FISHGAME_H

#include "common/array.h"

#include "potatohead/module.h"
#include "potatohead/resources.h"

namespace PotatoHead {

/**
 * Module 3 (scene 18, SCREEN19.BIN): net matching pairs of fish and put
 * them into fishbowls. Reimplemented from PPC 0x10016cd0..0x1001b164.
 */
class FishGame : public Module {
public:
	explicit FishGame(PotatoHeadEngine *vm);
	~FishGame() override;

	void init(uint8 param) override;
	void leave() override;
	void tick() override;
	void click(const Common::Point &p) override;
	void mouseMove(const Common::Point &p) override;
	void drawBackground(Graphics::Surface &dst) override;
	void drawOverlay(Graphics::Surface &dst) override;
	bool testCommand(const Common::String &cmd, int a, int b) override;

private:
	enum {
		kNumFish = 12,
		kNumTypes = 6,
		kNumEffects = 7
	};

	enum GameState {
		kStateSetup = 0,
		kStatePlaying = 1,
		kStateFinished = 2,
		kStateReplay = 3,
		kStateExit = 4
	};

	enum FishState {
		kSwimRight = 0,
		kTurnToLeft = 1,
		kSwimLeft = 2,
		kTurnToRight = 3,
		kNetted = 4,
		kMatched = 5,
		kGone = 6
	};

	/** One merged frame of the two layers a fish is drawn from (FUN_10018a04). */
	struct FishFrame {
		const Graphics::Surface *celA = nullptr;
		const Graphics::Surface *celB = nullptr;
		int16 wA = 0, hA = 0, wB = 0, hB = 0;
		int16 dxB = 0, dyB = 0;   ///< layer B position relative to layer A
		int16 yAdjust = 0;
	};

	struct Fish {
		uint16 state = kGone;
		uint16 savedState = 0;
		int16 x = 0, y = 0;
		int16 centerX = 0;        ///< keep turning animations centred here
		int16 dx = 0;
		uint16 frame = 0, startFrame = 0, endFrame = 0;
		int16 nextState = -1;
		uint32 nextTime = 0;
		uint32 interval = 0;
		uint16 action = 0;
		uint16 steps = 0;
		uint16 speed = 8;
		uint16 type = 0;
		Common::Rect bounds;
	};

	struct EffectFrame {
		const Graphics::Surface *cel = nullptr;
		int16 w = 0, h = 0, dx = 0, dy = 0;
	};

	struct EffectTable {
		Common::Array<EffectFrame> frames;
		int16 yOffset = 0;
	};

	struct Effect {
		uint16 active = 0;        ///< 0 off, 1 static (frame 0), 2 animating
		uint16 frame = 0, lastFrame = 0;
		int16 cx = 0, cy = 0;
		Common::Rect rect;
		int fish = -1;
		uint16 triggerFrame = 0;
		int16 nextState = -1;
		uint32 nextTime = 0;
		const EffectTable *table = nullptr;
	};

	// Persistent across visits (globals in the original)
	static uint16 _gamesPlayed;

	uint8 _state = kStateSetup;
	bool _started = false;
	bool _ready = false;
	bool _netVisible = false;
	bool _matchedOnce = false;
	uint32 _startTime = 0;
	uint16 _remaining = 0;
	uint32 _speed = 15;
	uint32 _speedStep = 7;
	uint32 _effectPeriod = 7;
	int _selected = -1;
	uint16 _musicRes = 0;
	uint _bowlAnimsPlaying = 0;
	Anim *_bowlAnim[kNumTypes];

	Fish _fish[kNumFish];
	Common::Array<FishFrame> _frames[kNumTypes];
	bool _typeValid[kNumTypes];
	EffectTable _effectTables[3];
	Effect _effects[kNumEffects];
	Common::Rect _bowlRect[kNumTypes];
	const Graphics::Surface *_background = nullptr;
	const Graphics::Surface *_netCel = nullptr;
	Common::Point _netHotspot;

	uint32 now() const;
	bool modeIs(uint8 m) const;

	void setup();                       // FUN_100171bc
	void buildFishFrames();             // FUN_100187c0 / FUN_10018a04
	void buildEffectTable(EffectTable &t, uint16 res, int16 yOffset); // FUN_1001921c
	void step(bool allowInput);         // FUN_10017988
	void updateFish();                  // FUN_10017ad4
	void computeAction(Fish &f);        // FUN_10017bdc
	void applyAction(Fish &f);          // FUN_10017c7c
	void setState(int idx, uint16 s);   // FUN_10017dec
	void setFrame(Fish &f, uint16 frame); // FUN_10018ef0
	void advanceFrame(int idx);         // FUN_10019064
	void handlePlayClick(const Common::Point &p); // FUN_100180b4 (playing)
	void netFish(int idx);              // FUN_10018298
	void select(int idx);               // FUN_10018654
	void deselect();                    // FUN_100186d8
	int fishUnderNet(const Common::Rect &net); // FUN_10018438
	int bowlAt(const Common::Point &p); // FUN_10018524
	void startEffect(uint slot, int fish); // FUN_100194fc
	void stopEffect(uint slot);         // FUN_10019820
	void updateEffects();               // FUN_100196fc
	bool showIcon(uint type, bool show);// FUN_1001a58c
	void playBowl(uint type);           // FUN_1001a630
	void stopBowl(uint type);           // FUN_1001a720
	uint32 addAnim(uint16 res, bool wait); // FUN_10019e54
	void removeAnim(uint16 res);        // FUN_1001a35c
	void playSound(uint16 res, bool wait); // FUN_1001a160
	void win();                         // FUN_1001a7c0
	void setNetVisible(bool v);
	Common::Rect netRect() const;
	template<typename Pred> void waitWhile(Pred p);
};

} // End of namespace PotatoHead

#endif
