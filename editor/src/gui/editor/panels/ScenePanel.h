#pragma once

#include "gui/editor/GUIContext.h"

namespace seri::editor
{
	class ScenePanel
	{
	public:
		void Draw(GUIContext& ctx);

	private:
		enum class GizmoSpace
		{
			local,
			world,
		};

		enum class GizmoOperation
		{
			translate,
			rotate,
			scale,
		};

		enum class ShadingMode
		{
			shaded,
			wireframe,
			depth,
		};

		enum class LightIconType
		{
			directional,
			spot,
			point,
		};

		void ShowOptions(GUIContext& ctx);

		void ControlMove(const ImVec2& imageMin, const ImVec2& imageMax);

		void ShowGizmoToolbar(const ImVec2& imageMin);

		void ShowGizmo(const ImVec2& imageMin, const ImVec2& imageSize);

		bool ShowEntityGizmo(GUIContext& ctx, const ImVec2& imageMin, const ImVec2& imageSize);

		void PickEntity(GUIContext& ctx, const ImVec2& imageMin, const ImVec2& imageMax, bool gizmoHovered);

		uint64_t ShowLightIcons(GUIContext& ctx, const ImVec2& imageMin, const ImVec2& imageMax);

		void DrawLightIcon(ImDrawList* drawList, const ImVec2& center, LightIconType type, const glm::vec3& color, bool highlighted);

		GizmoSpace _gizmoSpace{ GizmoSpace::local };
		GizmoOperation _gizmoOperation{ GizmoOperation::translate };
		ShadingMode _shadingMode{ ShadingMode::shaded };
		bool _showStats{ false };

		static constexpr int kShadingModeCount = 3;
		static constexpr float kLightIconRadius = 12.0f;

		static const char* kShadingModeNames[kShadingModeCount];

	};
}
