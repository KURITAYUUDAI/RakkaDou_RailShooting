#pragma once
#include "ICameraController.h"

class DefaultCameraController : public Dict::ICameraController
{
public:

	void Initialize() override;
	void Update(Dict::Camera* mainCamera, const float& deltaTime) override;
	void Finalize() override;
	void DrawDebugUI(const Dict::Camera* mainCamera, bool& isDebugCamera) override;

};

