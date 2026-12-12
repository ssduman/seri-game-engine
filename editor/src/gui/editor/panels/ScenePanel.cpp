#include "Editorpch.h"

#include "gui/editor/panels/ScenePanel.h"
#include "gui/editor/panels/StatsOverlay.h"

namespace seri::editor
{
	const char* ScenePanel::kShadingModeNames[ScenePanel::kShadingModeCount] = {
		"Shaded",
		"Wireframe",
		"Depth",
	};

	void ScenePanel::Draw(GUIContext& ctx)
	{
		auto activeScene = seri::scene::SceneManager::GetActiveScene();

		entt::entity selectedEntity = entt::null;
		if (ctx.showGizmos && ctx.inspectorType == InspectorType::entity && activeScene->HasEntity(ctx.selectedEntityId))
		{
			selectedEntity = activeScene->GetEntityByID(ctx.selectedEntityId);
		}
		seri::RenderingManager::SetEditorSelectedEntity(selectedEntity);

		ShowOptions(ctx);

		ImGui::Separator();

		ImVec2 panelSize = ImGui::GetContentRegionAvail();
		if (panelSize.x <= 0.0f || panelSize.y <= 0.0f)
		{
			return;
		}

		float fbAspect = seri::RenderingManager::GetEditorRT()->GetAspectRatio();
		if (fbAspect <= 0.0f)
		{
			return;
		}

		float panelAspect = panelSize.x / panelSize.y;

		ImVec2 imageSize;
		if (panelAspect > fbAspect)
		{
			imageSize.y = panelSize.y;
			imageSize.x = panelSize.y * fbAspect;
		}
		else
		{
			imageSize.x = panelSize.x;
			imageSize.y = panelSize.x / fbAspect;
		}

		ImVec2 cursorPos = ImGui::GetCursorScreenPos();

		float offsetX = (panelSize.x - imageSize.x) * 0.5f;
		float offsetY = (panelSize.y - imageSize.y) * 0.5f;

		ImVec2 drawPos = ImVec2(cursorPos.x + offsetX, cursorPos.y + offsetY);
		ImVec2 imageMin = drawPos;
		ImVec2 imageMax = ImVec2(drawPos.x + imageSize.x, drawPos.y + imageSize.y);

		auto tex = (ImTextureID)(intptr_t)seri::RenderingManager::GetEditorRT()->GetFirstColorTextureHandle();

		ImGui::GetWindowDrawList()->AddImage(
			tex,
			imageMin,
			imageMax,
			ImVec2(0, 1),
			ImVec2(1, 0)
		);

		bool gizmoHovered = false;

		if (ctx.showGizmos && seri::scene::SceneManager::GetState() == seri::scene::SceneState::edit)
		{
			uint64_t hoveredLightId = ShowLightIcons(ctx, imageMin, imageMax);

			ShowGizmo(imageMin, imageSize);
			bool entityGizmoHovered = ShowEntityGizmo(ctx, imageMin, imageSize);
			ShowGizmoToolbar(imageMin);

			gizmoHovered = ImGuizmo::IsViewManipulateHovered() || entityGizmoHovered;

			if (!gizmoHovered && hoveredLightId != 0 && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsMouseDown(ImGuiMouseButton_Right))
			{
				ctx.selectedEntityId = hoveredLightId;
				ctx.inspectorType = InspectorType::entity;
				ctx.revealSelectedEntity = true;
			}

			gizmoHovered = gizmoHovered || hoveredLightId != 0;
		}

		PickEntity(ctx, imageMin, imageMax, gizmoHovered);

		ControlMove(imageMin, imageMax);

		if (_showStats)
		{
			StatsOverlay::Draw(seri::RenderingManager::GetEditorRT(), imageMin, imageMax, true);
		}
	}

