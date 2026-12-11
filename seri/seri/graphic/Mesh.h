#pragma once

#include "seri/util/Util.h"
#include "seri/rendering/render/RenderingManager.h"

#define SERI_MAX_BONES 200
#define SERI_MAX_INSTANCED_COUNT 256
#define SERI_MAX_NUM_BONES_PER_VERTEX 4

namespace seri
{
	struct TangentData
	{
		glm::vec3 tangent;
		glm::vec3 bitangent;
	};

	struct Bone
	{
		unsigned int index{};
		std::string name;
		glm::mat4 offsetMatrix{};
		glm::mat4 transform{ 1.0f };
	};

	struct NodeData
	{
		std::string name;
		glm::mat4 transformation{};
		std::vector<NodeData> children;
	};

	struct VertexBoneData
	{
	public:
		VertexBoneData() = default;

		~VertexBoneData() = default;

		void AddBoneData(unsigned int boneId, float weight)
		{
			if (_count >= SERI_MAX_NUM_BONES_PER_VERTEX)
			{
				return;
			}

			if (weight < 0.001f)
			{
				return;
			}

			for (int i = 0; i < _count; i++)
			{
				if (boneIds[i] == boneId)
				{
					return;
				}
			}

			boneIds[_count] = boneId;
			weights[_count] = weight;

			_count += 1;
		}

		unsigned int boneIds[SERI_MAX_NUM_BONES_PER_VERTEX] = { 0 };
		float weights[SERI_MAX_NUM_BONES_PER_VERTEX] = { 0.0f };

	private:
		int _count = 0;

	};

	struct AnimPositionKey
	{
		double timeInTick;
		glm::vec3 position;
	};

	struct AnimRotationKey
	{
		double timeInTick;
		glm::quat quaternion;
	};

	struct AnimScaleKey
	{
		double timeInTick;
		glm::vec3 scale;
	};

	struct NodeAnimation
	{
		std::string nodeName;

		std::vector<AnimPositionKey> positions{};
		std::vector<AnimRotationKey> rotations{};
		std::vector<AnimScaleKey> scales{};
	};

	struct Animation
	{
		std::string name;
		double durationInTick{};
		double tickPerSecond{};
		std::unordered_map<std::string, NodeAnimation> nodeAnimations;

		double GetDuration() const
		{
			if (tickPerSecond <= 0.0)
			{
				return 0.0;
			}

			return durationInTick / tickPerSecond;
		}
	};

	struct AnimationSample
	{
		const Animation* animation{ nullptr };
		double timeInTick{ 0.0 };
	};

	class Mesh
	{
	public:
		std::vector<uint32_t> indices{};
		std::vector<glm::vec3> vertices{};
		std::vector<glm::vec2> uv0s{};
		std::vector<glm::vec2> uv1s{};
		std::vector<glm::vec2> uv2s{};
		std::vector<glm::vec2> uv3s{};
		std::vector<glm::vec2> uv4s{};
		std::vector<glm::vec2> uv5s{};
		std::vector<glm::vec2> uv6s{};
		std::vector<glm::vec2> uv7s{};
		std::vector<glm::vec3> colors{};
		std::vector<glm::vec3> normals{};
		std::vector<TangentData> tangentData{};

		NodeData nodeData{};

		std::unordered_map<int, Bone> bones{};
		std::vector<VertexBoneData> bonesForVertices{};
		std::vector<glm::vec3> blendShapes{};

		std::string name{ "" };
		std::string nodeName{ "" };
		std::unordered_map<std::string, int> boneNameToIndexMap{};

		glm::mat4 transformation{ 1.0f };
		glm::mat4 inverseNodeTransform{ 1.0f };

		int materialIndex{ 0 };
		std::string materialName{ "" };

		bool hasBounds{ false };
		AABB bounds{};

		void AddIndices(std::vector<unsigned int> ind)
		{
			indices.insert(indices.end(), ind.begin(), ind.end());
		}

		void AddVertices(std::vector<glm::vec3> ver)
		{
			vertices.insert(vertices.end(), ver.begin(), ver.end());
		}

