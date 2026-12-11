#pragma once

#include "seri/util/Util.h"
#include "seri/math/Bounds.h"
#include "seri/shader/ShaderBase.h"
#include "seri/graphic/Material.h"
#include "seri/rendering/render/RenderingUtil.h"
#include "seri/rendering/common/BufferBase.h"
#include "seri/rendering/common/VertexArrayBase.h"
#include "seri/profiling/Profiler.h"
#include "seri/rendering/common/FramebufferBase.h"

#include <entt/entt.hpp>

namespace seri
{
	enum class DataType
	{
		byte_type,
		ubyte_type,
		short_type,
		ushort_type,
		int_type,
		uint_type,
		float_type,
		double_type,
	};

	enum class Topology
	{
		point,
		line,
		line_loop,
		line_strip,
		triangle,
		triangle_strip,
		triangle_fan,
	};

	enum class DepthFunc
	{
		never,
		always,
		less,
		equal,
		l_equal,
		g_equal,
		greater,
		not_equal,
	};

	enum class StencilFunc
	{
		never,
		always,
		less,
		equal,
		l_equal,
		g_equal,
		greater,
		not_equal,
	};

	enum class StencilOp
	{
		keep,
		zero,
		replace,
		incr,
		incr_wrap,
		decr,
		decr_wrap,
		invert,
	};

	enum class CullFace
	{
		front,
		back,
		front_and_back,
	};

	enum class FrontFace
	{
		cw,
		ccw,
	};

	enum class PolygonMode
	{
		fill,
		line,
		point,
	};

	enum class BlendFactor
	{
		zero,
		one,
		src_color,
		one_minus_src_color,
		dst_color,
		one_minus_dst_color,
		src_alpha,
		one_minus_src_alpha,
		dst_alpha,
		one_minus_dst_alpha,
		constant_color,
		one_minus_constant_color,
		constant_alpha,
		one_minus_constant_alpha,
		src_alpha_saturate,
	};

	enum class DrawMode
	{
		arrays,
		elements,
		elements_instanced,
	};

	enum class PassType
	{
		shadow,
		skybox,
		opaque,
		transparent,
		debug,
		ui,
		post,
		picking,
		outline,
	};

	struct RenderState
	{
		bool depthTestEnabled{ true };
		bool depthWriteEnabled{ true };
		DepthFunc depthFunc{ DepthFunc::less };

		bool stencilTestEnabled{ false };
		StencilFunc stencilFunc{ StencilFunc::always };
		int32_t stencilRef{ 0 };
		uint32_t stencilMask{ 0xFF };
		uint32_t stencilMaskAND{ 0xFF };
		StencilOp stencilSfail{ StencilOp::keep };
		StencilOp stencilDPfail{ StencilOp::keep };
		StencilOp stencilDPpass{ StencilOp::keep };

		bool cullFaceEnabled{ false };
		CullFace cullFace{ CullFace::back };
		FrontFace frontFace{ FrontFace::ccw };

		bool blendEnabled{ true };
		BlendFactor blendFactorSrc{ BlendFactor::src_alpha };
		BlendFactor blendFactorDst{ BlendFactor::one_minus_src_alpha };

		float lineWidth{ 1.0f };
		float pointSize{ 1.0f };

		static bool IsBlendChanged(const RenderState& a, const RenderState& b)
		{
			return a.blendEnabled != b.blendEnabled
				|| a.blendFactorSrc != b.blendFactorSrc
				|| a.blendFactorDst != b.blendFactorDst;
		}

		static bool IsFrontFaceChanged(const RenderState& a, const RenderState& b)
		{
			return a.frontFace != b.frontFace;
		}

		static bool IsCullFaceChanged(const RenderState& a, const RenderState& b)
		{
			return a.cullFaceEnabled != b.cullFaceEnabled
				|| a.cullFace != b.cullFace;
		}

		static bool IsDepthFuncChanged(const RenderState& a, const RenderState& b)
		{
			return a.depthTestEnabled != b.depthTestEnabled
				|| a.depthFunc != b.depthFunc;
		}

