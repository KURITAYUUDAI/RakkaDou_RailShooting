#include "PostEffect.h"
#include "DirectXBase.h"
#include "PSOManager.h"
#include "SrvManager.h"
#include <cassert>

namespace Dict
{

// ---------------------------------------------------------------
//  リソースバリアヘルパー
// ---------------------------------------------------------------
void PostEffect::TransitionResource(
    ID3D12GraphicsCommandList* cmdList,
    ID3D12Resource* resource,
    D3D12_RESOURCE_STATES      before,
    D3D12_RESOURCE_STATES      after)
{
    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
    barrier.Transition.pResource = resource;
    barrier.Transition.StateBefore = before;
    barrier.Transition.StateAfter = after;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    cmdList->ResourceBarrier(1, &barrier);
}

void PostEffect::BeginFullscreenPass(
	D3D12_CPU_DESCRIPTOR_HANDLE destinationRtv,
	uint32_t sourceSrvIndex,
	const std::string& psoName)
{
	auto* commandList = DirectXBase::GetInstance()->GetCommandList();
	auto* srvManager = SrvManager::GetInstance();
	const float clearColor[4] = {
		kClearColor_.x,
		kClearColor_.y,
		kClearColor_.z,
		kClearColor_.w,
	};

	commandList->ClearRenderTargetView(destinationRtv, clearColor, 0, nullptr);
	commandList->OMSetRenderTargets(1, &destinationRtv, FALSE, nullptr);

	const PSOManager::PSOData& pso = PSOManager::GetInstance()->GetPSOData(
		psoName,
		PSOManager::BlendMode::None,
		PSOManager::FillMode::kSolid);
	commandList->SetGraphicsRootSignature(pso.rootSignature.Get());
	commandList->SetPipelineState(pso.pipelineState.Get());
	srvManager->PreDraw();
	commandList->SetGraphicsRootDescriptorTable(
		0, srvManager->GetGPUDescriptorHandle(sourceSrvIndex));
}

void PostEffect::DrawFullscreenTriangle()
{
	auto* commandList = DirectXBase::GetInstance()->GetCommandList();
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	commandList->DrawInstanced(3, 1, 0, 0);
}

void PostEffect::DrawFullscreenPass(
	D3D12_CPU_DESCRIPTOR_HANDLE destinationRtv,
	uint32_t sourceSrvIndex,
	const std::string& psoName)
{
	BeginFullscreenPass(destinationRtv, sourceSrvIndex, psoName);
	DrawFullscreenTriangle();
}

void PostEffect::DrawFullscreenPass(
	D3D12_CPU_DESCRIPTOR_HANDLE destinationRtv,
	uint32_t sourceSrvIndex,
	const std::string& psoName,
	D3D12_GPU_VIRTUAL_ADDRESS constantBufferAddress)
{
	BeginFullscreenPass(destinationRtv, sourceSrvIndex, psoName);
	DirectXBase::GetInstance()->GetCommandList()->SetGraphicsRootConstantBufferView(
		1, constantBufferAddress);
	DrawFullscreenTriangle();
}

} // namespace Dict