		void AddColors(std::vector<glm::vec4> col)
		{
			colors.insert(colors.end(), col.begin(), col.end());
		}

		void AddUV(std::vector<glm::vec2> uv)
		{
			uv0s.insert(uv0s.end(), uv.begin(), uv.end());
		}

		void AddNormals(std::vector<glm::vec3> nor)
		{
			normals.insert(normals.end(), nor.begin(), nor.end());
		}

		void AddTangentsAndBitangents(std::vector<TangentData> data)
		{
			tangentData.insert(tangentData.end(), data.begin(), data.end());
		}

		void UpdateAnimation(const Animation& animation, double time, const Animation* previous, double previousTime, float weight)
		{
			AnimationSample current{ &animation, time * animation.tickPerSecond };
			AnimationSample blendFrom{ previous, previous ? previousTime * previous->tickPerSecond : 0.0 };

			UpdateAnimation(nodeData, glm::mat4{ 1.0f }, current, blendFrom, weight);
		}

		void UpdateAnimation(const NodeData& node, const glm::mat4& parentTransform, const AnimationSample& current, const AnimationSample& previous, float weight)
		{
			const std::string& nodeName = node.name;

			glm::mat4 trs = node.transformation;

			const NodeAnimation* currentAnim = FindNodeAnimation(current, nodeName);
			const NodeAnimation* previousAnim = FindNodeAnimation(previous, nodeName);

			if (currentAnim || previousAnim)
			{
				glm::vec3 position;
				glm::quat rotation;
				glm::vec3 scale;
				SampleNode(node, currentAnim, current.timeInTick, position, rotation, scale);

				if (previous.animation && weight < 1.0f)
				{
					glm::vec3 previousPosition;
					glm::quat previousRotation;
					glm::vec3 previousScale;
					SampleNode(node, previousAnim, previous.timeInTick, previousPosition, previousRotation, previousScale);

					position = glm::mix(previousPosition, position, weight);
					rotation = glm::slerp(previousRotation, rotation, weight);
					scale = glm::mix(previousScale, scale, weight);
				}

				trs = Util::GetTRS(position, rotation, scale);
			}

			glm::mat4 globalTransform = parentTransform * trs;

			if (bones.size() > 0)
			{
				auto boneIt = boneNameToIndexMap.find(nodeName);
				int boneIndex = boneIt != boneNameToIndexMap.end() ? boneIt->second : -1;

				if (boneIndex != -1 && bones.find(boneIndex) != bones.end())
				{
					if (bones.at(boneIndex).name != nodeName)
					{
						LIB_LOGGER(error, mesh) << "bone name mismatch: " << nodeName << ", " << bones.at(boneIndex).name;
					}
					else
					{
						bones.at(boneIndex).transform = inverseNodeTransform * globalTransform * bones.at(boneIndex).offsetMatrix;
					}
				}
			}
			else
			{
				if (this->nodeName == nodeName)
				{
					transformation = globalTransform;
				}
			}

			for (const NodeData& child : node.children)
			{
				UpdateAnimation(child, globalTransform, current, previous, weight);
			}
		}

