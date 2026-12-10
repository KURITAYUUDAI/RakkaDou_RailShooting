#pragma once
#include <Windows.h>
#include <string>

#include <d3d12.h>

#include "externals/DirectXTex/DirectXTex.h"
#include <wrl.h>
#include <unordered_map>

#include <memory>

namespace Dict
{

class DirectXBase;

class SrvManager;

class TextureManager
{
public:

	// シングルトンインスタンスの取得
	static TextureManager* GetInstance();
	// 終了
	void Finalize();

	// コンストラクタに渡すための鍵
	class ConstructorKey
	{
	private:
		ConstructorKey() = default;
		friend class TextureManager;
	};

	// PassKeyを受け取るコンストラクタ
	explicit TextureManager(ConstructorKey){}

private:	// シングルトン化

	static std::unique_ptr<TextureManager> instance_;

	~TextureManager() = default;
	TextureManager(TextureManager&) = delete;
	TextureManager& operator=(TextureManager&) = delete;

	friend struct std::default_delete<TextureManager>;

public:

	/// <summary>
	/// テクスチャファイルの読み込み
	/// </summary>
	/// <param name="filePath">テクスチャファイルのパス</param>
	/// <returns>画像イメージデータ</returns>
	void LoadTexture(const std::string& filePath);
  
public:	// 外部入出力

	// ゲッター
	D3D12_GPU_DESCRIPTOR_HANDLE GetSRVHandleGPU(const std::string& filePath);
	const DirectX::TexMetadata& GetMetaData(const std::string& filePath);
	const uint32_t GetTextureIndexByFilePath(const std::string& filePath);

	// セッター
	void SetDxBase(DirectXBase* dxBase){ dxBase_ = dxBase; }

public:	// 動的変数

	// SRVインデックスの開始番号
	static uint32_t kSRVIndexTop;


private:



	// テクスチャ1枚分のデータ
	struct TextureData
	{
		DirectX::TexMetadata metadata;
		Microsoft::WRL::ComPtr<ID3D12Resource> resource;
		uint32_t srvIndex;
		D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU;
		D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU;
	};

	//// テクスチャの使用方法
	//enum class TextureUsage
	//{
	//	NORMAL,
	//	INSTANCING
	//};

	//struct TextureEntry
	//{
	//	TextureUsage usage;
	//	
	//	DirectX::TexMetadata metadata;
	//	Microsoft::WRL::ComPtr<ID3D12Resource> resource;

	//	std::vector<TextureData> dates;
	//};



private:	// 静的関数

	// 初期化
	void Initialize(DirectXBase* dxBase, SrvManager* srvManager);

private:	// 静的変数

	// テクスチャデータ
	std::unordered_map<std::string, TextureData> textureDatas_;

	DirectXBase* dxBase_;
};

} // namespace Dict
