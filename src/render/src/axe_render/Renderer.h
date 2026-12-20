#pragma once

#include "RenderCommonBase.h"

namespace axe {

class Renderer_CreateDesc {
public:
	Renderer_CreateDesc() noexcept;

	RendererApi api;
	bool		multithread : 1;
}; // Renderer_CreateDesc


class Renderer : public RenderObject {
	AXE_RTTI_INFO(Renderer, RenderObject)
public:
	using CreateDesc = Renderer_CreateDesc;
	
	virtual ~Renderer() noexcept override;

	static Renderer*	 s_create(const CreateDesc& desc);
	static Renderer*	 s_instance();

	bool	multithread() const { return _multithread; }

	const Span<const RenderAdapterInfo> adapterInfos() const { return _adapterInfos; }

	const RenderAdapterInfo* findAdapterInfo(int i = 0) const { return _adapterInfos.inBound(i) ? &_adapterInfos[i] : nullptr; }

	static GpuDevice* s_rootDevice() 		  { auto* t = s_instance(); return t ? t->findDevice(0) : nullptr; }
	GpuDevice* 		  findDevice(int i) const { return _devices.inBound(i) ? _devices[i] : nullptr; }
	Span<GpuDevice*>  devices()				  { return _devices; }

	GpuDevice*	createGpuDevice(GpuDevice_CreateDesc& desc);
	void		onGpuDeviceDestroy(GpuDevice* device);

	AXE_RenderObject_LIST(AXE_Renderer_NewObject, AXE_EMPTY, =0)

protected:
	Renderer(const CreateDesc& desc) noexcept; // please create from Renderer::s_create

	virtual GpuDevice* onCreateGpuDevice(GpuDevice_CreateDesc& desc) = 0;

	Vector<RenderAdapterInfo, 1> _adapterInfos;
	Vector<GpuDevice*, 1>		 _devices;

private:
	bool _multithread : 1;
}; // Renderer


#define AXE_Renderer_InterfaceFunctions(API) \
	static GpuDevice_##API* s_rootDevice(); \
	GpuDevice_##API* Renderer_##API::findDevice(int i) const; \
	Span< GpuDevice_##API* > Renderer_##API::devices(); \
//----

#define AXE_Renderer_InterfaceFunctionsImpl(API) \
	GpuDevice_##API* Renderer_##API::s_rootDevice()				{ return static_cast<GpuDevice_##API*>(Base::s_rootDevice()); } \
	GpuDevice_##API* Renderer_##API::findDevice(int i) const	{ return static_cast<GpuDevice_##API*>(Base::findDevice(i)); } \
	Span< GpuDevice_##API* > Renderer_##API::devices() { \
		using DST = GpuDevice_##API*; \
		return Span<DST>(reinterpret_cast<DST*>(_devices.data()), _devices.size()); \
	} \
//----

} // namespace axe