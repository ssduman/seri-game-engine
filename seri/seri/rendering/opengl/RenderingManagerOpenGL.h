#pragma once

#include "seri/rendering/common/RenderingManagerBase.h"

#include <glad/gl.h>

#include <utility>
#include <stdexcept>

namespace seri
{
	class RenderingManagerOpenGL : public RenderingManagerBase
	{
	public:
		RenderingManagerOpenGL() = default;

		~RenderingManagerOpenGL() override
		{
			LIB_LOGGER(info, rendering) << "opengl rendering manager destroyed";
		}

		void Init(std::unique_ptr<WindowManagerBase>& windowManager, RenderingProperties renderingProperties) override
		{
			if (_initialized)
			{
				throw std::runtime_error("[rendering] opengl rendering manager is already initialized");
			}

			_renderingProperties = renderingProperties;

			windowManager->SetOpenGLHints();
			windowManager->SetOpenGLContext();
			LoadGlad(windowManager);
			SetOpenGLOptions();
			LogOpenGLInfo();
			EnableOpenGLDebugOutput();

			// ubo
			{
				lightUBO = UniformBufferBase::Create(sizeof(UniformBufferLight), UniformBinding::light);
				cameraUBO = UniformBufferBase::Create(sizeof(UniformBufferCamera), UniformBinding::camera);
				shadowUBO = UniformBufferBase::Create(sizeof(UniformBufferShadow), UniformBinding::shadow);
			}

			// rt
			{
				mainRT = FramebufferBase::Create();

				TextureDesc textureDescColor{};
				textureDescColor.format = TextureFormat::rgba__rgba8ubyte;
				textureDescColor.wrapS = TextureWrap::clamp_to_edge;
				textureDescColor.wrapR = TextureWrap::clamp_to_edge;
				textureDescColor.wrapT = TextureWrap::clamp_to_edge;
				textureDescColor.magFilter = TextureMagFilter::linear;
				textureDescColor.minFilter = TextureMinFilter::linear;

				TextureDesc textureDescDepth{};
				textureDescDepth.format = TextureFormat::depth_stencil__depth24_stencil8;
				textureDescDepth.wrapS = TextureWrap::clamp_to_edge;
				textureDescDepth.wrapR = TextureWrap::clamp_to_edge;
				textureDescDepth.wrapT = TextureWrap::clamp_to_edge;
				textureDescDepth.magFilter = TextureMagFilter::linear;
				textureDescDepth.minFilter = TextureMinFilter::linear;

				FramebufferDesc framebufferDesc{};
				framebufferDesc.width = 1280;
				framebufferDesc.height = 720;
				framebufferDesc.AddAttachments({ textureDescColor, textureDescDepth });

				editorRT = FramebufferBase::Create(framebufferDesc);

				FramebufferDesc gameFramebufferDesc{};
				gameFramebufferDesc.width = 1280;
				gameFramebufferDesc.height = 720;
				gameFramebufferDesc.fixedAspectRatio = false;
				gameFramebufferDesc.AddAttachments({ textureDescColor, textureDescDepth });

				gameRT = FramebufferBase::Create(gameFramebufferDesc);

				FramebufferDesc sceneFramebufferDesc{};
				sceneFramebufferDesc.width = 1280;
				sceneFramebufferDesc.height = 720;
				sceneFramebufferDesc.fixedAspectRatio = false;
				sceneFramebufferDesc.AddAttachments({ textureDescColor, textureDescDepth });

				editorSceneRT = FramebufferBase::Create(sceneFramebufferDesc);
				gameSceneRT = FramebufferBase::Create(sceneFramebufferDesc);

				TextureDesc textureDescPicking{};
				textureDescPicking.format = TextureFormat::red__red32int;
				textureDescPicking.wrapS = TextureWrap::clamp_to_edge;
				textureDescPicking.wrapR = TextureWrap::clamp_to_edge;
				textureDescPicking.wrapT = TextureWrap::clamp_to_edge;
				textureDescPicking.magFilter = TextureMagFilter::nearest;
				textureDescPicking.minFilter = TextureMinFilter::nearest;

				TextureDesc textureDescPickingDepth{};
				textureDescPickingDepth.format = TextureFormat::depth__depth24;
				textureDescPickingDepth.wrapS = TextureWrap::clamp_to_edge;
				textureDescPickingDepth.wrapR = TextureWrap::clamp_to_edge;
				textureDescPickingDepth.wrapT = TextureWrap::clamp_to_edge;
				textureDescPickingDepth.magFilter = TextureMagFilter::nearest;
				textureDescPickingDepth.minFilter = TextureMinFilter::nearest;

				FramebufferDesc pickingFramebufferDesc{};
				pickingFramebufferDesc.width = 1280;
				pickingFramebufferDesc.height = 720;
				pickingFramebufferDesc.fixedAspectRatio = false;
				pickingFramebufferDesc.AddAttachments({ textureDescPicking, textureDescPickingDepth });

				pickingRT = FramebufferBase::Create(pickingFramebufferDesc);
			}

			// shadow
			{
				TextureDesc textureDescShadow{};
				textureDescShadow.format = TextureFormat::depth__depth32float;
				textureDescShadow.wrapS = TextureWrap::clamp_to_border;
				textureDescShadow.wrapT = TextureWrap::clamp_to_border;
				textureDescShadow.magFilter = TextureMagFilter::linear;
				textureDescShadow.minFilter = TextureMinFilter::linear;
				textureDescShadow.compareMode = TextureCompareMode::ref_to_texture;
				textureDescShadow.compareFunc = TextureCompareFunc::l_equal;
				textureDescShadow.borderColor = glm::vec4{ 1.0f, 1.0f, 1.0f, 1.0f };

				FramebufferDesc framebufferDesc{};
				framebufferDesc.width = 2048;
				framebufferDesc.height = 2048;
				framebufferDesc.AddAttachments({ textureDescShadow });

				shadowRT = FramebufferBase::Create(framebufferDesc);
			}

			// spot light shadows
			{
				TextureDesc textureDescShadow{};
				textureDescShadow.format = TextureFormat::depth__depth32float;
				textureDescShadow.wrapS = TextureWrap::clamp_to_border;
				textureDescShadow.wrapT = TextureWrap::clamp_to_border;
				textureDescShadow.magFilter = TextureMagFilter::linear;
				textureDescShadow.minFilter = TextureMinFilter::linear;
				textureDescShadow.compareMode = TextureCompareMode::ref_to_texture;
				textureDescShadow.compareFunc = TextureCompareFunc::l_equal;
				textureDescShadow.borderColor = glm::vec4{ 1.0f, 1.0f, 1.0f, 1.0f };

				for (int i = 0; i < literals::kMaxSpotLightShadowCount; i++)
				{
					FramebufferDesc framebufferDesc{};
					framebufferDesc.width = 1024;
					framebufferDesc.height = 1024;
					framebufferDesc.AddAttachments({ textureDescShadow });
					spotShadowRTs[i] = FramebufferBase::Create(framebufferDesc);
				}
			}

			// point light shadows, 6 cube faces in a 3x2 atlas
			{
				TextureDesc textureDescShadow{};
				textureDescShadow.format = TextureFormat::depth__depth32float;
				textureDescShadow.wrapS = TextureWrap::clamp_to_edge;
				textureDescShadow.wrapT = TextureWrap::clamp_to_edge;
				textureDescShadow.magFilter = TextureMagFilter::linear;
				textureDescShadow.minFilter = TextureMinFilter::linear;
				textureDescShadow.compareMode = TextureCompareMode::ref_to_texture;
				textureDescShadow.compareFunc = TextureCompareFunc::l_equal;

				for (int i = 0; i < literals::kMaxPointLightShadowCount; i++)
				{
					FramebufferDesc framebufferDesc{};
					framebufferDesc.width = 1024 * 3;
					framebufferDesc.height = 1024 * 2;
					framebufferDesc.AddAttachments({ textureDescShadow });
					pointShadowRTs[i] = FramebufferBase::Create(framebufferDesc);
				}
			}

			_initialized = true;

			LIB_LOGGER(info, rendering) << "opengl rendering manager successfully";
		}

