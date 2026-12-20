#include "RenderCommand.h"
#include "../RenderContext.h"

namespace axe {

RenderCommandBuffer::~RenderCommandBuffer() noexcept {
	clear();
}

void RenderCommandBuffer::clear() {
	for (auto* cmd : _commands) {
		cmd->~RenderCommand();
	}
	_allocator.clear();
	_commands.clear();
}

void RenderCommandBuffer::reset(RenderContext* ctx) {
	clear();

	if (ctx) {
		_scissorRect = Rect2f(Vec2f::s_zero()
							, Vec2f::s_cast(ctx->swapChainFrameBufferSize())
						);
	}
}

} // namespace axe