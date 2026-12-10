#pragma once
#include "MyMath.h"
#include "DirectXBase.h"

namespace Dict
{

class Camera;

class LightManager
{
public:
	// シングルトンインスタンスの取得
	static LightManager* GetInstance();
	// 終了
	void Finalize();

	// コンストラクタに渡すための鍵
	class ConstructorKey
	{
	private:
		ConstructorKey() = default;
		friend class LightManager;
	};

	// PassKeyを受け取るコンストラクタ
	explicit LightManager(ConstructorKey){}

private: 	// シングルトンインスタンス

	static std::unique_ptr<LightManager> instance_;

	~LightManager() = default;
	LightManager(LightManager&) = delete;
	LightManager& operator=(LightManager&) = delete;

	friend struct std::default_delete<LightManager>;

public:

	static const uint32_t kMaxPointLights = 16; // 最大ポイントライト数
	static const uint32_t kMaxSpotLights = 16; // 最大スポットライト数

	struct DirectionalLight
	{
		Vector4 color;		//!< ライトの色
		Vector3 direction;	//!< ライトの方向
		float intensity;	//!< 輝度
	};

	struct PointLight
	{
		Vector4 color;		//!< ライトの色
		Vector3 position;	//!< ライトの位置
		float intensity;	//!< 輝度
		float radius;		//!< ライトの届く最大距離
		float decay;		//!< 減衰率	
		float padding[2];
	};

	struct SpotLight
	{
		Vector4 color;		//!< ライトの色
		Vector3 position;	//!< ライトの位置
		float intensity;	//!< 輝度
		Vector3 direction;	//!< スポットライトの方向
		float distance;		//!< ライトの届く最大距離
		float decay;		//!< 減衰率
		float cosAngle;		//!< スポットライトの角度
		float cosFalloff;	//!< スポットライトのFalloffが始まる角度
		float padding;	//!< パディング
	};

	struct alignas(256) ConstBufferLights
	{
		DirectionalLight directionalLight;
		PointLight pointLights[kMaxPointLights];
		int32_t numPointLights; // 現在有効なポイントライト数
		float padding[3];
		SpotLight spotLights[kMaxSpotLights]; // 最大スポットライト数
		int32_t numSpotLights; // 現在有効なスポットライト数
		float padding2[3];
	};

public:

	void Initialize();

	void Update();

	void SetCBufferLightsResource(UINT RootParameterIndex);

public: // 外部入出力
	
	// ゲッター

	// 光源リソースのGPUアドレス
	D3D12_GPU_VIRTUAL_ADDRESS GetLightsResourceGPUAddress() const { return lightsResource_->GetGPUVirtualAddress(); }
	// 平行光源の色を取得
	const Vector4& GetDirectionalLightColor() const { return lightsData_->directionalLight.color; }
	// 平行光源の方向を取得
	const Vector3& GetDirectionalLightDirection() const { return lightsData_->directionalLight.direction; }
	// 平行光源の輝度を取得
	const float& GetDirectionalLightIntensity() const { return lightsData_->directionalLight.intensity; }
	
	// ポイントライトの色を取得
	const Vector4& GetPointLightColor(const uint32_t& index) const { return lightsData_->pointLights[index].color; }
	// ポイントライトの位置を取得
	const Vector3& GetPointLightPosition(const uint32_t& index) const { return lightsData_->pointLights[index].position; }
	// ポイントライトの輝度を取得
	const float& GetPointLightIntensity(const uint32_t& index) const { return lightsData_->pointLights[index].intensity; }
	// ポイントライトの半径を取得
	const float& GetPointLightRadius(const uint32_t& index) const { return lightsData_->pointLights[index].radius; }
	// ポイントライトの減衰率を取得
	const float& GetPointLightDecay(const uint32_t& index) const { return lightsData_->pointLights[index].decay; }
	// 現在有効なポイントライト数を取得
	const uint32_t& GetNumPointLights() const { return lightsData_->numPointLights; }

	// スポットライトの色を取得
	const Vector4& GetSpotLightColor(const uint32_t& index) const { return lightsData_->spotLights[index].color; }
	// スポットライトの位置を取得
	const Vector3& GetSpotLightPosition(const uint32_t& index) const { return lightsData_->spotLights[index].position; }
	// スポットライトの輝度を取得
	const float& GetSpotLightIntensity(const uint32_t& index) const { return lightsData_->spotLights[index].intensity; }
	// スポットライトの方向を取得
	const Vector3& GetSpotLightDirection(const uint32_t& index) const { return lightsData_->spotLights[index].direction; }
	// スポットライトの距離を取得
	const float& GetSpotLightDistance(const uint32_t& index) const { return lightsData_->spotLights[index].distance; }
	// スポットライトの減衰率を取得
	const float& GetSpotLightDecay(const uint32_t& index) const { return lightsData_->spotLights[index].decay; }
	// スポットライトの角度（cos）を取得
	const float& GetSpotLightCosAngle(const uint32_t& index) const { return lightsData_->spotLights[index].cosAngle; }
	// スポットライトのFalloffが始まる角度（cos）を取得
	const float& GetSpotLightCosFalloff(const uint32_t& index) const { return lightsData_->spotLights[index].cosFalloff; }
	// 現在有効なスポットライト数を取得
	const uint32_t& GetNumSpotLights() const { return lightsData_->numSpotLights; }