		void SetViewport(int x, int y, int width, int height) override
		{
			glViewport(x, y, width, height);
		}

		void Clear() override
		{
			glClearStencil(0);
			glClearDepth(1.0f);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
		}

		void ClearColor(float red = 0.2f, float green = 0.2f, float blue = 0.2f, float alpha = 1.0f) override
		{
			glClearColor(red, green, blue, alpha);
		}

		void SetPointSize(float size) override
		{
			glPointSize(size);
		}

		void SetLineWidth(float width) override
		{
			glLineWidth(width);
		}

		void SetBlend(bool enabled, BlendFactor srcFactor, BlendFactor dstFactor) override
		{
			if (enabled)
			{
				glEnable(GL_BLEND);
				glBlendFunc(GetBlendFactor(srcFactor), GetBlendFactor(dstFactor));
			}
			else
			{
				glDisable(GL_BLEND);
			}
		}

		void SetDepthFunc(bool enabled, DepthFunc depthFunc) override
		{
			if (enabled)
			{
				glEnable(GL_DEPTH_TEST);
				glDepthFunc(GetDepthFunc(depthFunc));
			}
			else
			{
				glDisable(GL_DEPTH_TEST);
			}
		}

		void SetDepthWrite(bool enabled) override
		{
			if (enabled)
			{
				glDepthMask(GL_TRUE);
			}
			else
			{
				glDepthMask(GL_FALSE);
			}
		}

