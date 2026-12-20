#include "GpuDevice.h"
#include "Renderer.h"
#include <axe_render/buffer/GpuBuffer.h>

namespace axe {

GpuDevice_CreateDesc::GpuDevice_CreateDesc() noexcept
	: Base()
	, adapterInfo(nullptr) 
	, vsync(true)
	, useWarpDeviceFallback(false)
{
}

GpuDevice_CreateDesc::GpuDevice_CreateDesc(const RenderAdapterInfo& info) noexcept
	: GpuDevice_CreateDesc()
{
	adapterInfo = &info;
}

GpuDevice::GpuDevice(CreateDesc& desc) noexcept
	: _desc(desc)
{
}

GpuDevice::~GpuDevice() noexcept {
	auto* renderer = Renderer::s_instance();
	renderer->onGpuDeviceDestroy(this);
}

UPtr<GpuBuffer> GpuDevice::createGpuBuffer(const GpuBuffer_CreateDesc& desc) {
	auto buf = onCreateGpuBuffer(desc);
	if (buf) {
		buf->create(desc);
	}
	return buf;
}

UPtr<GpuBuffer> GpuDevice::onCreateGpuBuffer(const GpuBuffer_CreateDesc& desc) {
	AXE_ASSERT_NOT_IMPLEMENTED();
	return nullptr;
}

} // namespace axe