		void Build()
		{
			if (_vao)
			{
				//LIB_LOGGER(warning, mesh) << "vao already generated for build";
				return;
			}

			CalculateBounds();

			_vao = VertexArrayBase::Create();

			Bind();

			if (indices.size() > 0)
			{
				_ebo = IndexBufferBase::Create(indices);

				_vao->SetIndexBuffer(_ebo);
			}

			if (vertices.size() > 0)
			{
				_vbo_ver = VertexBufferBase::Create(vertices);
				_vbo_ver->AddElement(
					{ seri::LayoutLocation::vertex }
				);

				_vao->AddVertexBuffer(_vbo_ver);
			}

			if (uv0s.size() > 0)
			{
				_vbo_uv0 = VertexBufferBase::Create(uv0s);
				_vbo_uv0->AddElement(
					{ seri::LayoutLocation::uv0 }
				);

				_vao->AddVertexBuffer(_vbo_uv0);
			}

			if (colors.size() > 0)
			{
				_vbo_col = VertexBufferBase::Create(colors);
				_vbo_col->AddElement(
					{ seri::LayoutLocation::color }
				);

				_vao->AddVertexBuffer(_vbo_col);
			}

			if (normals.size() > 0)
			{
				_vbo_nor = VertexBufferBase::Create(normals);
				_vbo_nor->AddElement(
					{ seri::LayoutLocation::normal }
				);

				_vao->AddVertexBuffer(_vbo_nor);
			}

			if (tangentData.size() > 0)
			{
				_vbo_tan = VertexBufferBase::Create(tangentData.data(), tangentData.size() * sizeof(TangentData));
				_vbo_tan->AddElements(
					{
						{ seri::LayoutLocation::tangent },
						{ seri::LayoutLocation::bitangent }
					}
				);

				_vao->AddVertexBuffer(_vbo_tan);
			}

			if (bonesForVertices.size() > 0)
			{
				_vbo_skin = VertexBufferBase::Create(bonesForVertices.data(), bonesForVertices.size() * sizeof(VertexBoneData));
				_vbo_skin->AddElement(
					{ seri::LayoutLocation::skin_bone_id, ShaderDataType::int4_type }
				);
				_vbo_skin->AddElement(
					{ seri::LayoutLocation::skin_weight, ShaderDataType::float4_type }
				);
				_vbo_skin->AddElement(
					{ seri::LayoutLocation::none, ShaderDataType::int_type }
				);

				_vao->AddVertexBuffer(_vbo_skin);
			}

			Unbind();
		}

		void Update()
		{
			if (!_vao)
			{
				Build();
				//LIB_LOGGER(error, mesh) << "vao for update not generated";
				return;
			}

			CalculateBounds();

			if (_ebo)
			{
				_ebo->SetData(indices);
			}

			if (_vbo_ver)
			{
				_vbo_ver->SetData(vertices);
			}

			if (_vbo_uv0)
			{
				_vbo_uv0->SetData(uv0s);
			}

			if (_vbo_col)
			{
				_vbo_col->SetData(colors);
			}

			if (_vbo_nor)
			{
				_vbo_nor->SetData(normals);
			}

			if (_vbo_skin)
			{
				_vbo_skin->SetData(&bonesForVertices[0], bonesForVertices.size() * sizeof(VertexBoneData));
			}
		}

		void CalculateBounds()
		{
			hasBounds = !vertices.empty();
			if (!hasBounds)
			{
				return;
			}

			bounds.min = vertices[0];
			bounds.max = vertices[0];
			for (const glm::vec3& vertex : vertices)
			{
				bounds.min = glm::min(bounds.min, vertex);
				bounds.max = glm::max(bounds.max, vertex);
			}
		}

		void Clear()
		{
			indices.clear();
			vertices.clear();
			uv0s.clear();
			uv1s.clear();
			uv2s.clear();
			uv3s.clear();
			uv4s.clear();
			uv5s.clear();
			uv6s.clear();
			uv7s.clear();
			colors.clear();
			normals.clear();
			tangentData.clear();
		}

		void FillBonePalette(std::vector<glm::mat4>& palette)
		{
			palette.clear();

			if (bones.empty())
			{
				return;
			}

			int maxIndex = -1;
			for (const auto& kv : bones)
			{
				if (kv.first > maxIndex)
				{
					maxIndex = kv.first;
				}
			}

			if (maxIndex < 0)
			{
				return;
			}

			int count = std::min(maxIndex + 1, SERI_MAX_BONES);

			palette.assign(count, glm::mat4{ 1.0f });

			for (const auto& kv : bones)
			{
				if (kv.first < 0 || kv.first >= count)
				{
					continue;
				}

				palette[kv.first] = kv.second.transform;
			}
		}

		void UploadInstanced(const std::vector<glm::mat4>& modelMatrices)
		{
			if (!_vbo_instanced)
			{
				MakeInstanced(modelMatrices);
				return;
			}

			UpdateInstanced(modelMatrices);
		}