	void ScenePanel::ShowOptions(GUIContext& ctx)
	{
		ImGui::SetNextItemWidth(140.0f);

		if (ImGui::BeginCombo("##SceneShading", kShadingModeNames[static_cast<int>(_shadingMode)]))
		{
			for (int i = 0; i < kShadingModeCount; i++)
			{
				if (ImGui::Selectable(kShadingModeNames[i], static_cast<int>(_shadingMode) == i))
				{
					_shadingMode = static_cast<ShadingMode>(i);
					seri::RenderingManager::SetEditorWireframe(_shadingMode == ShadingMode::wireframe);
					seri::RenderingManager::SetEditorDepthView(_shadingMode == ShadingMode::depth);
				}
			}

			ImGui::EndCombo();
		}

		ImGui::SameLine();

		bool postProcessEnabled = seri::RenderingManager::GetEditorPostProcessEnabled();
		if (ImGui::Checkbox("Post Process", &postProcessEnabled))
		{
			seri::RenderingManager::SetEditorPostProcessEnabled(postProcessEnabled);
		}

		ImGui::SameLine();

		ImGui::Checkbox("Gizmos", &ctx.showGizmos);

		ImGui::SameLine();

		ImGui::Checkbox("Stats", &_showStats);
	}

	void ScenePanel::ControlMove(const ImVec2& imageMin, const ImVec2& imageMax)
	{
		static bool lookActive = false;
		static bool panActive = false;
		static ImVec2 lastMouse = ImVec2(0, 0);
		static double anchorX = 0.0;
		static double anchorY = 0.0;

		ImVec2 mouse = ImGui::GetMousePos();

		bool panelActive =
			ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) ||
			ImGui::IsWindowFocused();
		bool mouseInside =
			mouse.x >= imageMin.x && mouse.x <= imageMax.x &&
			mouse.y >= imageMin.y && mouse.y <= imageMax.y;

		if (ImGui::IsMouseClicked(ImGuiMouseButton_Right) && panelActive && mouseInside)
		{
			lookActive = true;

			auto cursor = seri::WindowManager::GetCursorPosition();
			anchorX = cursor.first;
			anchorY = cursor.second;
		}
		if (ImGui::IsMouseReleased(ImGuiMouseButton_Right))
		{
			lookActive = false;
		}

		if (ImGui::IsMouseClicked(ImGuiMouseButton_Middle) && panelActive && mouseInside)
		{
			panActive = true;
			lastMouse = mouse;
		}
		if (ImGui::IsMouseReleased(ImGuiMouseButton_Middle))
		{
			panActive = false;
		}

		auto camera = seri::Graphic::GetEditorCamera();

		if (lookActive)
		{
			ImGui::SetMouseCursor(ImGuiMouseCursor_None);

			auto cursor = seri::WindowManager::GetCursorPosition();

			camera->Look(
				static_cast<float>(cursor.first - anchorX),
				static_cast<float>(cursor.second - anchorY)
			);

			seri::WindowManager::SetCursorPosition(anchorX, anchorY);

			glm::vec3 direction{ 0.0f, 0.0f, 0.0f };
			if (ImGui::IsKeyDown(ImGuiKey_W))
			{
				direction.z += 1.0f;
			}
			if (ImGui::IsKeyDown(ImGuiKey_S))
			{
				direction.z -= 1.0f;
			}
			if (ImGui::IsKeyDown(ImGuiKey_A))
			{
				direction.x -= 1.0f;
			}
			if (ImGui::IsKeyDown(ImGuiKey_D))
			{
				direction.x += 1.0f;
			}
			if (ImGui::IsKeyDown(ImGuiKey_E))
			{
				direction.y += 1.0f;
			}
			if (ImGui::IsKeyDown(ImGuiKey_Q))
			{
				direction.y -= 1.0f;
			}

			camera->Move(direction, seri::TimeWrapper::GetDeltaTime(), ImGui::GetIO().KeyShift);
		}
		else if (panActive)
		{
			ImVec2 delta = { mouse.x - lastMouse.x, mouse.y - lastMouse.y };
			lastMouse = mouse;

			camera->Pan(delta.x, delta.y, imageMax.y - imageMin.y);
		}

