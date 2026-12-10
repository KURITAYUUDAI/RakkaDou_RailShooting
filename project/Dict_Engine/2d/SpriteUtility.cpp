#include "SpriteUtility.h"

namespace Dict
{

std::unique_ptr<Sprite> SpriteUtility::Create(
	const std::string& textureFilePath,
	const Vector2& position,
	const Vector2& anchorPoint)
{
	auto sprite = std::make_unique<Sprite>();
	sprite->Initialize(textureFilePath);
	sprite->SetAnchorPoint(anchorPoint);
	sprite->SetPosition(position);
	sprite->AdjustTextureSize();
	return sprite;
}

} // namespace Dict