		void MakeInstanced(const std::vector<glm::mat4>& modelMatrices)
		{
			if (modelMatrices.size() > SERI_MAX_INSTANCED_COUNT)
			{
				LIB_LOGGER(error, mesh) << "model matrices size exceeds max instanced count";
				return;
			}

			if (!_vao)
			{
				LIB_LOGGER(error, mesh) << "vao for instanced not generated";
				return;
			}

			if (_vbo_instanced)
			{
				LIB_LOGGER(error, mesh) << "vbo for instanced already generated";
				return;
			}

			_vbo_instanced = VertexBufferBase::Create(
				nullptr,
				SERI_MAX_INSTANCED_COUNT * sizeof(glm::mat4),
				BufferUsage::dynamic_draw
			);
			_vbo_instanced->AddElement(
				{ seri::LayoutLocation::instanced_mat4 }
			);

			_vao->AddVertexBuffer(_vbo_instanced);

			_vbo_instanced->UpdateData(modelMatrices.data(), static_cast<uint32_t>(modelMatrices.size() * sizeof(glm::mat4)));
		}

		void UpdateInstanced(const std::vector<glm::mat4>& modelMatrices)
		{
			if (modelMatrices.size() > SERI_MAX_INSTANCED_COUNT)
			{
				LIB_LOGGER(error, mesh) << "model matrices size exceeds max instanced count";
				return;
			}

			if (!_vao)
			{
				LIB_LOGGER(error, mesh) << "vao for instanced not generated";
				return;
			}

			if (!_vbo_instanced)
			{
				LIB_LOGGER(error, mesh) << "vbo for instanced not generated";
				return;
			}

			_vbo_instanced->UpdateData(modelMatrices.data(), modelMatrices.size() * sizeof(glm::mat4));
		}

		void Bind()
		{
			_vao->Bind();
		}

		void Unbind()
		{
			_vao->Unbind();
		}

		std::shared_ptr<VertexArrayBase> GetVao()
		{
			return _vao;
		}

		static std::shared_ptr<Mesh> tri_2d()
		{
			std::shared_ptr<Mesh> mesh = std::make_shared<Mesh>();

			mesh->vertices = {
				{0.0f, 0.0f, 0.0f},
				{1.0f, 1.0f, 0.0f},
				{1.0f, 0.0f, 0.0f},
			};

			mesh->uv0s = {
				{0.0f, 0.0f},
				{1.0f, 1.0f},
				{1.0f, 0.0f},
				{0.0f, 1.0f},
			};

			mesh->indices = {
				0, 1, 2,
			};

			mesh->Build();

			return mesh;
		}

		static std::shared_ptr<Mesh> quad_2d()
		{
			std::shared_ptr<Mesh> mesh = std::make_shared<Mesh>();

			mesh->vertices = {
				{-1.0f, -1.0f, 0.0f},
				{+1.0f, -1.0f, 0.0f},
				{+1.0f, +1.0f, 0.0f},
				{-1.0f, +1.0f, 0.0f},
			};

			mesh->uv0s = {
				{0.0f, 0.0f},
				{1.0f, 0.0f},
				{1.0f, 1.0f},
				{0.0f, 1.0f},
			};

			mesh->indices = {
				0, 1, 3,
				1, 2, 3,
			};

			mesh->Build();

			return mesh;
		}

		static std::shared_ptr<Mesh> quad_3d()
		{
			std::shared_ptr<Mesh> mesh = std::make_shared<Mesh>();

			mesh->vertices = {
				{0.0f, 0.0f, 0.0f},
				{1.0f, 0.0f, 0.0f},
				{1.0f, 1.0f, 0.0f},
				{0.0f, 1.0f, 0.0f},
			};

			mesh->uv0s = {
				{0.0f, 0.0f},
				{1.0f, 0.0f},
				{1.0f, 1.0f},
				{0.0f, 1.0f},
			};

			mesh->indices = {
				0, 1, 3,
				1, 2, 3,
			};

			mesh->Build();

			return mesh;
		}

