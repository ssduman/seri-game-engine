#include "Seripch.h"
#include "LightSystem.h"

#include "seri/draw/DebugDraw.h"
#include "seri/graphic/Graphic.h"
#include "seri/camera/EditorCamera.h"
#include "seri/scene/Scene.h"

namespace seri::system
{
	void LightSystem::Update()
	{
		SERI_PROFILER_ZONE_SCOPED;

		const auto& registry = scene::SceneManager::GetRegistry();

		UniformBufferLight outUBO{};
		UniformBufferShadow shadowUBO{};

		auto dirView = registry.view<component::TransformComponent, component::DirectionalLightComponent>();
		for (auto entity : dirView)
		{
			if (outUBO.dirLightExist.x >= literals::kMaxDirLightCount)
			{
				break;
			}

			auto& transform = dirView.get<component::TransformComponent>(entity);
			auto& light = dirView.get<component::DirectionalLightComponent>(entity);

			if (!transform.isActiveInHierarchy)
			{
				continue;
			}

			outUBO.dirLightExist.x = 1;

			// light ubo
			UniformBufferDirectionalLight& dirLightUBO = outUBO.dirLight;
			dirLightUBO.direction = glm::vec4(GetForward(transform.worldMatrix), 0.0f);
			dirLightUBO.color = glm::vec4(light.color * light.intensity, 1.0f);

			// shadow ubo
			glm::vec3 lightDir = glm::normalize(glm::vec3(outUBO.dirLight.direction));
			glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);
			if (glm::abs(glm::dot(lightDir, up)) > 0.999f)
			{
				up = glm::vec3(1.0f, 0.0f, 0.0f);
			}

			const float orthoSize = 20.0f;
			const float nearPlane = 0.1f;
			const float farPlane = 200.0f;
			const float lightDist = 100.0f;

			glm::vec3 center = GetShadowCenter(lightDir, up, orthoSize);
			glm::vec3 lightPos = center - lightDir * lightDist;

			glm::mat4 lightView = glm::lookAt(lightPos, center, up);
			glm::mat4 lightProj = glm::ortho(-orthoSize, orthoSize, -orthoSize, orthoSize, nearPlane, farPlane);
			glm::mat4 lightViewProj = lightProj * lightView;

			shadowUBO.dirLightViewProj = lightViewProj;
			RenderingManager::SetDirShadowLightViewProj(lightViewProj);
		}

		RenderingManager::SetSpotShadowCount(0);

