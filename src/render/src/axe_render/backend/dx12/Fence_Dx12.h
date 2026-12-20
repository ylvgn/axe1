#pragma once

#if AXE_RENDER_HAS_DX12

#include <axe_render/synchronized/RenderFence.h>
#include "Common_Dx12.h"

namespace axe {

#if 0
#pragma mark ========= Fence_Dx12 ============
#endif

class Fence_Dx12 : public RenderFence {
	AXE_RTTI_INFO(Fence_Dx12, RenderFence)
	using Util = Dx12Util;
public:
	using Base::Base;

	~Fence_Dx12() { destroy(); }

	virtual bool onCheckCompleted() override;

	void create(GpuDevice_Dx12* device);
	void destroy();

	Dx12_ID3D12Fence* d3dFence() { return _d3dFence; }
protected:
	ComPtr<Dx12_ID3D12Fence> _d3dFence;
	::HANDLE				 _onGpuCompletedEvent;
}; // Fence_Dx12


#if 0
#pragma mark ========= FencePool_Dx12 ============
#endif
class FencePool_Dx12 : public NonCopyable {
	using Util = Dx12Util;
public:
	class Fence : public Fence_Dx12 {
		AXE_RTTI_INFO(Fence, Fence_Dx12)
		using Util = Dx12Util;
	friend class FencePool_Dx12;
	public:
		void create(const SrcLoc& srcLoc);

		virtual bool onCheckCompleted() final;

		void cpuWait();

		void gpuSignal(::ID3D12CommandQueue* d3dCmdQueue);
		void gpuWait(::ID3D12CommandQueue* d3dCmdQueue);
	protected:
		Fence::Fence(GpuDevice_Dx12& device) noexcept;
	private:
		Fence() = delete;
		void resetFenceValue();
		bool _isCpuWaiting();
	}; // Fence

	FencePool_Dx12();

    ~FencePool_Dx12() { destroy(); }

    void create(GpuDevice_Dx12* device);
	void destroy();

    Fence*	acquire(const SrcLoc& srcLoc);
	void	release(Fence* fence);

	void cpuWaitAll();

private:
	void		_pushBackToIdle();
	void		_popBackToRunning();
	UPtr<Fence> _ctorNewFence(const SrcLoc& srcLoc);

    GpuDevice_Dx12*   _device = nullptr;
	Vector< UPtr<Fence>, 4> _idleList;
	Vector< UPtr<Fence>, 4> _runningList;
    Mutex		   _mutex;
}; // FencePool_Dx12

} // namespace axe

#endif // AXE_RENDER_HAS_DX12