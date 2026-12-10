#pragma once

#include "seri/core/Seri.h"
#include "seri/core/TimeWrapper.h"
#include "seri/core/Application.h"
#include "seri/job/JobSystem.h"
#include "seri/graphic/Graphic.h"
#include "seri/asset/AssetManager.h"
#include "seri/input/InputManager.h"
#include "seri/sound/SoundManager.h"
#include "seri/scene/SceneManager.h"
#include "seri/shader/ShaderLibrary.h"
#include "seri/rendering/render/RenderingManager.h"
#include "seri/texture/Skybox.h"
#include "seri/camera/EditorCamera.h"
#include "seri/event/EventManager.h"
#include "seri/event/EventDispatcher.h"
#include "seri/script/lua/LuaScriptManager.h"
#include "seri/script/system/SystemScriptManager.h"
#include "seri/system/LightSystem.h"
#include "seri/system/CameraSystem.h"
#include "seri/system/TransformSystem.h"
#include "seri/system/MeshRendererSystem.h"
#include "seri/system/AudioSystem.h"
#include "seri/system/UISystem.h"
#include "seri/system/SpriteRendererSystem.h"
#include "seri/system/TextRendererSystem.h"
#include "seri/system/AnimatorSystem.h"
#include "seri/system/SkinnedMeshRendererSystem.h"
#include "seri/system/ScriptSystem.h"
#include "seri/system/PhysicsSystem.h"
#include "seri/draw/DebugDraw.h"
#include "seri/logging/Logger.h"

namespace seri
{
	class CoreLayer : public LayerBase
	{
	public:
		CoreLayer() : LayerBase("CoreLayer")
		{
			srand(static_cast<unsigned int>(time(0)));

			JobSystem::Init();
			asset::AssetManager::Init();
			TimeWrapper::Init();
			Application::Init();
			Graphic::Init();
			sound::SoundManager::Init();
			scene::SceneManager::Init();
			asset::AssetManager::StartAssetWatcher();
			script::SystemScriptManager::Init();
			script::LuaScriptManager::Init();
			system::ScriptSystem::Init();
			system::PhysicsSystem::Init();
			debug::DebugDraw::Init();
			profiling::Profiler::Init();

			event::EventManager::Subscribe<event::WindowResizeEventData>(
				[](const event::WindowResizeEventData& data) -> bool
				{
					RenderingManager::SetViewport(0, 0, data.width, data.height);

					auto editorRT = RenderingManager::GetEditorRT();
					editorRT->Resize(data.width, data.height);

					event::WindowResizeEventData editorRTData{
						static_cast<int>(editorRT->GetWidth()),
						static_cast<int>(editorRT->GetHeight())
					};

					Graphic::GetCameraUI()->OnWindowResizeEvent(editorRTData);
					Graphic::GetEditorCamera()->OnWindowResizeEvent(editorRTData);

					return false;
				}
			);

			CameraProperties cameraPropertiesUI;
			cameraPropertiesUI.width = static_cast<float>(RenderingManager::GetEditorRT()->GetWidth());
			cameraPropertiesUI.height = static_cast<float>(RenderingManager::GetEditorRT()->GetHeight());
			cameraPropertiesUI.isOrtho = true;
			cameraPropertiesUI.aspect = RenderingManager::GetEditorRT()->GetAspectRatio();
			cameraPropertiesUI.position = { 0.0f, 0.0f, 10.0f };
			auto cameraUI = std::make_shared<EditorCamera>(cameraPropertiesUI);
			cameraUI->Init();

			CameraProperties cameraPropertiesEditor;
			cameraPropertiesEditor.width = static_cast<float>(RenderingManager::GetEditorRT()->GetWidth());
			cameraPropertiesEditor.height = static_cast<float>(RenderingManager::GetEditorRT()->GetHeight());
			cameraPropertiesEditor.isOrtho = false;
			cameraPropertiesEditor.aspect = RenderingManager::GetEditorRT()->GetAspectRatio();
			cameraPropertiesEditor.position = { -3.8f, 2.0f, 0.8f };
			cameraPropertiesEditor.rotation = Util::ToQuaternion({ -20.0f, -60.0f, 0.0f });
			auto cameraEditor = std::make_shared<EditorCamera>(cameraPropertiesEditor);
			cameraEditor->Init();

			Graphic::SetCameraUI(cameraUI);
			Graphic::SetEditorCamera(cameraEditor);

			RenderingManager::Init();
		}

