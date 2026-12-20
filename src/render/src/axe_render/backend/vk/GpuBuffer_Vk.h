#pragma once

#if AXE_RENDER_HAS_VK

#include <axe_render/buffer/GpuBuffer.h>
#include "AXE_Vulkan.h"

namespace axe {

class GpuDevice_Vk;

class GpuBuffer_Vk : public GpuBuffer {
	AXE_RTTI_INFO(GpuBuffer_Vk, GpuBuffer)
public:
	using Base::Base;
	
	GpuBuffer_Vk(GpuDevice& device, const CreateDesc& desc);

	GpuDevice_Vk*				renderDevice();
	AXE_VmaBuffer&			vmaBuffer()			{ return _buffer; }
	const AXE_VmaBuffer&	vmaBuffer() const	{ return _buffer; }
	::VkBuffer				vkBuffer()	const	{ return _buffer.handle(); }

protected:
	virtual void onCreate(const CreateDesc& desc) final;
	virtual void onUploadToGpu(ByteSpan data, size_t offset) final;

private:
	AXE_VmaBuffer _buffer;
}; // GpuBuffer_Vk

} // namespace axe

#endif // AXE_RENDER_HAS_VK
