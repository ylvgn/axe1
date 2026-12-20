#if AXE_RENDER_HAS_DX12

#if AXE_OS_WINDOWS
	#include <axe_core/native_ui/win32/NativeUI_Win32_Common.h>
#endif

#include "Common_Dx12.h"
#include "Renderer_Dx12.h"
#include "GpuDevice_Dx12.h"

namespace axe {

Dx12_HRESULT_String::Dx12_HRESULT_String(::HRESULT errorCode, ID3D12Device* pDevice) {
	::HRESULT hr;
	::LPWSTR tmp;

	if (0 != FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM,
						   NULL,
						   errorCode,
						   MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
						   (::LPTSTR)&tmp,
						   0,
						   NULL))
	{
		if (tmp)
		{
			UtfUtil::convert(_str, tmp);
		}
		::LocalFree(tmp);
	}

	if (errorCode == DXGI_ERROR_DEVICE_REMOVED && pDevice)
	{
		ComPtr<Dx12_ID3D12InfoQueue> pInfo;
		hr = pDevice->QueryInterface(pInfo.ptrForInit());
		if (Util::isValid(hr) && pInfo) {
			_str += "Validation Layer: \n";
			for (::UINT64 i = 0; i < pInfo->GetNumStoredMessages(); ++i)
			{
				size_t messageLength = 0;
				pInfo->GetMessage(i, nullptr, &messageLength);

				::D3D12_MESSAGE* pMessage = (::D3D12_MESSAGE*)malloc(messageLength);
				pInfo->GetMessage(i, pMessage, &messageLength);

				if (pMessage->pDescription)
					_str += StrView(pMessage->pDescription);
				_str += "\n";
				::free(pMessage);
			}
		}

		hr = pDevice->GetDeviceRemovedReason();
		auto DRED = Dx12_HRESULT_String(hr, nullptr);
		_str += "\nDRED: ";
		_str += DRED._str;
	}
}

void Dx12_HRESULT_String::onFormat(fmt::format_context& ctx) const {
	fmt::format_to(ctx.out(), "{}", _str);
}

Renderer_Dx12* Dx12Util::renderer() {
	return Renderer_Dx12::s_instance();
}

Dx12_IDXGIFactory* Dx12Util::dxgiFactory() {
	return renderer()->dxgiFactory();
}

GpuDevice_Dx12* Dx12Util::rootDevice() {
	return static_cast<GpuDevice_Dx12*>(Renderer::s_rootDevice());
}

void Dx12Util::setDebugName(::ID3D12Object* pObject, StrView name) {
	if (pObject) {
		AXE_DX12_THROWIF_HRESULT_ERROR(
			pObject->SetPrivateData(WKPDID_D3DDebugObjectName
									, static_cast<::UINT>(name.size())
									, name.data()) // The data(name) stored in the device internal.
		);
	}
}

static constexpr GUID kResourceCallstackGUID = {
	0xe8241f90,
	0xff0a,
	0x4dd4,
	{ 0xaa, 0xf5, 0xb4, 0x53, 0xe1, 0x91, 0x96, 0x5e }
};
void Dx12Util::setResourceCallstack(::ID3D12Object* pObject) {
	AXE_ASSERT(pObject != nullptr);

	Callstack<6> callstack;
	callstack.Trace(1);
	pObject->SetPrivateData(kResourceCallstackGUID, sizeof(callstack), &callstack);
}

bool Dx12Util::getResourceCallstack(Callstack<6>& outCallstack, ::ID3D12Object* pObject) {
	AXE_ASSERT(pObject != nullptr);

	auto size = static_cast<::UINT>(sizeof(outCallstack));
	return SUCCEEDED((pObject->GetPrivateData(kResourceCallstackGUID, &size, &outCallstack)));
}

} // namespace axe

#endif // AXE_RENDER_HAS_DX12

