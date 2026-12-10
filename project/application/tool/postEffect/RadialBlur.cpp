#include "RadialBlur.h"
#include "DirectXBase.h"
#include "PSOManager.h"
#include "SrvManager.h"
#include "Logger.h"
#include <cassert>

void RadialBlur::Initialize(uint32_t width, uint32_t height)
{
    params_.texelSize.x = 1.0f / static_cast<float>(width);
    params_.texelSize.y = 1.0f / static_cast<float>(height);
    params_.center = {0.5f, 0.5f};
    params_.bluerWidth = 0.01f;

	CreateConstantBuffer();
	RegisterPSOs();
}

void RadialBlur::Finalize()
{

}

std::vector<Dict::PostEffect::PassFunc> RadialBlur::GetPasses()
{
    return
    {
        [this](D3D12_CPU_DESCRIPTOR_HANDLE destRTV, uint32_t srcSRVIndex){
            Pass(srcSRVIndex, destRTV);
        },
    };
}

std::vector<std::vector<Dict::PostEffect::PassBarrier>> RadialBlur::GetBarriers()
{
    return {};
}

void RadialBlur::Pass(uint32_t srcSRVIndex, D3D12_CPU_DESCRIPTOR_HANDLE destRTV)
{
    UpdateConstantBuffer();
	DrawFullscreenPass(
		destRTV, srcSRVIndex, kPsoName_,
		constantBufferResource_->GetGPUVirtualAddress());
}

void RadialBlur::CreateConstantBuffer()
{
	// 定数バッファの作成
	auto* dxBase = Dict::DirectXBase::GetInstance();
	constantBufferResource_ = dxBase->CreateConstantBufferResource(sizeof(BlurParams));
	constantBufferResource_->Map(0, nullptr, reinterpret_cast<void**>(&constantBufferMappedData_));

	// 定数バッファの初期値を設定
	*constantBufferMappedData_ = params_;
}

void RadialBlur::RegisterPSOs()
{
	auto makeRootSignature = []() -> ComPtr<ID3D12RootSignature>
        {
        D3D12_DESCRIPTOR_RANGE srvRange{};
        srvRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
        srvRange.NumDescriptors = 1;
        srvRange.BaseShaderRegister = 0; // t0
        srvRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

        D3D12_ROOT_PARAMETER rootParamater[2]{};
        // [0] t0 : 入力テクスチャ
        rootParamater[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        rootParamater[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
        rootParamater[0].DescriptorTable.pDescriptorRanges = &srvRange;
        rootParamater[0].DescriptorTable.NumDescriptorRanges = 1;
        // [1] b1 : BlurPalams
        rootParamater[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
        rootParamater[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
        rootParamater[1].Descriptor.ShaderRegister = 0; // b0

        // バイリニア + クランプ（線形サンプリング最適化に必須）
        D3D12_STATIC_SAMPLER_DESC sampler =
            Dict::PSOManager::GetInstance()->GetDefaultStaticSamplerDesc();
        sampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
        sampler.AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
        sampler.AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
        sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;

        D3D12_ROOT_SIGNATURE_DESC sigDesc{};
        sigDesc.NumParameters = _countof(rootParamater);
        sigDesc.pParameters = rootParamater;
        sigDesc.NumStaticSamplers = 1;
        sigDesc.pStaticSamplers = &sampler;
        sigDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

		return Dict::PSOManager::GetInstance()->CreateRootSignature(sigDesc);
	};

    auto makeInputLayout = []()
        {
        return std::vector<D3D12_INPUT_ELEMENT_DESC>{};
    };

    Dict::PSOManager::PSOConfig config{};
    config.vertexShaderPath = L"resources/shaders/PostEffect/Fullscreen.VS.hlsl";
    config.pixelShaderPath = L"resources/shaders/PostEffect/RadialBlur.PS.hlsl";
    config.rootSignatureGenerator = makeRootSignature;
    config.inputLayoutGenerator = makeInputLayout;
    config.depthEnable = false;
    Dict::PSOManager::GetInstance()->RegisterPSOConfig(kPsoName_, config);
}

void RadialBlur::UpdateConstantBuffer()
{
    *constantBufferMappedData_ = params_;
}
