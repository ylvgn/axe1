#pragma once

#if AXE_RENDER_HAS_VK

#include <axe_render/GpuDevice.h>
#include "AXE_Vulkan.h"

namespace axe {

class GpuDevice_Vk : public GpuDevice {
	AXE_RTTI_INFO(GpuDevice_Vk, GpuDevice)
	using Util = VkUtil;
public:
	GpuDevice_Vk(CreateDesc& desc);

	operator ::VkDevice()					{ return _device; }
	operator ::VkPhysicalDevice()			{ return _phyDev ? _phyDev->handle() : VK_NULL_HANDLE; }
	operator ::VkInstance()					{ return vkInst(); }
	
	::VkInstance			vkInst()			{ return _phyDev->inst(); }
	AXE_VkDevice&			vkDevice()			{ return _device; }
	AXE_VkPhysicalDevice*	physicalDevice()	{ return _phyDev; }

protected:
	virtual UPtr<GpuBuffer> onCreateGpuBuffer(const GpuBuffer_CreateDesc& desc) final;

private:
	AXE_VkDevice			_device;
	AXE_VkPhysicalDevice*	_phyDev = nullptr;
}; // GpuDevice_Vk

} // namespace axe

#endif // AXE_RENDER_HAS_VK