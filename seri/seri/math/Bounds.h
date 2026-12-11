#pragma once

#include "seri/util/Util.h"

#include <array>

namespace seri
{
	struct AABB
	{
		glm::vec3 min{ 0.0f };
		glm::vec3 max{ 0.0f };

		AABB Transform(const glm::mat4& m) const
		{
			glm::vec3 center = (min + max) * 0.5f;
			glm::vec3 extent = (max - min) * 0.5f;

			glm::mat3 absM{
				glm::abs(glm::vec3{ m[0] }),
				glm::abs(glm::vec3{ m[1] }),
				glm::abs(glm::vec3{ m[2] }),
			};

			glm::vec3 worldCenter = glm::vec3{ m * glm::vec4{ center, 1.0f } };
			glm::vec3 worldExtent = absM * extent;

			return { worldCenter - worldExtent, worldCenter + worldExtent };
		}
	};

	struct Frustum
	{
		std::array<glm::vec4, 6> planes{};

		static Frustum FromMatrix(const glm::mat4& viewProj)
		{
			glm::vec4 row0{ viewProj[0][0], viewProj[1][0], viewProj[2][0], viewProj[3][0] };
			glm::vec4 row1{ viewProj[0][1], viewProj[1][1], viewProj[2][1], viewProj[3][1] };
			glm::vec4 row2{ viewProj[0][2], viewProj[1][2], viewProj[2][2], viewProj[3][2] };
			glm::vec4 row3{ viewProj[0][3], viewProj[1][3], viewProj[2][3], viewProj[3][3] };

			Frustum frustum{};
			frustum.planes[0] = row3 + row0;
			frustum.planes[1] = row3 - row0;
			frustum.planes[2] = row3 + row1;
			frustum.planes[3] = row3 - row1;
			frustum.planes[4] = row3 + row2;
			frustum.planes[5] = row3 - row2;

			return frustum;
		}

		bool Intersects(const AABB& box) const
		{
			for (const glm::vec4& plane : planes)
			{
				glm::vec3 p{
					plane.x > 0.0f ? box.max.x : box.min.x,
					plane.y > 0.0f ? box.max.y : box.min.y,
					plane.z > 0.0f ? box.max.z : box.min.z,
				};

				if (glm::dot(glm::vec3{ plane }, p) + plane.w < 0.0f)
				{
					return false;
				}
			}

			return true;
		}
	};
}
