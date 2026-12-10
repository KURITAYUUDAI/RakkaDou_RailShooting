#pragma once
#include "DirectXBase.h"
#include <xaudio2.h>
#pragma comment(lib, "xaudio2.lib")
#include <fstream>
#include <cassert>
#include <memory>
#include <unordered_map>
#include <mfidl.h>  
#include <mfapi.h>
#pragma comment(lib, "mfplat.lib")
#include <mfreadwrite.h>
#pragma comment(lib, "Mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")

namespace Dict
{

class SoundManager
{
public:
	// namespace省略
	template <class T> using ComPtr = Microsoft::WRL::ComPtr<T>;

	class ConstructorKey
	{
	private:
		ConstructorKey() = default;
		friend class SoundManager;
	};

	explicit SoundManager(ConstructorKey) {}
public:

	// チャンクヘッダ
	struct  ChunkHeader
	{
		char id[4];	// チャンクごとのID
		int32_t size;	// チャンクサイズ
	};

	// RIFFヘッダチャンク
	struct RiffHeader
	{
		ChunkHeader chunk;	// "RIFF"
		char type[4];	// "WAVE"
	};

	// FMTチャンク
	struct FormatChunk
	{
		ChunkHeader chunk;	// "fmt "
		WAVEFORMATEX fmt;	// 波形フォーマット
	};

	// 音声データ
	struct SoundData
	{
		// 波形フォーマット
		WAVEFORMATEX wfex;
		// バッファ
		std::vector<BYTE> buffer;
	};

public:

	// シングルトンインスタンスの取得
	static SoundManager* GetInstance();
	// 終了
	void Finalize();

public: 

	// Media Foundation の初期化
	void InitializeMF();

	// Media Foundation の終了
	void FinalizeMF();

	// 初期化
	void Initialize();

public:

	void SoundLoadFile(const std::string& directoryPath, const char* filename);

	void SoundUnload(const char* filename);

	void SoundPlayWave(const char* filename);

public:

	// 最大サウンドデータ数
	static const uint32_t kMaSoundCount;

private:	// シングルトンインスタンス

	static std::unique_ptr<SoundManager> instance_;

	~SoundManager() = default;
	SoundManager(const SoundManager&) = delete;
	SoundManager& operator=(const SoundManager&) = delete;

	friend struct std::default_delete<SoundManager>;

private:

	// サウンド再生エンジンをローカル変数で宣言
	Microsoft::WRL::ComPtr<IXAudio2> xAudio2_;

	// 全てのボイスが再生時に必ず通る「マスターボイス」を宣言
	IXAudio2MasteringVoice* masterVoice_ = nullptr;

	// サウンドデータのコンテナ
	std::unordered_map<std::string, SoundData> soundDatas_;
};

} // namespace Dict
