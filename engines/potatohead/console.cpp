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

#include "potatohead/console.h"
#include "potatohead/potatohead.h"

namespace PotatoHead {

Console::Console() : GUI::Debugger() {
	registerCmd("scene", WRAP_METHOD(Console, Cmd_scene));
	registerCmd("var", WRAP_METHOD(Console, Cmd_var));
}

Console::~Console() {
}

bool Console::Cmd_scene(int argc, const char **argv) {
	if (argc < 2) {
		debugPrintf("Current scene: %d\nUsage: scene <0-40>\n", g_engine->getCurrentScene());
		return true;
	}
	g_engine->debugGotoScene(atoi(argv[1]));
	return false;
}

bool Console::Cmd_var(int argc, const char **argv) {
	if (argc < 2) {
		debugPrintf("Usage: var <n> [value]\n");
		return true;
	}
	int n = atoi(argv[1]);
	if (argc > 2)
		g_engine->setVar(n, atoi(argv[2]));
	debugPrintf("var[%d] = %d\n", n, g_engine->getVar(n));
	return true;
}

} // End of namespace PotatoHead
