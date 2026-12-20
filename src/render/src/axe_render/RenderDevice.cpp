#include "RenderDevice.h"
#include "Renderer.h"
#include <axe_render/buffer/RenderGpuBuffer.h>

namespace axe {

RenderDevice_CreateDesc::RenderDevice_CreateDesc() noexcept
	: Base()
	, adapterInfo(nullptr) 
	, vsync(true)
	, useWarpDeviceFallback(false)
{
}

RenderDevice_CreateDesc::RenderDevice_CreateDesc(const RenderAdapterInfo& info) noexcept
	: RenderDevice_CreateDesc()
{
	adapterInfo = &info;
}

RenderDevice::RenderDevice(CreateDesc& desc) noexcept
	: _desc(desc)
{
}

RenderDevice::~RenderDevice() noexcept {
	auto* renderer = Renderer::s_instance();
	renderer->onRenderDeviceDestroy(this);
}

UPtr<RenderGpuBuffer> RenderDevice::createGpuBuffer(const RenderGpuBuffer_CreateDesc& desc) {
	auto buf = onCreateGpuBuffer(desc);
	if (buf) {
		buf->create(desc);
	}
	return buf;
}

UPtr<RenderGpuBuffer> RenderDevice::onCreateGpuBuffer(const RenderGpuBuffer_CreateDesc& desc) {
	AXE_ASSERT_NOT_IMPLEMENTED();
	return nullptr;
}

} // namespace axe
