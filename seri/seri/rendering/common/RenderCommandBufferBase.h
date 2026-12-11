#pragma once

#include "seri/util/Util.h"
#include "seri/graphic/Graphic.h"
#include "seri/graphic/Material.h"
#include "seri/camera/CameraBase.h"
#include "seri/rendering/common/BufferBase.h"
#include "seri/rendering/common/FramebufferBase.h"
#include "seri/rendering/common/VertexArrayBase.h"
#include "seri/rendering/render/PipelineBase.h"
#include "seri/rendering/render/RenderingStats.h"

namespace seri
{
	class RenderCommandBufferBase
	{
	public:
		class RenderingManager;

		virtual ~RenderCommandBufferBase() = default;

		void Init();
		void Begin();
		void End();
		void Submit(RenderItem renderItem);
		void Submit(RenderCommand renderCommand);
		void SetState(const RenderState& state, bool force = false);
		void OnPassChanged(const RenderPass& renderPass);
		void Execute();

		virtual void Draw(DrawParams draw, const std::shared_ptr<VertexArrayBase>& vao) = 0;

		RenderingStats GetStats() { return _statsPrev; }

	protected:
		void DrawShadowItems(const RenderPass& pass, const glm::mat4& lightViewProj);

		bool IsCulled(const RenderItem& item, const Frustum& frustum);

		void InitPost();
		void RenderPost(const RenderPass& pass);

		void InitPicking();
		void RenderPicking(const RenderPass& pass);

		void InitOutline();
		void RenderOutline(const RenderPass& pass);

		static float GetViewDepth(const RenderItem& item, const glm::mat4& view);

		static const char* GetPassName(PassType type);

		std::vector<RenderCommand> _commands{};

		RenderState _statePrev{};
		RenderingStats _stats{};
		RenderingStats _statsPrev{};
		FrameGraph _frameGraph{};

		std::shared_ptr<Material> _postMaterial{ nullptr };
		std::shared_ptr<Material> _depthViewMaterial{ nullptr };
		std::shared_ptr<VertexArrayBase> _postVao{ nullptr };

		std::shared_ptr<Material> _pickingMaterial{ nullptr };
		std::shared_ptr<Material> _pickingSkinnedMaterial{ nullptr };

		std::shared_ptr<Material> _outlineMaterial{ nullptr };

	};
}
