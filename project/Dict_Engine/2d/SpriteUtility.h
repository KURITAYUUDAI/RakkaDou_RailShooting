#pragma once

#include "Sprite.h"

#include <memory>
#include <string>

namespace Dict
{

class SpriteUtility
{
public:
	static std::unique_ptr<Sprite> Create(
		const std::string& textureFilePath,
		const Vector2& position,
		const Vector2& anchorPoint = { 0.5f, 0.5f });
};

} // namespace Dict
