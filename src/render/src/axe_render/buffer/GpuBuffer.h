#pragma once

#include "../RenderResource.h"

namespace axe {

class GpuBuffer_CreateDesc {
	static const constexpr size_t kByteStride = 16;
public:
	using Type = GpuBufferType;

	Type	type		= Type::None;
	size_t	bufferSize	= 0;
	size_t	byteStride	= kByteStride; // <-- byteStride: vertex/index no need this, only for Structured/ConstBuf
}; // GpuBuffer_CreateDesc


class GpuBuffer : public RenderResource {
	AXE_RTTI_INFO(GpuBuffer, RenderResource)
public:
	using Type		 = GpuBufferType;
	using CreateDesc = GpuBuffer_CreateDesc;

	static SPtr<This> s_new(/*const MemAllocRequest& req,*/ const CreateDesc& desc);
	
	using Base::Base;

	axeRenderResources_InterfaceFunctions(GpuBuffer)

	void create(const CreateDesc& desc);

	size_t	bufferSize() const { return _desc.bufferSize; }
	void	uploadToGpu(ByteSpan data, size_t offset = 0);

	const CreateDesc& desc() const { return _desc; }

protected:
	GpuBuffer(GpuDevice& device, const CreateDesc& desc) noexcept;
	
	virtual void onCreate(const CreateDesc& desc) = 0;
	virtual void onUploadToGpu(ByteSpan data, size_t offset) = 0;

	CreateDesc _desc;
}; // GpuBuffer

} // namespace axe