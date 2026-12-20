#pragma once

#if AXE_RENDER_HAS_VK

#include <axe_render/Renderer.h>
#include "AXE_Vulkan.h"

namespace axe {

class Renderer_Vk : public Renderer {
	AXE_RTTI_INFO(Renderer_Vk, Renderer)
public:
	AXE_DOWNCAST_GET_INSTANCE()
	AXE_Renderer_InterfaceFunctions(Vk)
	
	Renderer_Vk(const CreateDesc& desc);

	::VkDevice				  vkDevice(int i);
	AXE_VkPhysicalDeviceList& physicalDeviceList()	{ return _gpuList; }
	AXE_VkInstance&			  vkInst()				{ return _vkInst; }
protected:
	AXE_RenderObject_LIST(AXE_Renderer_NewObject, Vk, override)
	virtual GpuDevice* onCreateGpuDevice(GpuDevice_CreateDesc& desc) final;
private:
	void _createVkInstance();
	void _getHardwareAdapterBasicInfo();
	
	AXE_VkInstance				_vkInst;
	AXE_VkPhysicalDeviceList	_gpuList;
}; // Renderer_Vk

} // namespace axe

#endif // AXE_TRY_USE_VK
