#pragma once

#include "GpuDeviceObject.h"

namespace axe {

class GpuDevice_CreateDesc : public Renderer_CreateDesc {
	AXE_TYPE_INFO(GpuDevice_CreateDesc, Renderer_CreateDesc)
public:
	GpuDevice_CreateDesc() noexcept;
	GpuDevice_CreateDesc(const RenderAdapterInfo& info) noexcept;

	const RenderAdapterInfo* adapterInfo = nullptr;
	bool 					 vsync					: 1;
	bool 					 useWarpDeviceFallback	: 1;
}; // GpuDevice_CreateDesc


class GpuDevice : public RenderObject {
	AXE_RTTI_INFO(GpuDevice, RenderObject)
public:
	using CreateDesc = GpuDevice_CreateDesc;

	~GpuDevice() noexcept;

	RenderCapabilities* capabilities()	const	{ return _capabilities; }

	AXE_NODISCARD UPtr<GpuBuffer> createGpuBuffer(const GpuBuffer_CreateDesc& desc);

	RendererApi			api()			const	{ return _desc.api; }
	bool				vsync()			const	{ return _desc.vsync; }
	bool				multithread()	const	{ return _desc.multithread; }

protected:
	GpuDevice(CreateDesc& desc) noexcept; // please create from Renderer::createDevice

	virtual UPtr<GpuBuffer> onCreateGpuBuffer(const GpuBuffer_CreateDesc& desc);

	RenderCapabilities* _capabilities = nullptr;
private:
	CreateDesc _desc;
}; // GpuDevice

} // namespace axe

