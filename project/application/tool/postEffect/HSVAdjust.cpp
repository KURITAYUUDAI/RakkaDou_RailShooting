#include "HSVAdjust.h"
#include "DirectXBase.h"
#include "PSOManager.h"
#include "SrvManager.h"
#include "Logger.h"

#include <cassert>

void HSVAdjust::Initialize(uint32_t width, uint32_t height)
{
	(void)width;
	(void)height;
	CreateConstantBuffer();
	RegisterPSOs();
}

void HSVAdjust::Finalize()
{
}

std::vector<Dict::PostEffect::PassFunc> HSVAdjust::GetPasses()
{
	return { [this](D3D12_CPU_DESCRIPTOR_HANDLE destRTV, uint32_t srcSRVIndex)
		{ Pass(srcSRVIndex, destRTV); } };
}

std::vector<std::vector<Dict::PostEffect::PassBarrier>> HSVAdjust::GetBarriers()
{
	return {};
}

void HSVAdjust::Pass(
	uint32_t srcSRVIndex, D3D12_CPU_DESCRIPTOR_HANDLE destRTV)
{
	UpdateConstantBuffer();
	DrawFullscreenPass(destRTV, srcSRVIndex, kPsoName_,
		constantBufferResource_->GetGPUVirtualAddress());
}

void HSVAdjust::CreateConstantBuffer()
{
	constantBufferResource_ = Dict::DirectXBase::GetInstance()->
		CreateConstantBufferResource(sizeof(Param));
	const HRESULT result = constantBufferResource_->Map(
		0, nullptr, reinterpret_cast<void**>(&constantBufferMappedData_));
	assert(SUCCEEDED(result));
	*constantBufferMappedData_ = param_;
}

void HSVAdjust::RegisterPSOs()
{
	auto makeRootSignature = []() -> ComPtr<ID3D12RootSignature>
	{
		D3D12_DESCRIPTOR_RANGE srvRange{};
		srvRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
		srvRange.NumDescriptors = 1;
		srvRange.BaseShaderRegister = 0;
		srvRange.OffsetInDescriptorsFromTableStart =
			D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

		D3D12_ROOT_PARAMETER parameters[2]{};
		parameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
		parameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
		parameters[0].DescriptorTable.pDescriptorRanges = &srvRange;
		parameters[0].DescriptorTable.NumDescriptorRanges = 1;
		parameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
		parameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
		parameters[1].Descriptor.ShaderRegister = 0;

		D3D12_STATIC_SAMPLER_DESC sampler =
			Dict::PSOManager::GetInstance()->GetDefaultStaticSamplerDesc();
		sampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
		sampler.AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
		sampler.AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
		sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;

		D3D12_ROOT_SIGNATURE_DESC description{};
		description.NumParameters = _countof(parameters);
		description.pParameters = parameters;
		description.NumStaticSamplers = 1;
		description.pStaticSamplers = &sampler;
		description.Flags =
			D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

		return Dict::PSOManager::GetInstance()->CreateRootSignature(description);
	};

	Dict::PSOManager::PSOConfig config{};
	config.vertexShaderPath = L"resources/shaders/PostEffect/Fullscreen.VS.hlsl";
	config.pixelShaderPath = L"resources/shaders/PostEffect/HSVAdjust.PS.hlsl";
	config.rootSignatureGenerator = makeRootSignature;
	config.inputLayoutGenerator = []()
		{ return std::vector<D3D12_INPUT_ELEMENT_DESC>{}; };
	config.depthEnable = false;
	Dict::PSOManager::GetInstance()->RegisterPSOConfig(kPsoName_, config);
}

void HSVAdjust::UpdateConstantBuffer()
{
	*constantBufferMappedData_ = param_;
}
