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

namespace PotatoHead {

const PlainGameDescriptor potatoheadGames[] = {
	{ "veggievalley", "Mr. Potato Head Saves Veggie Valley" },
	{ 0, 0 }
};

const ADGameDescription gameDescriptions[] = {
	// Hybrid Mac/Windows CD, 1995-12-08 (Hasbro Interactive / Playskool).
	// The data files are shared by both platforms; we run from the PC side
	// because the palette is read from POTATO.EXE.
	{
		"veggievalley",
		nullptr,
		AD_ENTRY3s("POTATO.DAT", "b514eee2b8a0152c4551c128920f177b", 175336,
		           "POTATO.CSR", "6d7afd06dd95309fe86eaf13e30fa574", 82169,
		           "POTATO.EXE", "9fd790b66864584ddc3c41c32ca93f37", 280064),
		Common::EN_USA,
		Common::kPlatformWindows,
		ADGF_UNSTABLE | ADGF_CD,
		GUIO1(GUIO_NOSPEECH)
	},

	AD_TABLE_END_MARKER
};

} // End of namespace PotatoHead