		static bool IsDepthWriteChanged(const RenderState& a, const RenderState& b)
		{
			return a.depthWriteEnabled != b.depthWriteEnabled;
		}

		static bool IsStencilFuncChanged(const RenderState& a, const RenderState& b)
		{
			return a.stencilTestEnabled != b.stencilTestEnabled
				|| a.stencilFunc != b.stencilFunc
				|| a.stencilRef != b.stencilRef
				|| a.stencilMaskAND != b.stencilMaskAND;
		}

		static bool IsStencilOpChanged(const RenderState& a, const RenderState& b)
		{
			return a.stencilSfail != b.stencilSfail
				|| a.stencilDPfail != b.stencilDPfail
				|| a.stencilDPpass != b.stencilDPpass;
		}

		static bool IsStencilMaskChanged(const RenderState& a, const RenderState& b)
		{
			return a.stencilMask != b.stencilMask;
		}

		static bool IsLineWidthChanged(const RenderState& a, const RenderState& b)
		{
			return a.lineWidth != b.lineWidth;
		}

		static bool IsPointSizeChanged(const RenderState& a, const RenderState& b)
		{
			return a.pointSize != b.pointSize;
		}
	};

	struct PassDesc
	{
		PassType type{ PassType::opaque };

		bool clearDepth{ true };
		float clearDepthValue{ 1.0f };

		bool clearStencil{ true };
		int clearStencilValue{ 0 };

		bool clearColor{ true };
		glm::vec4 clearColorValue{ 0.2f, 0.2f, 0.2f, 1.0f };

		bool useViewport{ false };
		int vx{ 0 };
		int vy{ 0 };
		int vw{ 0 };
		int vh{ 0 };

		std::shared_ptr<CameraBase> camera{ nullptr };

		std::shared_ptr<FramebufferBase> rt{ nullptr };
		std::shared_ptr<FramebufferBase> source{ nullptr };
	};

	struct DrawParams
	{
		uint32_t count{ 0 };
		uint32_t instanceCount{ 0 };
		DrawMode mode{ DrawMode::elements };
		Topology topology{ Topology::triangle };
		DataType dataType{ DataType::uint_type };
		const void* indices{ nullptr };
	};

	struct RenderCommand
	{
		std::string name;
		bool noop{ false };

		RenderState state;
		DrawParams draw;

		std::shared_ptr<CameraBase> camera{ nullptr };
		std::shared_ptr<Material> material{ nullptr };
		std::shared_ptr<VertexArrayBase> vao{ nullptr };
		std::shared_ptr<FramebufferBase> rt{ nullptr };

		glm::mat4 model{ 1.0f };
	};

	struct RenderItem
	{
		PassType type;
		std::string name;

		RenderState state;
		DrawParams draw;

		std::shared_ptr<Material> material;
		std::shared_ptr<VertexArrayBase> vao;

		glm::mat4 model{ 1.0f };
		std::vector<glm::mat4> bones{};

		int sortOrder{ 0 };

		entt::entity entity{ entt::null };

		bool hasBounds{ false };
		AABB bounds{};
	};

	struct RenderPass
	{
		PassDesc desc;
		std::vector<RenderItem> items{};
	};

	class FrameGraph
	{
	public:
		void AddPass(RenderPass pass)
		{
			passes.emplace_back(std::move(pass));
		}

		void AddItem(RenderItem item)
		{
			SERI_PROFILER_ZONE_SCOPED;

			bool pickable =
				item.entity != entt::null &&
				(item.type == PassType::opaque || item.type == PassType::transparent);

			for (auto& pass : passes)
			{
				if (pass.desc.type == item.type || (pass.desc.type == PassType::picking && pickable))
				{
					pass.items.emplace_back(item);
				}
			}
		}

		void Clear()
		{
			passes.clear();
		}

		std::vector<RenderPass> passes{};

	};
}
