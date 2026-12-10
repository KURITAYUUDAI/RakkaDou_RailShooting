#include "ParticleEmitter.h"
#include "ParticleManager.h"
#include "time/DeltaTimeManager.h"

namespace Dict
{

void ParticleEmitter::Initialize(const std::string& name, const EulerTransform& transform, 
	const uint32_t& count, const float& frequency)
{
	name_ = name;
	transform_ = transform;
	count_ = count;
	frequency_ = frequency;
	frequencyTime_ = 0.0f;
}

void ParticleEmitter::Update(const float& deltaTime)
{
	deltaTime_ = DeltaTimeManager::GetInstance()->GetDeltaTime(DeltaTimeGroup::Effect);

	frequencyTime_ += deltaTime_;
	if (frequency_ <= frequencyTime_)
	{
		ParticleManager::GetInstance()->RandomEmit(
			name_, transform_.translate, count_, parentHandle_);
		frequencyTime_ -= frequency_;
	}
}

void ParticleEmitter::Emit()
{
	ParticleManager::GetInstance()->Emit(
		name_, transform_.translate, count_, parentHandle_);
}

void ParticleEmitter::RandomEmit(const float& deltaTime)
{
	deltaTime_ = DeltaTimeManager::GetInstance()->GetDeltaTime(DeltaTimeGroup::Effect);

	frequencyTime_ += deltaTime_;
	if (frequency_ <= frequencyTime_)
	{
		ParticleManager::GetInstance()->RandomEmit(
			name_, transform_.translate, count_, parentHandle_);
		frequencyTime_ -= frequency_;
	}
}

void ParticleEmitter::EmitSlash(
	const Vector4& color, float length, float lifeTime)
{
	ParticleManager::GetInstance()->EmitSlash(
		name_, transform_.translate, count_, parentHandle_, color, length, lifeTime);
}

} // namespace Dict
