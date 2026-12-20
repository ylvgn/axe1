#pragma once

#include "../GpuDeviceObject.h"

namespace axe {

class RenderFence : public GpuDeviceObject {
	AXE_RTTI_INFO(RenderFence, GpuDeviceObject)
public:
	using Base::Base;

	bool isDone();

protected:
	virtual bool onCheckCompleted() = 0;

	AtomicInt8	_signaled{0};
}; // RenderFence

} // namespace axe