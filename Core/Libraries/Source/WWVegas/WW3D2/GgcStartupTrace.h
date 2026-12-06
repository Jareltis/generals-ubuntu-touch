/*
**	Command & Conquer Generals(tm)
**	Copyright 2026 The Generals Ubuntu Touch port contributors
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

// TheSuperHackers @diag ubuntu-touch 05/12/2026 GGC_STARTUP_TRACE=1 writes the times of the startup
// milestones (window, renderer, first frames, intro movie) to stderr. All of them use the same
// monotonic clock, so lines written by different libraries line up. Header-only, like
// PresentRotation.h, so any layer can use it without a new link dependency.

#pragma once

#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>

namespace GgcStartupTrace
{
	inline bool Enabled()
	{
		static int s_enabled = -1;
		if (s_enabled < 0)
		{
			const char *value = std::getenv("GGC_STARTUP_TRACE");
			s_enabled = (value != nullptr && value[0] != '\0' && value[0] != '0') ? 1 : 0;
		}
		return s_enabled != 0;
	}

	/// Seconds of the monotonic clock.
	inline double Now()
	{
		return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
	}

	inline void Log(const char *format, ...)
	{
		if (!Enabled())
		{
			return;
		}
		char text[512];
		va_list args;
		va_start(args, format);
		std::vsnprintf(text, sizeof(text), format, args);
		va_end(args);
		std::fprintf(stderr, "[ggc] t=%.3f %s\n", Now(), text);
	}
}
