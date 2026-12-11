#include "Editorpch.h"

#include "gui/editor/panels/StatsOverlay.h"

namespace seri::editor
{
	void StatsOverlay::Draw(const std::shared_ptr<seri::FramebufferBase>& rt, const ImVec2& viewMin, const ImVec2& viewMax, bool alignBottom)
	{
		seri::RenderingStats stats = seri::RenderingManager::GetRenderingStats();

		std::string lines[] = {
			fmt::format("resolution: {}x{}", rt->GetWidth(), rt->GetHeight()),
			fmt::format("fps: {}", seri::TimeWrapper::GetFPS()),
			fmt::format("draw calls: {}", stats.drawCalls),
			fmt::format("triangles: {}", stats.triangles),
			fmt::format("culled: {}", stats.culled),
		};

		float padding = 8.0f;
		float margin = 10.0f;
		float lineHeight = ImGui::GetTextLineHeightWithSpacing();

		float textWidth = 0.0f;
		for (const std::string& line : lines)
		{
			textWidth = ImMax(textWidth, ImGui::CalcTextSize(line.c_str()).x);
		}

		ImVec2 boxSize = ImVec2(textWidth + padding * 2.0f, lineHeight * IM_ARRAYSIZE(lines) + padding * 2.0f);
		ImVec2 boxMin = ImVec2(
			viewMax.x - boxSize.x - margin,
			alignBottom ? viewMax.y - boxSize.y - margin : viewMin.y + margin
		);
		ImVec2 boxMax = ImVec2(boxMin.x + boxSize.x, boxMin.y + boxSize.y);

		ImDrawList* drawList = ImGui::GetWindowDrawList();
		drawList->AddRectFilled(boxMin, boxMax, IM_COL32(0, 0, 0, 180), 4.0f);

		ImU32 color = ImGui::GetColorU32(ImGuiCol_Text);
		for (int i = 0; i < IM_ARRAYSIZE(lines); i++)
		{
			drawList->AddText(
				ImVec2(boxMin.x + padding, boxMin.y + padding + lineHeight * i),
				color,
				lines[i].c_str()
			);
		}
	}
}