		if (!lookActive && panelActive && mouseInside && ImGui::GetIO().MouseWheel != 0.0f)
		{
			camera->Zoom(ImGui::GetIO().MouseWheel);
		}
	}

	void ScenePanel::ShowGizmoToolbar(const ImVec2& imageMin)
	{
		ImGui::SetNextWindowPos(ImVec2(imageMin.x + 5.0f, imageMin.y + 5.0f));
		ImGui::SetNextWindowBgAlpha(0.85f);

		ImGuiWindowFlags flags =
			ImGuiWindowFlags_NoDecoration |
			ImGuiWindowFlags_NoDocking |
			ImGuiWindowFlags_AlwaysAutoResize |
			ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoSavedSettings |
			ImGuiWindowFlags_NoFocusOnAppearing |
			ImGuiWindowFlags_NoNav;

		ImGui::Begin("##SceneGizmoToolbar", nullptr, flags);

		ImGui::TextUnformatted("Gizmo");
		ImGui::Separator();

		int space = static_cast<int>(_gizmoSpace);
		ImGui::RadioButton("Local", &space, static_cast<int>(GizmoSpace::local));
		ImGui::RadioButton("World", &space, static_cast<int>(GizmoSpace::world));
		_gizmoSpace = static_cast<GizmoSpace>(space);

		ImGui::Separator();

		int op = static_cast<int>(_gizmoOperation);
		ImGui::RadioButton("Translate", &op, static_cast<int>(GizmoOperation::translate));
		ImGui::RadioButton("Rotate", &op, static_cast<int>(GizmoOperation::rotate));
		ImGui::RadioButton("Scale", &op, static_cast<int>(GizmoOperation::scale));
		_gizmoOperation = static_cast<GizmoOperation>(op);

		ImGui::End();
	}

	void ScenePanel::ShowGizmo(const ImVec2& imageMin, const ImVec2& imageSize)
	{
		ImGuizmo::SetOrthographic(false);
		ImGuizmo::SetDrawlist();
		ImGuizmo::SetRect(
			imageMin.x,
			imageMin.y,
			imageSize.x,
			imageSize.y
		);

		float gizmoSize = 64.0f;
		float padding = 5.0f;

		float x = imageMin.x + imageSize.x - gizmoSize - padding;
		float y = imageMin.y + padding;

		auto camera = seri::Graphic::GetEditorCamera();

		glm::mat4 view = camera->GetView();

		ImGuizmo::PushID("scene_gizmo");

		ImGuizmo::ViewManipulate(
			glm::value_ptr(view),
			8.0f,
			ImVec2(x, y),
			ImVec2(gizmoSize, gizmoSize),
			0x10101010
		);

		if (ImGuizmo::IsUsingViewManipulate())
		{
			camera->SetFromViewMatrix(view);
		}

		ImGuizmo::PopID();
	}

	bool ScenePanel::ShowEntityGizmo(GUIContext& ctx, const ImVec2& imageMin, const ImVec2& imageSize)
	{
		if (ctx.inspectorType != InspectorType::entity || ctx.selectedEntityId == 0)
		{
			return false;
		}

		auto activeScene = seri::scene::SceneManager::GetActiveScene();

		if (seri::system::UISystem::IsScreenSpace(activeScene->GetEntityByID(ctx.selectedEntityId)))
		{
			return false;
		}

		ImGuizmo::MODE mode = ImGuizmo::WORLD;
		switch (_gizmoSpace)
		{
			case GizmoSpace::local:
				mode = ImGuizmo::LOCAL;
				break;
			case GizmoSpace::world:
				mode = ImGuizmo::WORLD;
				break;
		}

		ImGuizmo::OPERATION operation = ImGuizmo::TRANSLATE;
		switch (_gizmoOperation)
		{
			case GizmoOperation::translate:
				operation = ImGuizmo::TRANSLATE;
				break;
			case GizmoOperation::rotate:
				operation = ImGuizmo::ROTATE;
				break;
			case GizmoOperation::scale:
				operation = ImGuizmo::SCALE;
				break;
		}

		if (_gizmoOperation == GizmoOperation::rotate)
		{
			mode = ImGuizmo::LOCAL;
			_gizmoSpace = GizmoSpace::local;
		}

		auto scene = seri::scene::SceneManager::GetActiveScene();
		auto& registry = seri::scene::SceneManager::GetRegistry();
		auto entity = scene->GetEntityByID(ctx.selectedEntityId);

		auto* idComp = registry.try_get<seri::component::IDComponent>(entity);
		auto* transformComp = registry.try_get<seri::component::TransformComponent>(entity);
		if (idComp == nullptr || transformComp == nullptr)
		{
			return false;
		}

		glm::mat4 parentWorld{ 1.0f };
		if (idComp->parentId != 0)
		{
			auto parentEntity = scene->GetEntityByID(idComp->parentId);
			auto* parentTransformComp = registry.try_get<seri::component::TransformComponent>(parentEntity);
			parentWorld = parentTransformComp->worldMatrix;
		}

		glm::mat4 worldMatrix = parentWorld * transformComp->localMatrix;
		glm::vec3 lockedWorldPos = glm::vec3(worldMatrix[3]);

		ImGuizmo::PushID("scene_entity_gizmo");

		ImGuizmo::Manipulate(
			glm::value_ptr(Graphic::GetEditorCamera()->GetView()),
			glm::value_ptr(Graphic::GetEditorCamera()->GetProjection()),
			operation,
			mode,
			glm::value_ptr(worldMatrix),
			nullptr
		);

		if (ImGuizmo::IsUsing())
		{
			if (_gizmoOperation == GizmoOperation::rotate)
			{
				worldMatrix[3] = glm::vec4(lockedWorldPos, 1.0f);
			}

			Util::Decompose(
				glm::inverse(parentWorld) * worldMatrix,
				transformComp->position,
				transformComp->rotation,
				transformComp->scale
			);

			scene->SetAsDirty();
		}

		bool hovered = ImGuizmo::IsOver();

		ImGuizmo::PopID();

		return hovered;
	}

	void ScenePanel::PickEntity(GUIContext& ctx, const ImVec2& imageMin, const ImVec2& imageMax, bool gizmoHovered)
	{
		if (gizmoHovered || !ImGui::IsWindowHovered() || !ImGui::IsMouseClicked(ImGuiMouseButton_Left) || ImGui::IsMouseDown(ImGuiMouseButton_Right))
		{
			return;
		}

		ImVec2 mouse = ImGui::GetMousePos();
		if (mouse.x < imageMin.x || mouse.x >= imageMax.x || mouse.y < imageMin.y || mouse.y >= imageMax.y)
		{
			return;
		}

		auto pickingRT = seri::RenderingManager::GetPickingRT();
		int width = static_cast<int>(pickingRT->GetWidth());
		int height = static_cast<int>(pickingRT->GetHeight());

		int x = static_cast<int>((mouse.x - imageMin.x) / (imageMax.x - imageMin.x) * width);
		int y = static_cast<int>((imageMax.y - mouse.y) / (imageMax.y - imageMin.y) * height);

		int value = pickingRT->ReadPixel(0, std::clamp(x, 0, width - 1), std::clamp(y, 0, height - 1));

		auto entity = static_cast<entt::entity>(static_cast<uint32_t>(value));
		auto& registry = seri::scene::SceneManager::GetRegistry();

		auto* idComp = registry.valid(entity) ? registry.try_get<seri::component::IDComponent>(entity) : nullptr;
		if (idComp != nullptr)
		{
			ctx.selectedEntityId = idComp->id;
			ctx.inspectorType = InspectorType::entity;
			ctx.revealSelectedEntity = true;
		}
		else if (ctx.inspectorType == InspectorType::entity)
		{
			ctx.selectedEntityId = 0;
			ctx.inspectorType = InspectorType::none;
		}
	}

	uint64_t ScenePanel::ShowLightIcons(GUIContext& ctx, const ImVec2& imageMin, const ImVec2& imageMax)
	{
		auto camera = seri::Graphic::GetEditorCamera();
		glm::mat4 viewProj = camera->GetProjection() * camera->GetView();

		auto& registry = seri::scene::SceneManager::GetRegistry();

		ImDrawList* drawList = ImGui::GetWindowDrawList();
		drawList->PushClipRect(imageMin, imageMax, true);

		ImVec2 mouse = ImGui::GetMousePos();
		bool windowHovered = ImGui::IsWindowHovered();
		uint64_t hoveredId = 0;

		auto view = registry.view<seri::component::IDComponent, seri::component::TransformComponent>();
		for (auto entity : view)
		{
			auto& idComp = view.get<seri::component::IDComponent>(entity);
			auto& transform = view.get<seri::component::TransformComponent>(entity);
			if (!transform.isActiveInHierarchy)
			{
				continue;
			}

			LightIconType type;
			glm::vec3 color;
			if (auto* light = registry.try_get<seri::component::DirectionalLightComponent>(entity))
			{
				type = LightIconType::directional;
				color = light->color;
			}
			else if (auto* light = registry.try_get<seri::component::SpotLightComponent>(entity))
			{
				type = LightIconType::spot;
				color = light->color;
			}
			else if (auto* light = registry.try_get<seri::component::PointLightComponent>(entity))
			{
				type = LightIconType::point;
				color = light->color;
			}
			else
			{
				continue;
			}

			glm::vec4 clip = viewProj * glm::vec4(glm::vec3(transform.worldMatrix[3]), 1.0f);
			if (clip.w <= 0.01f)
			{
				continue;
			}

			glm::vec2 ndc = glm::vec2(clip) / clip.w;
			ImVec2 center{
				imageMin.x + (ndc.x * 0.5f + 0.5f) * (imageMax.x - imageMin.x),
				imageMin.y + (0.5f - ndc.y * 0.5f) * (imageMax.y - imageMin.y)
			};

			float dx = mouse.x - center.x;
			float dy = mouse.y - center.y;
			bool hovered = windowHovered &&
				mouse.x >= imageMin.x && mouse.x < imageMax.x && mouse.y >= imageMin.y && mouse.y < imageMax.y &&
				dx * dx + dy * dy <= kLightIconRadius * kLightIconRadius;
			if (hovered)
			{
				hoveredId = idComp.id;
			}

			bool selected = ctx.inspectorType == InspectorType::entity && ctx.selectedEntityId == idComp.id;

			DrawLightIcon(drawList, center, type, color, hovered || selected);
		}

		drawList->PopClipRect();

		return hoveredId;
	}

	void ScenePanel::DrawLightIcon(ImDrawList* drawList, const ImVec2& center, LightIconType type, const glm::vec3& color, bool highlighted)
	{
		ImU32 fill = ImGui::ColorConvertFloat4ToU32(ImVec4(color.r, color.g, color.b, 1.0f));
		ImU32 beam = ImGui::ColorConvertFloat4ToU32(ImVec4(color.r, color.g, color.b, 0.6f));

		drawList->AddCircleFilled(center, kLightIconRadius, IM_COL32(20, 20, 20, 150));
		if (highlighted)
		{
			drawList->AddCircle(center, kLightIconRadius, IM_COL32(255, 160, 40, 255), 0, 2.0f);
		}

		switch (type)
		{
			case LightIconType::directional:
				{
					drawList->AddCircleFilled(center, 4.0f, fill);
					for (int i = 0; i < 8; i++)
					{
						float angle = i * glm::quarter_pi<float>();
						float c = std::cos(angle);
						float s = std::sin(angle);
						drawList->AddLine(ImVec2(center.x + c * 6.0f, center.y + s * 6.0f), ImVec2(center.x + c * 9.0f, center.y + s * 9.0f), fill, 1.5f);
					}
				}
				break;
			case LightIconType::spot:
				{
					drawList->AddTriangleFilled(ImVec2(center.x, center.y - 5.0f), ImVec2(center.x - 6.5f, center.y + 7.5f), ImVec2(center.x + 6.5f, center.y + 7.5f), beam);
					drawList->AddCircleFilled(ImVec2(center.x, center.y - 5.5f), 3.5f, fill);
				}
				break;
			case LightIconType::point:
				{
					drawList->AddCircleFilled(ImVec2(center.x, center.y - 2.5f), 5.5f, fill);
					drawList->AddRectFilled(ImVec2(center.x - 3.0f, center.y + 3.5f), ImVec2(center.x + 3.0f, center.y + 5.0f), IM_COL32(170, 170, 170, 255));
					drawList->AddRectFilled(ImVec2(center.x - 3.0f, center.y + 6.0f), ImVec2(center.x + 3.0f, center.y + 7.5f), IM_COL32(170, 170, 170, 255));
				}
				break;
		}
	}
}
