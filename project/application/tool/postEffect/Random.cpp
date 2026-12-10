#include "Random.h"
#include "DirectXBase.h"
#include "PSOManager.h"
#include "SrvManager.h"
#include "Logger.h"
#include <cassert>
#include "ChronoManager.h"

void Random::Initialize(uint32_t width, uint32_t height)
{
    (void)width;
    (void)height;

    CreateConstantBuffer();
    RegisterPSOs();
}

void Random::Finalize()
{

}

std::vector<Dict::PostEffect::PassFunc> Random::GetPasses()
{
    return
    {
        [this](D3D12_CPU_DESCRIPTOR_HANDLE destRTV, uint32_t srcSRVIndex)
        {
            Pass(srcSRVIndex, destRTV);
        }
    };
}

std::vector<std::vector<Dict::PostEffect::PassBarrier>> Random::GetBarriers()
{
    return {};
}

void Random::Pass(uint32_t srcSRVIndex, D3D12_CPU_DESCRIPTOR_HANDLE destRTV)
{
    UpdateConstantBuffer();
	DrawFullscreenPass(
		destRTV, srcSRVIndex, kPsoName_,
		constantBufferResource_->GetGPUVirtualAddress());
}

void Random::CreateConstantBuffer()
{
    constantBufferResource_ =
        Dict::DirectXBase::GetInstance()->CreateConstantBufferResource(sizeof(LONGLONG));

    HRESULT hr = constantBufferResource_->Map(
        0, nullptr, reinterpret_cast<void**>(&constantBufferMappedData_));
    assert(SUCCEEDED(hr));

    *constantBufferMappedData_ = time_;
}

void Random::RegisterPSOs()
{
    auto makeRootSignature = []() -> ComPtr<ID3D12RootSignature>{
        D3D12_DESCRIPTOR_RANGE srvRange{};
        srvRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
        srvRange.NumDescriptors = 1;
        srvRange.BaseShaderRegister = 0; // t0
        srvRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

        D3D12_ROOT_PARAMETER params[2]{};
        // [0] t0 : 入力テクスチャ
        params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        params[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
        params[0].DescriptorTable.pDescriptorRanges = &srvRange;
        params[0].DescriptorTable.NumDescriptorRanges = 1;
        // [1] b0 : time
        params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
        params[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
        params[1].Descriptor.ShaderRegister = 0; // b0

        // バイリニア + クランプ（線形サンプリング最適化に必須）
        D3D12_STATIC_SAMPLER_DESC sampler =
            Dict::PSOManager::GetInstance()->GetDefaultStaticSamplerDesc();
        sampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
        sampler.AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
        sampler.AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
        sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;

        D3D12_ROOT_SIGNATURE_DESC sigDesc{};
        sigDesc.NumParameters = _countof(params);
        sigDesc.pParameters = params;
        sigDesc.NumStaticSamplers = 1;
        sigDesc.pStaticSamplers = &sampler;
        sigDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

		return Dict::PSOManager::GetInstance()->CreateRootSignature(sigDesc);
        };

    auto makeInputLayout = [](){
        return std::vector<D3D12_INPUT_ELEMENT_DESC>{};
        };

    Dict::PSOManager::PSOConfig config{};
    config.vertexShaderPath = L"resources/shaders/PostEffect/Fullscreen.VS.hlsl";
    config.pixelShaderPath = L"resources/shaders/PostEffect/Random.PS.hlsl";
    config.rootSignatureGenerator = makeRootSignature;
    config.inputLayoutGenerator = makeInputLayout;
    config.depthEnable = false;
    Dict::PSOManager::GetInstance()->RegisterPSOConfig(kPsoName_, config);
}

void Random::UpdateConstantBuffer()
{
    time_ = Dict::ChronoManager::GetInstance()->GetTime();
    *constantBufferMappedData_ = time_;
}