		static std::shared_ptr<Mesh> plane_3d(int subdivisions = 1, float size = 1.0f)
		{
			std::shared_ptr<Mesh> mesh = std::make_shared<Mesh>();

			int vertCount = subdivisions + 1;
			float half = size * 0.5f;
			float step = size / static_cast<float>(subdivisions);

			for (int z = 0; z < vertCount; z++)
			{
				for (int x = 0; x < vertCount; x++)
				{
					float px = -half + step * static_cast<float>(x);
					float pz = -half + step * static_cast<float>(z);
					float u = static_cast<float>(x) / static_cast<float>(subdivisions);
					float v = static_cast<float>(z) / static_cast<float>(subdivisions);

					mesh->vertices.push_back({ px, 0.0f, pz });
					mesh->normals.push_back({ 0.0f, 1.0f, 0.0f });
					mesh->uv0s.push_back({ u, v });
					mesh->tangentData.push_back({ { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } });
				}
			}

			for (int z = 0; z < subdivisions; z++)
			{
				for (int x = 0; x < subdivisions; x++)
				{
					uint32_t topLeft = z * vertCount + x;
					uint32_t topRight = topLeft + 1;
					uint32_t bottomLeft = (z + 1) * vertCount + x;
					uint32_t bottomRight = bottomLeft + 1;

					mesh->indices.push_back(topLeft);
					mesh->indices.push_back(bottomLeft);
					mesh->indices.push_back(topRight);

					mesh->indices.push_back(topRight);
					mesh->indices.push_back(bottomLeft);
					mesh->indices.push_back(bottomRight);
				}
			}

			mesh->Build();

			return mesh;
		}

		static std::shared_ptr<Mesh> cube_3d(float mult = 0.4f)
		{
			std::shared_ptr<Mesh> mesh = std::make_shared<Mesh>();

			mesh->vertices = {
				{ -0.5f * mult, -0.5f * mult, +0.5f * mult },
				{ +0.5f * mult, -0.5f * mult, +0.5f * mult },
				{ +0.5f * mult, +0.5f * mult, +0.5f * mult },
				{ -0.5f * mult, +0.5f * mult, +0.5f * mult },

				{ -0.5f * mult, -0.5f * mult, -0.5f * mult },
				{ +0.5f * mult, -0.5f * mult, -0.5f * mult },
				{ +0.5f * mult, +0.5f * mult, -0.5f * mult },
				{ -0.5f * mult, +0.5f * mult, -0.5f * mult },

				{ -0.5f * mult, -0.5f * mult, -0.5f * mult },
				{ -0.5f * mult, -0.5f * mult, +0.5f * mult },
				{ -0.5f * mult, +0.5f * mult, +0.5f * mult },
				{ -0.5f * mult, +0.5f * mult, -0.5f * mult },

				{ +0.5f * mult, -0.5f * mult, -0.5f * mult },
				{ +0.5f * mult, -0.5f * mult, +0.5f * mult },
				{ +0.5f * mult, +0.5f * mult, +0.5f * mult },
				{ +0.5f * mult, +0.5f * mult, -0.5f * mult },

				{ -0.5f * mult, +0.5f * mult, +0.5f * mult },
				{ +0.5f * mult, +0.5f * mult, +0.5f * mult },
				{ +0.5f * mult, +0.5f * mult, -0.5f * mult },
				{ -0.5f * mult, +0.5f * mult, -0.5f * mult },

				{ -0.5f * mult, -0.5f * mult, +0.5f * mult },
				{ +0.5f * mult, -0.5f * mult, +0.5f * mult },
				{ +0.5f * mult, -0.5f * mult, -0.5f * mult },
				{ -0.5f * mult, -0.5f * mult, -0.5f * mult },
			};

			mesh->normals = {
				{  0.0f,  0.0f,  1.0f },
				{  0.0f,  0.0f,  1.0f },
				{  0.0f,  0.0f,  1.0f },
				{  0.0f,  0.0f,  1.0f },

				{  0.0f,  0.0f, -1.0f },
				{  0.0f,  0.0f, -1.0f },
				{  0.0f,  0.0f, -1.0f },
				{  0.0f,  0.0f, -1.0f },

				{ -1.0f,  0.0f,  0.0f },
				{ -1.0f,  0.0f,  0.0f },
				{ -1.0f,  0.0f,  0.0f },
				{ -1.0f,  0.0f,  0.0f },

				{ +1.0f,  0.0f,  0.0f },
				{ +1.0f,  0.0f,  0.0f },
				{ +1.0f,  0.0f,  0.0f },
				{ +1.0f,  0.0f,  0.0f },

				{  0.0f, +1.0f,  0.0f },
				{  0.0f, +1.0f,  0.0f },
				{  0.0f, +1.0f,  0.0f },
				{  0.0f, +1.0f,  0.0f },

				{  0.0f, -1.0f,  0.0f },
				{  0.0f, -1.0f,  0.0f },
				{  0.0f, -1.0f,  0.0f },
				{  0.0f, -1.0f,  0.0f },
			};

			mesh->uv0s = {
				{ 0.0f, 0.0f },
				{ 1.0f, 0.0f },
				{ 1.0f, 1.0f },
				{ 0.0f, 1.0f },

				{ 1.0f, 0.0f },
				{ 0.0f, 0.0f },
				{ 0.0f, 1.0f },
				{ 1.0f, 1.0f },

				{ 0.0f, 0.0f },
				{ 1.0f, 0.0f },
				{ 1.0f, 1.0f },
				{ 0.0f, 1.0f },

				{ 1.0f, 0.0f },
				{ 0.0f, 0.0f },
				{ 0.0f, 1.0f },
				{ 1.0f, 1.0f },

				{ 0.0f, 0.0f },
				{ 1.0f, 0.0f },
				{ 1.0f, 1.0f },
				{ 0.0f, 1.0f },

				{ 1.0f, 1.0f },
				{ 0.0f, 1.0f },
				{ 0.0f, 0.0f },
				{ 1.0f, 0.0f },
			};

			mesh->indices = {
				0, 1, 2,
				0, 2, 3,

				4, 6, 5,
				4, 7, 6,

				8, 10, 9,
				8, 11, 10,

				12, 13, 14,
				12, 14, 15,

				16, 17, 18,
				16, 18, 19,

				20, 23, 22,
				20, 22, 21,
			};

			mesh->Build();

			return mesh;
		}