	// セッター
	// 
	// 平行光源の色を設定
	void SetDirectionalLightColor(const Vector4& color){ lightsData_->directionalLight.color = color; }
	// 平行光源の方向を設定
	void SetDirectionalLightDirection(const Vector3& direction){ lightsData_->directionalLight.direction = direction; }
	// 平行光源の輝度を設定、0.0fで消灯
	void SetDirectionalLightIntensity(const float& intensity){ lightsData_->directionalLight.intensity = intensity; }
	// 並行光源の輝度を0.0にして消灯する
	void TurnOffDirectionalLight(){ lightsData_->directionalLight.intensity = 0.0f; }
	
	// ポイントライトの色を設定
	void SetPointLightColor(const uint32_t& index, const Vector4& color){ lightsData_->pointLights[index].color = color; }
	// ポイントライトの位置を設定
	void SetPointLightPosition(const uint32_t& index, const Vector3& position){ lightsData_->pointLights[index].position = position; }
	// ポイントライトの輝度を設定、0.0fで消灯。
	void SetPointLightIntensity(const uint32_t& index, const float& intensity){ lightsData_->pointLights[index].intensity = intensity; }
	// ポイントライトの輝度を0.0にして消灯する
	void TurnOffPointLight(const uint32_t& index){ lightsData_->pointLights[index].intensity = 0.0f; }
	// ポイントライトの半径を設定
	void SetPointLightRadius(const uint32_t& index, const float& radius){ lightsData_->pointLights[index].radius = radius; }
	// ポイントライトの減衰率を設定
	void SetPointLightDecay(const uint32_t& index, const float& decay){ lightsData_->pointLights[index].decay = decay; }
	// 現在有効なポイントライト数を設定
	void SetNumPointLights(const uint32_t& numPointLights){ lightsData_->numPointLights = numPointLights; }

	// スポットライトの色を設定
	void SetSpotLightColor(const uint32_t& index, const Vector4& color){ lightsData_->spotLights[index].color = color; }
	// スポットライトの位置を設定
	void SetSpotLightPosition(const uint32_t& index, const Vector3& position){ lightsData_->spotLights[index].position = position; }
	// スポットライトの輝度を設定、0.0fで消灯。
	void SetSpotLightIntensity(const uint32_t& index, const float& intensity){ lightsData_->spotLights[index].intensity = intensity; }
	// スポットライトの輝度を0.0にして消灯する
	void TurnOffSpotLight(const uint32_t& index){ lightsData_->spotLights[index].intensity = 0.0f; }
	// スポットライトの方向を設定
	void SetSpotLightDirection(const uint32_t& index, const Vector3& direction){ lightsData_->spotLights[index].direction = direction; }
	// スポットライトの距離を設定
	void SetSpotLightDistance(const uint32_t& index, const float& distance){ lightsData_->spotLights[index].distance = distance; }
	// スポットライトの減衰率を設定
	void SetSpotLightDecay(const uint32_t& index, const float& decay){ lightsData_->spotLights[index].decay = decay; }
	// スポットライトの角度（cos）を設定
	void SetSpotLightCosAngle(const uint32_t& index, const float& cosAngle){ lightsData_->spotLights[index].cosAngle = cosAngle; }
	// スポットライトのFalloffが始まる角度（cos）を設定
	void SetSpotLightCosFalloff(const uint32_t& index, const float& cosFalloff){ lightsData_->spotLights[index].cosFalloff = cosFalloff; }
	// 現在有効なスポットライト数を設定
	void SetNumSpotLights(const uint32_t& numSpotLights){ lightsData_->numSpotLights = numSpotLights; }

private:

	// 光源用Resourceを作成
	void CreateLightResource();
	
private:

	// カメラ
	Camera* camera_ = nullptr;

	// 全光源用のリソースを作成
	Microsoft::WRL::ComPtr<ID3D12Resource> lightsResource_ = nullptr;
	// バッファリソース内のデータを指すポインタ
	ConstBufferLights* lightsData_ = nullptr;
	
};

} // namespace Dict
