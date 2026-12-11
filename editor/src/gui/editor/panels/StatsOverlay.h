#pragma once

#include "gui/editor/GUIContext.h"

namespace seri::editor
{
	struct StatsOverlay
	{
		static void Draw(const std::shared_ptr<seri::FramebufferBase>& rt, const ImVec2& viewMin, const ImVec2& viewMax, bool alignBottom);
	};
}
