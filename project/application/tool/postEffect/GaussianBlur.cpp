#include "GaussianBlur.h"
#include "DirectXBase.h"
#include "PSOManager.h"
#include "SrvManager.h"
#include "Logger.h"
#include <cassert>

// 定数バッファは256バイトアライン必須（DX12の要件）
// CreateBufferResource()はアライン処理を持たないため直接CreateCommittedResourceを使う
static constexpr size_t kCBVAlignedSize =
(sizeof(GaussianBlur::BlurParams) + 255) & ~255;

void GaussianBlur::Initialize(uint32_t width, uint32_t height)
{
    params_.texelSizeX = 1.0f / static_cast<float>(width);
    params_.texelSizeY = 1.0f / static_cast<float>(height);

    CreateConstantBuffer();
    RegisterPSOs();
}

void GaussianBlur::Finalize()
{

}

std::vector<Dict::PostEffect::PassFunc> GaussianBlur::GetPasses()
{
    // thisキャプチャでメンバ関数を関数オブジェクトとして返す
    return 
    {
        [this](D3D12_CPU_DESCRIPTOR_HANDLE destRTV, uint32_t srcSRVIndex){
            PassH(srcSRVIndex, destRTV);
        },
        [this](D3D12_CPU_DESCRIPTOR_HANDLE destRTV, uint32_t srcSRVIndex){
            PassV(srcSRVIndex, destRTV);
        }
    };
}

std::vector<std::vector<Dict::PostEffect::PassBarrier>> GaussianBlur::GetBarriers()
{
    return {};
}

void GaussianBlur::PassH(uint32_t srcSRVIndex, D3D12_CPU_DESCRIPTOR_HANDLE destRTV)
{
    UpdateConstantBuffer();
    DrawFullscreenPass(destRTV, srcSRVIndex, kPsoNameH_,
        constantBufferResource_->GetGPUVirtualAddress());
}

void GaussianBlur::PassV(uint32_t srcSRVIndex, D3D12_CPU_DESCRIPTOR_HANDLE destRTV)
{
    // UpdateConstantBufferはPassHで済んでいるので不要
    DrawFullscreenPass(destRTV, srcSRVIndex, kPsoNameV_,
        constantBufferResource_->GetGPUVirtualAddress());
}

void GaussianBlur::CreateConstantBuffer()
{
    constantBufferResource_ =
        Dict::DirectXBase::GetInstance()->CreateConstantBufferResource(sizeof(BlurParams));

    HRESULT hr = constantBufferResource_->Map(
        0, nullptr, reinterpret_cast<void**>(&constantBufferMappedData_));
    assert(SUCCEEDED(hr));

    *constantBufferMappedData_ = params_;
}

void GaussianBlur::UpdateConstantBuffer()
{
    *constantBufferMappedData_ = params_;
}

void GaussianBlur::RegisterPSOs()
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
        // [1] b0 : BlurParams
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

		return Dict::PSOManager::GetInstance()->CreateRootSignature(
			sigDesc, "GaussianBlur");
        };

    auto makeInputLayout = [](){
        return std::vector<D3D12_INPUT_ELEMENT_DESC>{};
        };

    Dict::PSOManager::PSOConfig configH{};
    configH.vertexShaderPath = L"resources/shaders/PostEffect/Fullscreen.VS.hlsl";
    configH.pixelShaderPath = L"resources/shaders/PostEffect/GaussianBlurH.PS.hlsl";
    configH.rootSignatureGenerator = makeRootSignature;
    configH.inputLayoutGenerator = makeInputLayout;
    configH.depthEnable = false;
    Dict::PSOManager::GetInstance()->RegisterPSOConfig(kPsoNameH_, configH);

    Dict::PSOManager::PSOConfig configV{};
    configV.vertexShaderPath = L"resources/shaders/PostEffect/Fullscreen.VS.hlsl";
    configV.pixelShaderPath = L"resources/shaders/PostEffect/GaussianBlurV.PS.hlsl";
    configV.rootSignatureGenerator = makeRootSignature;
    configV.inputLayoutGenerator = makeInputLayout;
    configV.depthEnable = false;
    Dict::PSOManager::GetInstance()->RegisterPSOConfig(kPsoNameV_, configV);
}