	private:
		static const NodeAnimation* FindNodeAnimation(const AnimationSample& sample, const std::string& nodeName)
		{
			if (!sample.animation)
			{
				return nullptr;
			}

			auto it = sample.animation->nodeAnimations.find(nodeName);
			return it != sample.animation->nodeAnimations.end() ? &it->second : nullptr;
		}

		static void SampleNode(const NodeData& node, const NodeAnimation* nodeAnim, double timeInTick, glm::vec3& position, glm::quat& rotation, glm::vec3& scale)
		{
			if (!nodeAnim)
			{
				glm::vec3 skew;
				glm::vec4 perspective;
				glm::decompose(node.transformation, scale, rotation, position, skew, perspective);
				return;
			}

			position = InterpolatePosition(*nodeAnim, timeInTick);
			rotation = InterpolateRotation(*nodeAnim, timeInTick);
			scale = InterpolateScale(*nodeAnim, timeInTick);
		}

		static glm::vec3 InterpolatePosition(const NodeAnimation& nodeAnim, double timeInTick)
		{
			if (nodeAnim.positions.empty())
			{
				return glm::vec3{ 0.0f, 0.0f, 0.0f };
			}

			if (nodeAnim.positions.size() == 1 || timeInTick <= nodeAnim.positions.front().timeInTick)
			{
				return nodeAnim.positions.front().position;
			}

			if (timeInTick >= nodeAnim.positions.back().timeInTick)
			{
				return nodeAnim.positions.back().position;
			}

			unsigned int prevIndex = 0;
			for (unsigned int i = 0; i < nodeAnim.positions.size() - 1; i++)
			{
				if (timeInTick < nodeAnim.positions[i + 1].timeInTick)
				{
					prevIndex = i;
					break;
				}
			}

			unsigned int nextIndex = prevIndex + 1;

			auto t1 = nodeAnim.positions[prevIndex].timeInTick;
			auto t2 = nodeAnim.positions[nextIndex].timeInTick;

			float ratio = static_cast<float>((timeInTick - t1) / (t2 - t1));
			ratio = glm::clamp(ratio, 0.0f, 1.0f);

			const glm::vec3& beg = nodeAnim.positions[prevIndex].position;
			const glm::vec3& end = nodeAnim.positions[nextIndex].position;

			return glm::mix(beg, end, ratio);
		}

