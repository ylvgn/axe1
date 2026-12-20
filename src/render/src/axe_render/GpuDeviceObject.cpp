#include "GpuDeviceObject.h"

namespace axe {

GpuDeviceObject::GpuDeviceObject(GpuDevice& device) noexcept
	: _device(&device)
{
}

GpuDevice* GpuDeviceObject::device() const {
	return _device;
}

} // namespace axe

