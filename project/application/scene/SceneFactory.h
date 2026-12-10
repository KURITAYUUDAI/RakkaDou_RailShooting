#pragma once

#include "AbstractSceneFactory.h"

class SceneFactory : public Dict::AbstractSceneFactory
{
public:
	/// <summary>
	/// シーン生成
	/// </summary>
	/// <param name="sceneName">シーン名</param>
	/// <returns>生成したシーン</returns>
	std::unique_ptr<Dict::BaseScene> CreateScene(const std::string& sceneName) override;

};

