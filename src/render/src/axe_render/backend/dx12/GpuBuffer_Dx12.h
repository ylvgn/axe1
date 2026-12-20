#pragma once

#if AXE_RENDER_HAS_DX12

#include <axe_render/buffer/GpuBuffer.h>
#include "Common_Dx12.h"

namespace axe {

class GpuBuffer_Dx12 : public GpuBuffer {
	AXE_RTTI_INFO(GpuBuffer_Dx12, GpuBuffer)
public:
	using Base::Base;

	GpuBuffer_Dx12(GpuDevice& device, const CreateDesc& desc);
	
	//Dx12_ID3DBuffer* d3dBuf() { return _d3dBuf; }

protected:
	virtual void onCreate(const CreateDesc& desc) final;
	virtual void onUploadToGpu(ByteSpan data, size_t offset) final;
private:
	//ComPtr<Dx12_ID3DBuffer> _d3dBuf;

}; // GpuBuffer_Dx12

} // namespace axe

#endif // AXE_RENDER_HAS_DX12