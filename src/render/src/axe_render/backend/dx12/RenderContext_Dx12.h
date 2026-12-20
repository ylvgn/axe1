#pragma once

#if AXE_RENDER_HAS_DX12

#include <axe_render/RenderContext.h>
#include "Common_Dx12.h"

namespace axe {

class RenderContext_Dx12 : public RenderContext {
	AXE_RTTI_INFO(RenderContext_Dx12, RenderContext)
	using Util = Dx12Util;
public:
	RenderContext_Dx12(GpuDevice& device, const CreateDesc& desc);

	ComPtr<ID3D12RootSignature>		  m_rootSignature;
	ComPtr<ID3D12PipelineState>		  m_pipelineState;
	ComPtr<ID3D12GraphicsCommandList> m_commandList;
	ComPtr<ID3D12CommandAllocator>	  m_commandAllocator;

	// App resources.
	ComPtr<ID3D12Resource>			  m_vertexBuffer;
	D3D12_VERTEX_BUFFER_VIEW		  m_vertexBufferView;

	// Synchronization objects.
	HANDLE m_fenceEvent;
	ComPtr<ID3D12Fence> m_fence; // TODO Fence_Dx12
	UINT64 m_fenceValue;

	virtual void onBeginRender() final;
	virtual void onEndRender() final;

	GpuDevice_Dx12*				renderDevice();
	Dx12_ID3D12Device*			d3dDevice();
	Dx12_ID3D12CommandQueue*	d3dGraphicsCmdQueue() { return _graphicsCmdQueue; }

	virtual void onSetSwapChainFrameBufferSize(const Vec2i& newSize) final;
	virtual void onCommit(RenderCommandBuffer& cmdBuf) final;

	void onCmd_SetViewport			(RenderCommand_SetViewport& cmd);
	void onCmd_SetScissorRect		(RenderCommand_SetScissorRect& cmd);
	void onCmd_ClearFrameBuffers	(RenderCommand_ClearFrameBuffers& cmd);
	void onCmd_SwapBuffers			(RenderCommand_SwapBuffers& cmd);
	void onCmd_DrawCall				(RenderCommand_DrawCall& cmd);

private:
	void _test_LoadAssets();
	void _test_WaitForPreviousFrame();

	UPtr<SwapChain_Dx12>			_swapChain;
	ComPtr<Dx12_ID3D12CommandQueue> _graphicsCmdQueue;
	ComPtr<Dx12_ID3D12CommandQueue> _computeCmdQueue;
//	ComPtr<Dx12_ID3D12CommandQueue> _copyCmdQueue; // no use atm

}; // RenderContext_Dx12

} // namespace axe

#endif // AXE_RENDER_HAS_DX12