		void SetStencilFunc(bool enabled, StencilFunc stencilFunc, int32_t ref, uint32_t mask) override
		{
			if (enabled)
			{
				glEnable(GL_STENCIL_TEST);
				glStencilFunc(GetStencilFunc(stencilFunc), ref, mask);
			}
			else
			{
				glDisable(GL_STENCIL_TEST);
			}
		}

		void SetStencilOp(StencilOp sfail, StencilOp dpfail, StencilOp dppass) override
		{
			glStencilOp(GetStencilOp(sfail), GetStencilOp(dpfail), GetStencilOp(dppass));
		}

		void SetStencilMask(uint32_t mask) override
		{
			glStencilMask(mask);
		}

		void SetCullFace(bool enabled, CullFace cullFace) override
		{
			if (enabled)
			{
				glEnable(GL_CULL_FACE);
				glCullFace(GetCullFace(cullFace));
			}
			else
			{
				glDisable(GL_CULL_FACE);
			}
		}

		void SetFrontFace(FrontFace frontFace) override
		{
			glFrontFace(GetFrontFace(frontFace));
		}

		void SetPolygonMode(PolygonMode polygonMode) override
		{
			glPolygonMode(GL_FRONT_AND_BACK, GetPolygonMode(polygonMode));
		}

		void SetScissor(bool enabled, int x = 0, int y = 0, int width = 0, int height = 0) override
		{
			if (enabled)
			{
				glEnable(GL_SCISSOR_TEST);
				glScissor(x, y, width, height);
			}
			else
			{
				glDisable(GL_SCISSOR_TEST);
			}
		}

	protected:
		void LoadGlad(std::unique_ptr<WindowManagerBase>& windowManager)
		{
			int version = gladLoadGL(reinterpret_cast<GLADloadfunc>(windowManager->GetOpenGLProcAddress()));
			if (version == 0)
			{
				throw std::runtime_error("[rendering] glad load error");
			}

			LIB_LOGGER(info, rendering) << "glad generator version: " << GLAD_GENERATOR_VERSION;
			LIB_LOGGER(info, rendering) << "loaded opengl: " << GLAD_VERSION_MAJOR(version) << "." << GLAD_VERSION_MINOR(version);
		}

		void SetOpenGLOptions()
		{
			glEnable(GL_DEPTH_TEST);
			glDepthMask(GL_TRUE);

			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

			glEnable(GL_STENCIL_TEST);

			//glEnable(GL_FRAMEBUFFER_SRGB);
		}

		void LogOpenGLInfo()
		{
			LIB_LOGGER(info, rendering) << "vendor: " << GetGLString(GL_VENDOR);
			LIB_LOGGER(info, rendering) << "version: " << GetGLString(GL_VERSION);
			LIB_LOGGER(info, rendering) << "renderer: " << GetGLString(GL_RENDERER);
			LIB_LOGGER(info, rendering) << "shading language version: " << GetGLString(GL_SHADING_LANGUAGE_VERSION);
			LIB_LOGGER(info, rendering) << "debug context: " << (IsDebugContext() ? "true" : "false");
		}

		bool IsDebugContext()
		{
			GLint contextFlags = 0;
			glGetIntegerv(GL_CONTEXT_FLAGS, &contextFlags);
			return (contextFlags & GL_CONTEXT_FLAG_DEBUG_BIT) != 0;
		}

