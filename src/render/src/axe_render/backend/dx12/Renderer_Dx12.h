#pragma once

#if AXE_RENDER_HAS_DX12

#include <axe_render/Renderer.h>
#include "Common_Dx12.h"

namespace axe {

class Renderer_Dx12 : public Renderer {
	AXE_RTTI_INFO(Renderer_Dx12, Renderer)
	using Util = Dx12Util;
public:
	AXE_DOWNCAST_GET_INSTANCE()

	Renderer_Dx12(const CreateDesc& desc);

	static Dx12_ID3D12Device* s_d3dDevice() { auto* t = s_instance(); return t ? t->d3dDevice(0) : nullptr; }

	virtual GpuDevice* onCreateGpuDevice(GpuDevice_CreateDesc& desc) final;

	GpuDevice_Dx12*	   findDevice(int i) const;
	Span<GpuDevice_Dx12*> devices();

	Dx12_IDXGIFactory* dxgiFactory() { return _dxgiFactory; }
	Dx12_ID3D12Device* d3dDevice(int i = 0);

	struct Helper {
		Helper() = delete;

		using ForEachDXGIAdapterHandler = AXE_FUNC<bool(IDXGIAdapter*)>;

		static void forEachDXGIAdapter(ForEachDXGIAdapterHandler func);
	}; // Helper

	void setDebugLayer(bool isEnable);
	void setGpuBasedValidation(bool isEnable, ::D3D12_GPU_BASED_VALIDATION_FLAGS flags = D3D12_GPU_BASED_VALIDATION_FLAGS_NONE);
	void setSyncCommandQueueValidation(bool isEnable);

#if AXE_RENDER_DEBUG_LAYER
	Dx12_ID3D12Debug*  d3dDebug() { return _d3dDebug; }
#endif
protected:
	AXE_RenderObject_LIST(AXE_RenderSystem_NewObject, Dx12, override)
private:
#if AXE_RENDER_DEBUG_LAYER
	struct LiveObjectReporter
	{
		// At application shutdown will auto called this destructor, for tracking DXGI/D3D resource leaks
		~LiveObjectReporter();
	} _internalReporter;
#endif

	void _getHardwareAdapterBasicInfo();

	ComPtr<Dx12_IDXGIFactory> _dxgiFactory;
#if AXE_RENDER_DEBUG_LAYER
	ComPtr<Dx12_ID3D12Debug>  _d3dDebug;
#endif
}; // Renderer_Dx12

} // namespace axe

#endif // AXE_RENDER_HAS_DX12
