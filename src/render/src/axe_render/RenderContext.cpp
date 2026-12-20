#include "RenderContext.h"
#include "GpuDevice.h"

namespace axe {

void RenderContext_EventHandler::render(RenderContext* ctx) {
	onRender(*ctx);
}

UPtr<RenderContext> RenderContext::s_new(/*const MemAllocRequest& req,*/ const CreateDesc& desc) {
	return Renderer::s_instance()->newRenderContext(desc);
}

RenderContext::RenderContext(GpuDevice& device, const CreateDesc& desc) noexcept
	: Base(device)
	, _window(desc.window)
{
}

void RenderContext::render() {
	if (_eventHandler) {
		_eventHandler->render(this);
	}
}

void RenderContext::beginRender() {
	onBeginRender();
}

void RenderContext::endRender() {
	onEndRender();
}

void RenderContext::setSwapChainFrameBufferSize(const Vec2i& newSize) {
	if (_swapChainFrameBufferSize == newSize)
		return;
	onSetSwapChainFrameBufferSize(newSize);
}

} // namespace axe