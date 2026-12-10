#pragma once
#include "WindowsAPI.h"
#include "DirectXBase.h"
#include <memory>

#ifdef USE_IMGUI
#include "imgui.h"
#include "imgui_impl_dx12.h"
#include "imgui_impl_win32.h"
#endif

namespace Dict
{

class ImGuiManager
{


public:

	// 初期化
	void Initialize(WindowsAPI* winAPI, DirectXBase* dxBase);

	// 前処理
	void Begin();

	// 後処理
	void End();

	// 描画
	void Draw();

public:

	// シングルトンインスタンスの取得
	static ImGuiManager* GetInstance();
	// 終了
	void Finalize();

	// コンストラクタに渡すための鍵
	class ConstructorKey
	{
	private:
		ConstructorKey() = default;
		friend class ImGuiManager;
	};

	// PassKeyを受け取るコンストラクタ
	explicit ImGuiManager(ConstructorKey){}

private:	// シングルトンインスタンス

	static std::unique_ptr<ImGuiManager> instance_;

	~ImGuiManager() = default;
	ImGuiManager(ImGuiManager&) = delete;
	ImGuiManager& operator=(ImGuiManager&) = delete;

	friend struct std::default_delete<ImGuiManager>;

private:

	// WindwosAPI
	WindowsAPI* winAPI_ = nullptr;

	// DirectXBase
	DirectXBase* dxBase_ = nullptr;

    ID3D12DescriptorHeap* srvHeap_ = nullptr;
	uint32_t srvIndex_;
    D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU_;
    D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU_;
};

} // namespace Dict