		void CheckOpenGLError()
		{
			GLenum err;
			while ((err = glGetError()) != GL_NO_ERROR)
			{
				LIB_LOGGER(error, rendering) << "gl error occurred: " << err;
			}
		}

		void EnableOpenGLDebugOutput()
		{
			static const auto getDebugSourceString = [](GLenum source)
				{
					if (source == GL_DEBUG_SOURCE_API)
					{
						return "Calls to the OpenGL API";
					}
					if (source == GL_DEBUG_SOURCE_WINDOW_SYSTEM)
					{
						return "Calls to a window-system API";
					}
					if (source == GL_DEBUG_SOURCE_SHADER_COMPILER)
					{
						return "A compiler for a shading language";
					}
					if (source == GL_DEBUG_SOURCE_THIRD_PARTY)
					{
						return "An application associated with OpenGL";
					}
					if (source == GL_DEBUG_SOURCE_APPLICATION)
					{
						return "Generated by the user of this application";
					}
					if (source == GL_DEBUG_SOURCE_OTHER)
					{
						return "Some source that isn't one of these";
					}

					return "Unknown source";
				};

			static const auto getDebugTypeString = [](GLenum type)
				{
					if (type == GL_DEBUG_TYPE_ERROR)
					{
						return "An error, typically from the API";
					}
					if (type == GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR)
					{
						return "Some behavior marked deprecated has been used";
					}
					if (type == GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR)
					{
						return "Something has invoked undefined behavior";
					}
					if (type == GL_DEBUG_TYPE_PORTABILITY)
					{
						return "Some functionality the user relies upon is not portable";
					}
					if (type == GL_DEBUG_TYPE_PERFORMANCE)
					{
						return "Code has triggered possible performance issues";
					}
					if (type == GL_DEBUG_TYPE_MARKER)
					{
						return "Command stream annotation";
					}
					if (type == GL_DEBUG_TYPE_PUSH_GROUP)
					{
						return "Group pushing";
					}
					if (type == GL_DEBUG_TYPE_POP_GROUP)
					{
						return "Group popping";
					}
					if (type == GL_DEBUG_TYPE_OTHER)
					{
						return "Some type that isn't one of these";
					}

					return "Unknown type";
				};

			static const auto getDebugSeverityString = [](GLenum severity)
				{
					if (severity == GL_DEBUG_SEVERITY_HIGH)
					{
						return "All OpenGL Errors, shader compilation / linking errors, or highly - dangerous undefined behavior";
					}
					else if (severity == GL_DEBUG_SEVERITY_MEDIUM)
					{
						return "Major performance warnings, shader compilation / linking warnings, or the use of deprecated functionality";
					}
					else if (severity == GL_DEBUG_SEVERITY_LOW)
					{
						return "Redundant state change performance warning, or unimportant undefined behavior";
					}
					else if (severity == GL_DEBUG_SEVERITY_NOTIFICATION)
					{
						return "Anything that isn't an error or performance issue";
					}

					return "Unknown source";
				};

			glEnable(GL_DEBUG_OUTPUT);
			if (IsDebugContext())
			{
				glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
			}
			glDebugMessageCallback(
				[](GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void* userParam)
				{
					if (severity == GL_DEBUG_SEVERITY_NOTIFICATION)
					{
						return;
					}

					if (type == GL_DEBUG_TYPE_ERROR)
					{
						LIB_LOGGER(error, rendering) << "gl error, id: " << id << ", message: " << message;
						return;
					}

					if (type == GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR)
					{
						LIB_LOGGER(warning, rendering) << "gl undefined behavior, id: " << id << ", message: " << message;
						return;
					}

					LIB_LOGGER(verbose, rendering) << "gl debug message:" << "\n"
						<< "severity: " << getDebugSeverityString(severity) << "\n"
						<< "type: " << getDebugTypeString(type) << "\n"
						<< "source: " << getDebugSourceString(source) << "\n"
						<< "id: " << id << "\n"
						<< "message: " << message << "\n";
				},
				nullptr
			);
		}

		void DisableOpenGLDebugOutput()
		{
			glDisable(GL_DEBUG_OUTPUT);
		}

