#pragma once
#include <glm/glm.hpp>

namespace Soul::Math {

	using Vec2 = glm::vec2;
	using Vec3 = glm::vec3;
	using Vec4 = glm::vec4;
	using Mat3 = glm::mat3;
	using Mat4 = glm::mat4;

	inline float Dot(const Vec2& a, const Vec2& b) { return glm::dot(a, b); }
	inline Vec3 Cross(const Vec3& a, const Vec3& b) { return glm::cross(a, b); }
	inline Vec3 Normalize(const Vec3& v) { return glm::normalize(v); }

	
 
}