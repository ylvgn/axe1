#if AXE_RENDER_HAS_VK

#include "GpuBuffer_Vk.h"
#include "GpuDevice_Vk.h"

namespace axe {

GpuBuffer_Vk::GpuBuffer_Vk(GpuDevice& device, const CreateDesc& desc)
	: Base(device, desc)
{
}

GpuDevice_Vk* GpuBuffer_Vk::renderDevice() {
	return static_cast<GpuDevice_Vk*>(_device);
}

void GpuBuffer_Vk::onCreate(const CreateDesc& desc) {
	if (desc.bufferSize <= 0) {
		AXE_THROW_ERROR("GpuBuffer_Vk: bufferSize <= 0");
	}
	_buffer.create(renderDevice()->vkDevice(), desc.type, axe_safe_cast_from(desc.bufferSize));
}

void GpuBuffer_Vk::onUploadToGpu(ByteSpan data, size_t offset) {
	if (data.empty())
		return;
	renderDevice()->vkDevice().uploadToBuffer(_buffer, data, static_cast<VkDeviceSize>(offset));
}

} // namespace axe

#endif // AXE_RENDER_HAS_VK