		auto spotView = registry.view<component::TransformComponent, component::SpotLightComponent>();
		for (auto entity : spotView)
		{
			if (outUBO.spotLightCount.x >= literals::kMaxSpotLightCount)
			{
				break;
			}

			auto& transform = spotView.get<component::TransformComponent>(entity);
			auto& light = spotView.get<component::SpotLightComponent>(entity);

			if (!transform.isActiveInHierarchy)
			{
				continue;
			}

			// light ubo
			UniformBufferSpotLight& spotLight = outUBO.spotLights[outUBO.spotLightCount.x++];
			spotLight.position = glm::vec4(GetPosition(transform.worldMatrix), glm::max(light.range, 0.01f));
			spotLight.direction = glm::vec4(GetForward(transform.worldMatrix), 0.0f);
			spotLight.color = glm::vec4(light.color * light.intensity, 1.0f);
			spotLight.params = glm::vec4(
				std::cos(glm::radians(light.innerAngle)),
				std::cos(glm::radians(light.outerAngle)),
				light.constant,
				light.linear
			);
			spotLight.params2 = glm::vec4(light.quadratic, -1.0f, 0.0f, 0.0f);

			// shadow ubo
			if (light.castShadow && shadowUBO.spotLightShadowCount.x < literals::kMaxSpotLightShadowCount)
			{
				glm::vec3 forward = GetForward(transform.worldMatrix);
				glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);
				if (glm::abs(glm::dot(forward, up)) > 0.999f)
				{
					up = glm::vec3(1.0f, 0.0f, 0.0f);
				}

				float farPlane = glm::max(light.range, 0.01f);
				float nearPlane = glm::min(0.1f, farPlane * 0.5f);
				float fov = glm::radians(light.outerAngle * 2.0f);

				glm::mat4 lightView = glm::lookAt(GetPosition(transform.worldMatrix), GetPosition(transform.worldMatrix) + forward, up);
				glm::mat4 lightProj = glm::perspective(fov, 1.0f, nearPlane, farPlane);
				glm::mat4 lightViewProj = lightProj * lightView;

				spotLight.params2.y = static_cast<float>(shadowUBO.spotLightShadowCount.x);

				shadowUBO.spotLightViewProj[shadowUBO.spotLightShadowCount.x] = lightViewProj;
				RenderingManager::SetSpotShadowLightViewProj(shadowUBO.spotLightShadowCount.x, lightViewProj);

				shadowUBO.spotLightShadowCount.x += 1;
				RenderingManager::SetSpotShadowCount(shadowUBO.spotLightShadowCount.x);
			}
		}

		RenderingManager::SetPointShadowCount(0);

		auto pointView = registry.view<component::TransformComponent, component::PointLightComponent>();
		for (auto entity : pointView)
		{
			if (outUBO.pointLightCount.x >= literals::kMaxPointLightCount)
			{
				break;
			}

			auto& transform = pointView.get<component::TransformComponent>(entity);
			auto& light = pointView.get<component::PointLightComponent>(entity);

			if (!transform.isActiveInHierarchy)
			{
				continue;
			}

			glm::vec3 position = GetPosition(transform.worldMatrix);

			UniformBufferPointLight& pointLightUBO = outUBO.pointLights[outUBO.pointLightCount.x++];
			pointLightUBO.position = glm::vec4(position, glm::max(light.range, 0.01f));
			pointLightUBO.color = glm::vec4(light.color * light.intensity, 1.0f);
			pointLightUBO.params = glm::vec4(light.constant, light.linear, light.quadratic, -1.0f);

			if (light.castShadow && shadowUBO.pointLightShadowCount.x < literals::kMaxPointLightShadowCount)
			{
				static const glm::vec3 directions[6] = {
					{  1.0f,  0.0f,  0.0f }, { -1.0f,  0.0f,  0.0f },
					{  0.0f,  1.0f,  0.0f }, {  0.0f, -1.0f,  0.0f },
					{  0.0f,  0.0f,  1.0f }, {  0.0f,  0.0f, -1.0f },
				};
				static const glm::vec3 ups[6] = {
					{  0.0f, -1.0f,  0.0f }, {  0.0f, -1.0f,  0.0f },
					{  0.0f,  0.0f,  1.0f }, {  0.0f,  0.0f, -1.0f },
					{  0.0f, -1.0f,  0.0f }, {  0.0f, -1.0f,  0.0f },
				};

				float farPlane = glm::max(light.range, 0.01f);
				float nearPlane = glm::min(0.1f, farPlane * 0.5f);

				int index = shadowUBO.pointLightShadowCount.x;
				glm::mat4 lightProj = glm::perspective(glm::radians(90.0f), 1.0f, nearPlane, farPlane);
				for (int face = 0; face < 6; face++)
				{
					glm::mat4 lightViewProj = lightProj * glm::lookAt(position, position + directions[face], ups[face]);
					shadowUBO.pointLightViewProj[index * 6 + face] = lightViewProj;
					RenderingManager::SetPointShadowLightViewProj(index, face, lightViewProj);
				}

				pointLightUBO.params.w = static_cast<float>(index);

				shadowUBO.pointLightShadowCount.x += 1;
				RenderingManager::SetPointShadowCount(shadowUBO.pointLightShadowCount.x);
			}
		}

		SetEnvironment(outUBO);

		RenderingManager::GetLightUBO()->SetData(&outUBO, sizeof(UniformBufferLight));
		RenderingManager::GetShadowUBO()->SetData(&shadowUBO, sizeof(UniformBufferShadow));
	}

	void LightSystem::DrawDirectionalLightGizmo(entt::entity entity)
	{
		auto& registry = scene::SceneManager::GetRegistry();

		auto* transform = registry.try_get<component::TransformComponent>(entity);
		auto* light = registry.try_get<component::DirectionalLightComponent>(entity);
		if (transform == nullptr || light == nullptr)
		{
			return;
		}

		const float radius = 0.25f;
		const float length = 1.5f;
		const float headSize = 0.2f;
		const int rayCount = 8;

		glm::mat3 basis = GetBasis(transform->worldMatrix);
		glm::vec3 position = GetPosition(transform->worldMatrix);
		glm::vec3 right = basis[0];
		glm::vec3 up = basis[1];
		glm::vec3 forward = GetForward(transform->worldMatrix);
		glm::vec4 color{ light->color, 1.0f };

		debug::DebugDraw::DrawCircle(position, forward, radius, color);

		for (int i = 0; i < rayCount; ++i)
		{
			float angle = i * 2.0f * glm::pi<float>() / rayCount;
			glm::vec3 offset = (right * std::cos(angle) + up * std::sin(angle)) * radius;
			debug::DebugDraw::DrawArrow(position + offset, position + offset + forward * length, color, headSize);
		}
	}

	void LightSystem::DrawSpotLightGizmo(entt::entity entity)
	{
		auto& registry = scene::SceneManager::GetRegistry();

		auto* transform = registry.try_get<component::TransformComponent>(entity);
		auto* light = registry.try_get<component::SpotLightComponent>(entity);
		if (transform == nullptr || light == nullptr)
		{
			return;
		}

		glm::vec3 position = GetPosition(transform->worldMatrix);
		glm::vec3 forward = GetForward(transform->worldMatrix);

		debug::DebugDraw::DrawCone(position, forward, light->outerAngle, light->range, glm::vec4{ light->color, 1.0f });
		debug::DebugDraw::DrawCone(position, forward, light->innerAngle, light->range, glm::vec4{ light->color, 0.35f });
	}

	void LightSystem::DrawPointLightGizmo(entt::entity entity)
	{
		auto& registry = scene::SceneManager::GetRegistry();

		auto* transform = registry.try_get<component::TransformComponent>(entity);
		auto* light = registry.try_get<component::PointLightComponent>(entity);
		if (transform == nullptr || light == nullptr)
		{
			return;
		}

		glm::vec3 position = GetPosition(transform->worldMatrix);

		debug::DebugDraw::DrawWireSphere(position, light->range, glm::vec4{ light->color, 1.0f });
	}

	void LightSystem::SetEnvironment(UniformBufferLight& outUBO)
	{
		auto scene = scene::SceneManager::GetActiveScene();
		if (!scene)
		{
			return;
		}

		const component::SceneComponent& sceneComponent = scene->GetSceneComponent();
		outUBO.ambient = glm::vec4{ sceneComponent.ambientColor * sceneComponent.ambientIntensity, 0.0f };

		if (sceneComponent.fogEnabled)
		{
			outUBO.fog = glm::vec4{ sceneComponent.fogColor, sceneComponent.fogDensity };
		}

		outUBO.exposure.x = sceneComponent.exposure;
	}

	glm::vec3 LightSystem::GetShadowCenter(const glm::vec3& lightDir, const glm::vec3& up, float orthoSize)
	{
		std::shared_ptr<CameraBase> camera = Graphic::GetEditorCamera();
		if (scene::SceneManager::GetState() != scene::SceneState::edit && Graphic::GetRuntimeCamera())
		{
			camera = Graphic::GetRuntimeCamera();
		}

		if (!camera)
		{
			return glm::vec3{ 0.0f };
		}

		glm::vec3 center = glm::vec3{ camera->GetPosition() } + camera->GetFront() * orthoSize * 0.5f;

		glm::mat4 lightRotation = glm::lookAt(glm::vec3{ 0.0f }, lightDir, up);
		glm::vec3 lightSpaceCenter = glm::vec3{ lightRotation * glm::vec4{ center, 1.0f } };

		float texelSize = orthoSize * 2.0f / static_cast<float>(RenderingManager::GetShadowRT()->GetWidth());
		lightSpaceCenter.x = glm::floor(lightSpaceCenter.x / texelSize) * texelSize;
		lightSpaceCenter.y = glm::floor(lightSpaceCenter.y / texelSize) * texelSize;

		return glm::vec3{ glm::inverse(lightRotation) * glm::vec4{ lightSpaceCenter, 1.0f } };
	}

	glm::mat3 LightSystem::GetBasis(const glm::mat4& worldMatrix)
	{
		glm::mat3 basis{ worldMatrix };
		basis[0] = glm::normalize(basis[0]);
		basis[1] = glm::normalize(basis[1]);
		basis[2] = glm::normalize(basis[2]);

		return basis;
	}

	glm::vec3 LightSystem::GetForward(const glm::mat4& worldMatrix)
	{
		return -glm::normalize(glm::vec3{ worldMatrix[2] });
	}

	glm::vec3 LightSystem::GetPosition(const glm::mat4& worldMatrix)
	{
		return glm::vec3{ worldMatrix[3] };
	}
}