		static glm::quat InterpolateRotation(const NodeAnimation& nodeAnim, double timeInTick)
		{
			if (nodeAnim.rotations.empty())
			{
				return glm::quat{ 1.0f, 0.0f, 0.0f, 0.0f };
			}

			if (nodeAnim.rotations.size() == 1 || timeInTick <= nodeAnim.rotations.front().timeInTick)
			{
				return glm::normalize(nodeAnim.rotations.front().quaternion);
			}

			if (timeInTick >= nodeAnim.rotations.back().timeInTick)
			{
				return glm::normalize(nodeAnim.rotations.back().quaternion);
			}

			unsigned int prevIndex = 0;
			for (unsigned int i = 0; i < nodeAnim.rotations.size() - 1; i++)
			{
				if (timeInTick < nodeAnim.rotations[i + 1].timeInTick)
				{
					prevIndex = i;
					break;
				}
			}

			unsigned int nextIndex = prevIndex + 1;

			auto t1 = nodeAnim.rotations[prevIndex].timeInTick;
			auto t2 = nodeAnim.rotations[nextIndex].timeInTick;

			float ratio = static_cast<float>((timeInTick - t1) / (t2 - t1));
			ratio = glm::clamp(ratio, 0.0f, 1.0f);

			const glm::quat& beg = nodeAnim.rotations[prevIndex].quaternion;
			const glm::quat& end = nodeAnim.rotations[nextIndex].quaternion;

			glm::quat begNorm = glm::normalize(beg);
			glm::quat endNorm = glm::normalize(end);

			return glm::slerp(begNorm, endNorm, ratio);
		}

		static glm::vec3 InterpolateScale(const NodeAnimation& nodeAnim, double timeInTick)
		{
			if (nodeAnim.scales.empty())
			{
				return glm::vec3{ 1.0f, 1.0f, 1.0f };
			}

			if (nodeAnim.scales.size() == 1 || timeInTick <= nodeAnim.scales.front().timeInTick)
			{
				return nodeAnim.scales.front().scale;
			}

			if (timeInTick >= nodeAnim.scales.back().timeInTick)
			{
				return nodeAnim.scales.back().scale;
			}

			unsigned int prevIndex = 0;
			for (unsigned int i = 0; i < nodeAnim.scales.size() - 1; i++)
			{
				if (timeInTick < nodeAnim.scales[i + 1].timeInTick)
				{
					prevIndex = i;
					break;
				}
			}

			unsigned int nextIndex = prevIndex + 1;

			auto t1 = nodeAnim.scales[prevIndex].timeInTick;
			auto t2 = nodeAnim.scales[nextIndex].timeInTick;

			float ratio = static_cast<float>((timeInTick - t1) / (t2 - t1));
			ratio = glm::clamp(ratio, 0.0f, 1.0f);

			const glm::vec3& beg = nodeAnim.scales[prevIndex].scale;
			const glm::vec3& end = nodeAnim.scales[nextIndex].scale;

			return glm::mix(beg, end, ratio);
		}

		std::shared_ptr<VertexArrayBase> _vao{ nullptr };
		std::shared_ptr<IndexBufferBase> _ebo{ nullptr };
		std::shared_ptr<VertexBufferBase> _vbo_ver{ nullptr };
		std::shared_ptr<VertexBufferBase> _vbo_uv0{ nullptr };
		std::shared_ptr<VertexBufferBase> _vbo_col{ nullptr };
		std::shared_ptr<VertexBufferBase> _vbo_nor{ nullptr };
		std::shared_ptr<VertexBufferBase> _vbo_tan{ nullptr };
		std::shared_ptr<VertexBufferBase> _vbo_skin{ nullptr };
		std::shared_ptr<VertexBufferBase> _vbo_instanced{ nullptr };

	};
}
