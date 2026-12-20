#pragma once

#if AXE_RENDER_HAS_DX12

#include <axe_render/RenderCapabilities.h>
#include "Common_Dx12.h"

namespace axe {
/*
- Refs:
  - d3dx12_check_feature_support.h
*/

class Capabilities_Dx12 : public RenderCapabilities {
	AXE_RTTI_INFO(Capabilities_Dx12, RenderCapabilities)
	
	using Util = Dx12Util;
public:
	Capabilities_Dx12(GpuDevice_Dx12* device);

	template <class T> AXE_INLINE
	static void s_checkFeatureSupport(Dx12_ID3D12Device* device, D3D12_FEATURE eFeature, T& out) {
		AXE_DX12_THROWIF_HRESULT_ERROR(device->CheckFeatureSupport(eFeature, &out, sizeof(out)), device);
	}

	::D3D_FEATURE_LEVEL _d3dMaxFeatureLevel = static_cast<::D3D_FEATURE_LEVEL>(0);

private:
	void _checkTearing				(Dx12_IDXGIFactory* dxgiFactory);

	void _queryHighestFeatureLevel	(Dx12_ID3D12Device* d3dDevice);
	void _queryHighestShaderModel	(Dx12_ID3D12Device* d3dDevice);

	void _queryOptions				(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions1				(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions2				(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions3				(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions4				(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions5				(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions6				(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions7				(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions8				(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions9				(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions10			(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions11			(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions12			(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions13			(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions14			(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions15			(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions16			(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions17			(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions18			(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions19			(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions20			(Dx12_ID3D12Device* d3dDevice);
	void _queryOptions21			(Dx12_ID3D12Device* d3dDevice);

}; // Capabilities_Dx12

} // namespace axe

#endif // AXE_RENDER_HAS_DX12