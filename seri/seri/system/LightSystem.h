#pragma once

#include "seri/util/Util.h"
#include "seri/scene/SceneManager.h"
#include "seri/component/Components.h"
#include "seri/rendering/render/RenderingData.h"
#include "seri/rendering/render/RenderingManager.h"

namespace seri::system
{
	class LightSystem
	{
	public:
		static void Update();

		static void DrawDirectionalLightGizmo(entt::entity entity);

		static void DrawSpotLightGizmo(entt::entity entity);

		static void DrawPointLightGizmo(entt::entity entity);

	private:
		static void SetEnvironment(UniformBufferLight& outUBO);

		static glm::vec3 GetShadowCenter(const glm::vec3& lightDir, const glm::vec3& up, float orthoSize);

		static glm::vec3 GetForward(const glm::mat4& worldMatrix);

		static glm::vec3 GetPosition(const glm::mat4& worldMatrix);

		static glm::mat3 GetBasis(const glm::mat4& worldMatrix);

	};
}
