#pragma once

#include "Renderer.h"

namespace axe {

class GpuDeviceObject : public RenderObject {
	AXE_RTTI_INFO(GpuDeviceObject, Object)
public:
	GpuDeviceObject(GpuDevice& device = *Renderer::s_rootDevice()) noexcept;

	GpuDevice* device() const;

protected:
	GpuDevice* _device = nullptr;
}; // GpuDeviceObject

} // namespace axe