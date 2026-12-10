#pragma once
#include "myMath.h"
#include "DirectXBase.h"
#include "ParticleManager.h"

namespace Dict
{

class ParticleEmitter
{
public:

	void Initialize(const std::string& name, const EulerTransform& transform, const uint32_t& count, const float& frequency);

	void Update(const float& deltaTime);

	void Emit();

	void RandomEmit(const float& deltaTime);

	void EmitSlash(
		const Vector4& color = { 1.0f, 1.0f, 1.0f, 1.0f },
		float length = 2.0f, float lifeTime = 0.25f);

public: // 外部入出力

	void SetName(const std::string& name){ name_ = name; }
	void SetTranslate(const Vector3& translate){ transform_.translate = translate; }
	void SetCount(const uint32_t& count){ count_ = count; }
	void SetFrequency(const float& frequency){ frequency_ = frequency; }
	void SetParentHandle(ParticleParentHandle parentHandle)
	{
		parentHandle_ = parentHandle;
	}
	void ClearParentHandle() { parentHandle_ = {}; }

	const std::string& GetName() const { return name_; }
	const Vector3& GetTranslate() const { return transform_.translate; }
	const uint32_t& GetCount() const { return count_; }
	const float& GetFrequency() const { return frequency_; }

private:

	float deltaTime_ = 0.0f;

	std::string name_;

	EulerTransform transform_;

	uint32_t count_;

	float frequency_;

	float frequencyTime_;

	ParticleParentHandle parentHandle_;
};

} // namespace Dict