		~CoreLayer() override
		{
			system::ScriptSystem::Reset();
			system::PhysicsSystem::Shutdown();
			JobSystem::Shutdown();
		}

		void OnPreUpdate() override
		{
			Application::SetFrameBegin();

			TimeWrapper::UpdateTime(WindowManager::GetTime());

			RenderingManager::Begin();

			RenderingManager::GetEditorRT()->Bind();
			RenderingManager::ClearColor();
			RenderingManager::Clear();

			if (RenderingManager::GetGameViewVisible())
			{
				RenderingManager::GetGameRT()->Bind();
				RenderingManager::ClearColor();
				RenderingManager::Clear();
			}

			const component::SceneComponent& sceneComponent = scene::SceneManager::GetActiveScene()->GetSceneComponent();
			RenderingManager::SetPostProcessSettings(sceneComponent.postProcess);

			glm::vec3 backgroundColor = sceneComponent.backgroundColor;
			RenderingManager::ClearColor(backgroundColor.r, backgroundColor.g, backgroundColor.b, 1.0f);

			RenderingManager::GetEditorSceneRT()->Bind();
			RenderingManager::Clear();

			if (RenderingManager::GetGameViewVisible())
			{
				RenderingManager::GetGameSceneRT()->Bind();
				RenderingManager::Clear();
			}

			RenderingManager::GetMainRT()->Bind();
			RenderingManager::ClearColor();
			RenderingManager::Clear();

			Graphic::GetCameraUI()->Update();
			Graphic::GetEditorCamera()->Update();
		}

		void OnUpdate() override
		{
			float deltaTime = TimeWrapper::GetDeltaTime();
			float fixedDeltaTime = TimeWrapper::GetFixedDeltaTime();

			Application::Update();
			asset::AssetManager::Update();
			scene::SceneManager::Update();
			script::LuaScriptManager::Update();

			system::ScriptSystem::Sync();

			bool isPlaying = scene::SceneManager::GetState() == scene::SceneState::play;

			if (isPlaying)
			{
				system::PhysicsSystem::Sync();

				while (TimeWrapper::TickFixedStep())
				{
					system::ScriptSystem::FixedUpdate(fixedDeltaTime);
					system::PhysicsSystem::Update(fixedDeltaTime);
				}

				system::ScriptSystem::Update(deltaTime);
				system::ScriptSystem::LateUpdate(deltaTime);
			}
			else
			{
				TimeWrapper::ResetFixedStep();
			}

			scene::SceneManager::FlushDestroyed();

			system::TransformSystem::Update();
			system::UISystem::Update();
			system::CameraSystem::Update();
			system::LightSystem::Update();

			if (isPlaying)
			{
				system::AnimatorSystem::Update();
			}

			system::MeshRendererSystem::Update();
			system::SkinnedMeshRendererSystem::Update();
			system::AudioSystem::Update();
			system::SpriteRendererSystem::Update();
			system::TextRendererSystem::Update();

			debug::DebugDraw::Render(Graphic::GetActiveCamera());
			debug::DebugDraw::RenderUI(Graphic::GetCameraUI());
			debug::DebugDraw::EndFrame();
		}

		void OnRender() override
		{
			RenderingManager::Execute();

			RenderingManager::End();
		}

		void OnPostUpdate() override
		{
			InputManager::Reset();

			WindowManager::PollEvents();
			WindowManager::SwapBuffers();

			Application::SetFrameEnd();

			Application::WaitForTargetFrameRate();
		}

	};
}
