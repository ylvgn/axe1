#if AXE_RENDER_HAS_DX12

#include "Renderer_Dx12.h"
#include "GpuDevice_Dx12.h"
#include "RenderContext_Dx12.h"

namespace axe {

AXE_RenderObject_LIST(AXE_RenderSystem_NewObjectImpl, Dx12, override)

Renderer_Dx12::Renderer_Dx12(const CreateDesc& desc)
	: Base(desc)
{
	::HRESULT hr;
	UINT dxgiFactoryFlags = 0;

#if AXE_RENDER_DEBUG_LAYER
	dxgiFactoryFlags |= DXGI_CREATE_FACTORY_DEBUG;
#endif

	{
#if AXE_RENDER_DEBUG_LAYER
		ComPtr<ID3D12Debug> d3dDebug;
		hr = ::D3D12GetDebugInterface(IID_PPV_ARGS(d3dDebug.ptrForInit()));
		AXE_DX12_THROWIF_HRESULT_ERROR(hr);

		hr = d3dDebug->QueryInterface(IID_PPV_ARGS(_d3dDebug.ptrForInit()));
		AXE_DX12_THROWIF_HRESULT_ERROR(hr);
#endif
		// Optional: Enable Debug Layer
		setDebugLayer(true);
		// Optional: Enable GPU-Based Validation (GBV)
		setGpuBasedValidation(true);
		// Optional: Enable detect synchronization issues between multiple command queues.
		setSyncCommandQueueValidation(true);
	}

	hr = ::CreateDXGIFactory2(dxgiFactoryFlags, IID_PPV_ARGS(_dxgiFactory.ptrForInit()));
	AXE_DX12_THROWIF_HRESULT_ERROR(hr);

	_getHardwareAdapterBasicInfo();
}

void Renderer_Dx12::setDebugLayer(bool isEnable) {
#if AXE_RENDER_DEBUG_LAYER
	// Enable the debug layer (requires the Graphics Tools "optional feature" from Windows Settings > System > Optional features).
	// NOTE: Enabling the debug layer after device creation will invalidate the active device.
	if (isEnable) {
		_d3dDebug->EnableDebugLayer();
	} else {
		ComPtr<ID3D12Debug4> d3dDebug4;
		if (SUCCEEDED(_d3dDebug->QueryInterface(IID_PPV_ARGS(d3dDebug4.ptrForInit())))) {
			d3dDebug4->DisableDebugLayer(); // require ID3D12Debug4
		}
	}
#endif
}

void Renderer_Dx12::setGpuBasedValidation(bool isEnable, ::D3D12_GPU_BASED_VALIDATION_FLAGS flags) {
#if AXE_RENDER_DEBUG_LAYER
	AXE_ASSERT(_d3dDebug != nullptr);

	_d3dDebug->SetEnableGPUBasedValidation(isEnable); // require ID3D12Debug1
	

	{ // set flags
		ComPtr<ID3D12Debug3> d3dDebug3;
		if (SUCCEEDED(_d3dDebug->QueryInterface(IID_PPV_ARGS(d3dDebug3.ptrForInit())))) {
			d3dDebug3->SetGPUBasedValidationFlags(flags); // require ID3D12Debug3
		}
	}
#endif
}

void Renderer_Dx12::setSyncCommandQueueValidation(bool isEnable) {
#if AXE_RENDER_DEBUG_LAYER
	_d3dDebug->SetEnableSynchronizedCommandQueueValidation(isEnable);
#endif
}

void Renderer_Dx12::Helper::forEachDXGIAdapter(ForEachDXGIAdapterHandler func) {
	AXE_ASSERT(func != nullptr);

	auto* renderer	  = Renderer_Dx12::s_instance();
	auto* dxgiFactory = renderer->dxgiFactory();
	AXE_ASSERT(dxgiFactory != nullptr);

	::HRESULT			  hr;
	::DXGI_GPU_PREFERENCE gpuPreference = DXGI_GPU_PREFERENCE_UNSPECIFIED;

	for (::UINT i = 0;; ++i) {
		ComPtr<IDXGIAdapter> dxgiAdapter;
		hr = dxgiFactory->EnumAdapterByGpuPreference(i
			, gpuPreference
			, IID_PPV_ARGS(dxgiAdapter.ptrForInit())
		);

		if (DXGI_ERROR_NOT_FOUND == hr)
			break;

		if (!Util::isValid(hr))
		{
			AXE_LOG_ERROR("[forEachDXGIAdapter] error: {}", Dx12_HRESULT_String(hr, nullptr));
			continue;
		}

		if ( func(dxgiAdapter) ) {
			// return true will early exit
			break;
		}
	}
}

void Renderer_Dx12::_getHardwareAdapterBasicInfo() {
	Helper::forEachDXGIAdapter([this](IDXGIAdapter* dxgiAdapter) {
		::HRESULT hr;

		ComPtr<Dx12_IDXGIAdapter> adapter;
		hr = dxgiAdapter->QueryInterface(IID_PPV_ARGS(adapter.ptrForInit()));
		if (!Util::isValid(hr))
			return false;

		::DXGI_ADAPTER_DESC3 desc;
		adapter->GetDesc3(&desc);

		// Check adapter capabilities
		if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
		{
			// Skip software adapters
			// Don't select the Basic Render Driver adapter.
			// If you want a software adapter, pass in "/warp" on the command line.
			return false;
		}

		// Check to see if the adapter supports Direct3D 12.0, but don't create the actual device yet.
		hr = ::D3D12CreateDevice(adapter, D3D_FEATURE_LEVEL_12_0, _uuidof(decltype(adapter)), nullptr);
		if (!Util::isValid(hr))
			return false;

		auto& adapterInfo = _adapterInfos.emplace_back();

		UtfUtil::convert(adapterInfo.name, desc.Description);
		adapterInfo.memorySize = desc.DedicatedVideoMemory;

		AXE_LOG("Dx12 Adapter = {}\n"
				"    SubSysId = {}\n"
				"    Revision = {}\n"
				"    VendorId = 0x{:0X}\n"
				"    DeviceId = 0x{:0X}\n"
				"    Adapter LUID = {}\n"
				"    Video  Memory = {}MB\n"
				"    System Memory = {}MB\n"
				"    Shared Memory = {}MB\n"
				"    Flags = 0x{:08X}\n"
				"    ===== Monitor Info =====",
				adapterInfo.name
			  , desc.SubSysId
			  , desc.Revision
			  , desc.VendorId
			  , desc.DeviceId
			  , desc.AdapterLuid
			  , Math::byteToM(desc.DedicatedVideoMemory)
			  , Math::byteToM(desc.DedicatedSystemMemory)
			  , Math::byteToM(desc.SharedSystemMemory)
			  , enumInt(desc.Flags)
		);

		UINT outputIndex = 0;
		ComPtr<IDXGIOutput> dxgiOutput;
		while (adapter->EnumOutputs(outputIndex++, dxgiOutput.ptrForInit()) == S_OK)
		{
			ComPtr<Dx12_IDXGIOutput> output;
			if (!dxgiOutput.As(&output))
				continue;

			::DXGI_OUTPUT_DESC1 outputDesc;
			output->GetDesc1(&outputDesc);

			Rect2f desktopCoordinates;
			Util::convert(desktopCoordinates, outputDesc.DesktopCoordinates);

			AXE_LOG("    Monitor {} - {}x{}\n"
					"        Virtual Screen Pos: ({}, {})\n"
					"        HDR: {}\n"
					"        BPP: {}\n"
					"        Min Lum: {}\n"
					"        Max Lum: {}\n"
					"        MaxFFL: {}\n",
				outputIndex
			  , desktopCoordinates.w, desktopCoordinates.h
			  , desktopCoordinates.x, desktopCoordinates.y
			  , outputDesc.ColorSpace == DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020 ? "Yes" : "No"
			  , outputDesc.BitsPerColor
			  , outputDesc.MinLuminance
			  , outputDesc.MaxLuminance
			  , outputDesc.MaxFullFrameLuminance);
		}

		return false;
	});
}

#if AXE_RENDER_DEBUG_LAYER
Renderer_Dx12::LiveObjectReporter::~LiveObjectReporter() {
	ComPtr<Dx12_IDXGIDebug> dxgiDebug;
	if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(dxgiDebug.ptrForInit()))))
	{
		ComPtr<IDXGIInfoQueue> pInfoQueue;
		if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(pInfoQueue.ptrForInit())))) {
			pInfoQueue->ClearStoredMessages(DXGI_DEBUG_ALL);
			dxgiDebug->ReportLiveObjects(DXGI_DEBUG_ALL, DXGI_DEBUG_RLO_ALL);
			AXE_ASSERT(pInfoQueue->GetNumStoredMessages(DXGI_DEBUG_ALL) == 0);
		}
	}
}
#endif

GpuDevice_Dx12* Renderer_Dx12::findDevice(int i) const {
	return static_cast<GpuDevice_Dx12*>(Base::findDevice(i));
}

Span< GpuDevice_Dx12* > Renderer_Dx12::devices() {
	using DST = GpuDevice_Dx12*;
	return Span<DST>(reinterpret_cast<DST*>(_devices.data()), _devices.size());
}

Dx12_ID3D12Device* Renderer_Dx12::d3dDevice(int i) {
	auto* p = findDevice(i);
	return p ? p->d3dDevice() : nullptr;
}

GpuDevice* Renderer_Dx12::onCreateGpuDevice(GpuDevice_CreateDesc& desc) {
	return new GpuDevice_Dx12(desc);
}

} // namespace axe

#endif // AXE_RENDER_HAS_DX12