		GLenum GetCullFace(CullFace cullFace)
		{
			switch (cullFace)
			{
				case CullFace::front: return GL_FRONT;
				case CullFace::back: return GL_BACK;
				case CullFace::front_and_back: return GL_FRONT_AND_BACK;
			}
			return GL_BACK;
		}

		GLenum GetFrontFace(FrontFace frontFace)
		{
			switch (frontFace)
			{
				case FrontFace::cw: return GL_CW;
				case FrontFace::ccw: return GL_CCW;
			}
			return GL_CCW;
		}

		GLenum GetPolygonMode(PolygonMode polygonMode)
		{
			switch (polygonMode)
			{
				case PolygonMode::fill: return GL_FILL;
				case PolygonMode::line: return GL_LINE;
				case PolygonMode::point: return GL_POINT;
			}
			return GL_FILL;
		}

		GLenum GetDepthFunc(DepthFunc depthFunc)
		{
			switch (depthFunc)
			{
				case DepthFunc::never: return GL_NEVER;
				case DepthFunc::always: return GL_ALWAYS;
				case DepthFunc::less: return GL_LESS;
				case DepthFunc::equal: return GL_EQUAL;
				case DepthFunc::l_equal: return GL_LEQUAL;
				case DepthFunc::g_equal: return GL_GEQUAL;
				case DepthFunc::greater: return GL_GREATER;
				case DepthFunc::not_equal: return GL_NOTEQUAL;
			}
			return GL_LESS;
		}

		GLenum GetStencilFunc(StencilFunc stencilFunc)
		{
			switch (stencilFunc)
			{
				case StencilFunc::never: return GL_NEVER;
				case StencilFunc::always: return GL_ALWAYS;
				case StencilFunc::less: return GL_LESS;
				case StencilFunc::equal: return GL_EQUAL;
				case StencilFunc::l_equal: return GL_LEQUAL;
				case StencilFunc::g_equal: return GL_GEQUAL;
				case StencilFunc::greater: return GL_GREATER;
				case StencilFunc::not_equal: return GL_NOTEQUAL;
			}
			return GL_ALWAYS;
		}

		GLenum GetStencilOp(StencilOp stencilOp)
		{
			switch (stencilOp)
			{
				case StencilOp::keep: return GL_KEEP;
				case StencilOp::zero: return GL_ZERO;
				case StencilOp::replace: return GL_REPLACE;
				case StencilOp::incr: return GL_INCR;
				case StencilOp::incr_wrap: return GL_INCR_WRAP;
				case StencilOp::decr: return GL_DECR;
				case StencilOp::decr_wrap: return GL_DECR_WRAP;
				case StencilOp::invert: return GL_INVERT;
			}
			return GL_KEEP;
		}

		GLenum GetBlendFactor(BlendFactor factor)
		{
			switch (factor)
			{
				case BlendFactor::zero: return GL_ZERO;
				case BlendFactor::one: return GL_ONE;
				case BlendFactor::src_color: return GL_SRC_COLOR;
				case BlendFactor::one_minus_src_color: return GL_ONE_MINUS_SRC_COLOR;
				case BlendFactor::dst_color: return GL_DST_COLOR;
				case BlendFactor::one_minus_dst_color: return GL_ONE_MINUS_DST_COLOR;
				case BlendFactor::src_alpha: return GL_SRC_ALPHA;
				case BlendFactor::one_minus_src_alpha: return GL_ONE_MINUS_SRC_ALPHA;
				case BlendFactor::dst_alpha: return GL_DST_ALPHA;
				case BlendFactor::one_minus_dst_alpha: return GL_ONE_MINUS_DST_ALPHA;
				case BlendFactor::constant_color: return GL_CONSTANT_COLOR;
				case BlendFactor::one_minus_constant_color: return GL_ONE_MINUS_CONSTANT_COLOR;
				case BlendFactor::constant_alpha: return GL_CONSTANT_ALPHA;
				case BlendFactor::one_minus_constant_alpha: return GL_ONE_MINUS_CONSTANT_ALPHA;
				case BlendFactor::src_alpha_saturate: return GL_SRC_ALPHA_SATURATE;
			}

			return GL_ONE;
		}

		std::string GetGLString(GLenum name)
		{
			const GLubyte* str = glGetString(name);
			return str ? reinterpret_cast<const char*>(str) : "<null>";
		};

	};
}
