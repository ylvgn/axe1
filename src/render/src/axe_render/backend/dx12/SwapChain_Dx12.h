#pragma once

#if AXE_RENDER_HAS_DX12

#include <axe_render/synchronized/RenderSwapChain.h>
#include "Common_Dx12.h"
#include "DescripterHeap_Dx12.h"

namespace axe {

#if 0
#pragma mark ========= SwapChain_Dx12__Format ============
#endif
class SwapChain_Dx12__Format {
public:
	explicit SwapChain_Dx12__Format() = default;
	explicit SwapChain_Dx12__Format(MonitorDisplayMode mode) noexcept { set(mode); }

	void set(MonitorDisplayMode mode);

	::DXGI_COLOR_SPACE_TYPE   colorSpaceFormat;
	::DXGI_FORMAT			  swapChainFormat;
}; // SwapChain_Dx12__Format


#if 0
#pragma mark ========= SwapChain_Dx12 ============
#endif
class SwapChain_Dx12 : public RenderSwapChain {
	AXE_RTTI_INFO(SwapChain_Dx12, RenderSwapChain)
	using Format = SwapChain_Dx12__Format;
	using Util = Dx12Util;
public:
	using Base::Base;
	using Base::kMinFrameSize;

	~SwapChain_Dx12() { destroy(); }

	void create(RenderContext_Dx12* context);
	void destroy();

	virtual void OnResizeOrMove(const Vec2i& newSize) final;

	Dx12_IDXGISwapChain*		d3dSwapChain()	{ return _d3dSwapChain; }
	Dx12_ID3D12Resource*		d3dRTV()		{ return _renderTargets[_curImageIdx]; }
	Dx12_ID3D12DescriptorHeap*	d3dHeap()		{ return _rtvHeap; }
	DescriptorHandle_Dx12		d3dRTVHandle();
	Dx12_ID3D12Device*			d3dDevice();

	RenderContext_Dx12*			renderContext();

	void present();

private:
	void _createRenderTargetView();
	void _releaseRenderTargetView();

	void _refreshCurImageIndex();

	bool _isDisplaySupportsHDR() const;

	Format _format; // TODO

	::HANDLE _waitableEvent = nullptr;

	ComPtr<Dx12_IDXGISwapChain>			_d3dSwapChain;
	ComPtr<Dx12_ID3D12Resource>			_renderTargets[kFrameBufferCount];
	ComPtr<Dx12_ID3D12DescriptorHeap>	_rtvHeap;
	UINT								_rtvDescriptorSize;
}; // SwapChain_Dx12

} // namespace axe

#endif // AXE_RENDER_HAS_DX12