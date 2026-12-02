#include "Transform.hpp"

#include <glm/gtc/matrix_transform.hpp>

auto Transform::GetMatrix() const -> glm::mat4
{
	auto translationMatrix = glm::translate(glm::identity<glm::mat4x4>(), Position);
	auto rotationMatrix = glm::identity<glm::mat4x4>() * glm::mat4_cast(Rotation);
	auto scaleMatrix = glm::scale(glm::identity<glm::mat4>(), Scale);
	return translationMatrix * rotationMatrix * scaleMatrix;
}