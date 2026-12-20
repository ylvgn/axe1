#if AXE_RENDER_HAS_VK

#include "Context_Vk_Win32.h"
#include "Renderer_Vk.h"
#include "GpuDevice_Vk.h"
#include "GpuBuffer_Vk.h"
#include <axe_render/vertex/Vertex.h>
#include <axe_render/command/RenderCommand.h>

namespace axe {

Context_Vk_Win32::Context_Vk_Win32(GpuDevice& device, const CreateDesc& desc)
	: Base(device, desc)
{
	_dev = &renderDevice()->vkDevice();
	
	{ // create queue
		_dev->getGraphQueue(_graphQueue_vk);
	}
	
	{ // create surface
		auto hInstance = ::GetModuleHandle(nullptr);
		AXE_ASSERT(desc.window != nullptr);
		_hwnd = desc.window->hwnd();
		_surface_vk.create_Win32(*_dev, hInstance, _hwnd);
	}
	
	{ // Command pool
		commandPool.create(*_dev, _dev->graphQueueFamilyIndex());

		commandBuffers.resizeToLocalBufSize();
		for (int i = 0; i < maxFramesInFlight; i++) {
			commandBuffers[i].create(commandPool);		
		}
	}
}

Context_Vk_Win32::~Context_Vk_Win32() noexcept {
	_destroyResources();
}

void Context_Vk_Win32::_destroyResources() {
	if (_dev && _dev->handle() != VK_NULL_HANDLE) {
		_dev->waitIdle();

		for (auto& kv : pipelines) {
			if (kv.second != VK_NULL_HANDLE) {
				::vkDestroyPipeline(*_dev, kv.second, nullptr);
			}
		}
		pipelines.clear();

		if (pipelineLayout != VK_NULL_HANDLE) {
			::vkDestroyPipelineLayout(*_dev, pipelineLayout, nullptr);
			pipelineLayout = VK_NULL_HANDLE;
		}

		if (shaderModule != VK_NULL_HANDLE) {
			::vkDestroyShaderModule(*_dev, shaderModule, nullptr);
			shaderModule = VK_NULL_HANDLE;
		}
	}
}

void Context_Vk_Win32::_initResources() {
	{ // Sync objects
		fences.resizeToLocalBufSize();
		imageAcquiredSemaphores.resizeToLocalBufSize();

		for (auto& obj : fences) { obj.create(*_dev, true); }
		for (auto& obj : imageAcquiredSemaphores) { obj.create(*_dev); }
	}

	{ // Initialize Slang shader module
		auto* proj = ProjectSettings::instance();
		Vector<u8> outVSBytecode;

		auto spvFilename = Fmt("{}/Assets/Shaders/Demo/hello_triangle.shader/Vk/pass0/hello_triangle.slang.bin", proj->importedPath());
		File::readFile(spvFilename, outVSBytecode);

		VkShaderModuleCreateInfo createInfo{};
		createInfo.sType	= VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		createInfo.codeSize = axe_safe_cast_from(outVSBytecode.size());
		createInfo.pCode	= reinterpret_cast<const uint32_t*>(outVSBytecode.data());

		auto err = ::vkCreateShaderModule(*_dev, &createInfo, nullptr, &shaderModule);
		VkUtil::throwIfError(err);
	}

	{ // Pipeline layout
		VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
		pipelineLayoutInfo.sType				  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		pipelineLayoutInfo.setLayoutCount		  = 0;
		pipelineLayoutInfo.pSetLayouts			  = nullptr;
		pipelineLayoutInfo.pushConstantRangeCount = 0;
		pipelineLayoutInfo.pPushConstantRanges	  = nullptr;
		auto err = ::vkCreatePipelineLayout(*_dev, &pipelineLayoutInfo, nullptr, &pipelineLayout);
		VkUtil::throwIfError(err);
	}
}

VkPipeline Context_Vk_Win32::_getOrCreatePipeline(const VertexLayout* vertexLayout, RenderPrimitiveType primitive) {
	AXE_ASSERT(vertexLayout != nullptr);

	auto key = eastl::make_pair(vertexLayout, primitive);
	auto it = pipelines.find(key);
	if (it != pipelines.end()) {
		return it->second;
	}

	const VkFormat imageFormat{ VK_FORMAT_B8G8R8A8_SRGB };
	AXE_TODO("In _getOrCreatePipeline, imageFormat is local constexpr. If the swapchain format ever changes (e.g. to R8G8B8A8_SRGB), pipelines must be recreated. For Milestone 1 this is fine; just note it as a TODO")

	VkGraphicsPipelineCreateInfo pipelineCI{};
	pipelineCI.sType  = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	pipelineCI.layout = pipelineLayout;

	// Dynamic State
	VkDynamicState dynamicStates[] = {
		VK_DYNAMIC_STATE_VIEWPORT,
		VK_DYNAMIC_STATE_SCISSOR,
	};
	VkPipelineDynamicStateCreateInfo dynamicState{};
	dynamicState.sType			   = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
	dynamicState.dynamicStateCount = static_cast<uint32_t>(eastl::size(dynamicStates));
	dynamicState.pDynamicStates	   = dynamicStates;
	pipelineCI.pDynamicState	   = &dynamicState;

	// Viewport State
	VkPipelineViewportStateCreateInfo viewportState{};
	viewportState.sType			= VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	viewportState.viewportCount = 1;
	viewportState.scissorCount	= 1;
	pipelineCI.pViewportState	= &viewportState;

	// Shader Stage EntryFunc Setup (vs)
	VkPipelineShaderStageCreateInfo vertStage{};
	vertStage.sType	 = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	vertStage.stage	 = VK_SHADER_STAGE_VERTEX_BIT;
	vertStage.module = shaderModule;
	vertStage.pName	 = "vs_main";
	// Shader Stage EntryFunc Setup (ps)
	VkPipelineShaderStageCreateInfo fragStage{};
	fragStage.sType	 = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	fragStage.stage	 = VK_SHADER_STAGE_FRAGMENT_BIT;
	fragStage.module = shaderModule;
	fragStage.pName	 = "ps_main";

	VkPipelineShaderStageCreateInfo shaderStages[] = { vertStage, fragStage };
	pipelineCI.stageCount = VkUtil::castUInt32(::eastl::size(shaderStages));
	pipelineCI.pStages	  = shaderStages;

	// Vertex Input State from VertexLayout
	VkVertexInputBindingDescription vertexBinding{};
	vertexBinding.binding	= 0;
	vertexBinding.stride	= VkUtil::castUInt32(vertexLayout->stride);
	vertexBinding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

	Vector<VkVertexInputAttributeDescription, 16> vertexAttributes;
	if (auto* posElem = vertexLayout->find(VertexSemantic::POSITION)) {
		auto& attr= vertexAttributes.emplace_back();
		attr.location = 0;
		attr.binding  = 0;
		attr.format	  = VkUtil::getVkDataType(posElem->dataType);
		attr.offset	  = posElem->offset;
	}
	if (auto* colorElem = vertexLayout->find(VertexSemantic::COLOR0)) {
		auto& attr= vertexAttributes.emplace_back();
		attr.location = 1;
		attr.binding  = 0;
		attr.format	  = VkUtil::getVkDataType(colorElem->dataType);
		attr.offset	  = colorElem->offset;
	} else if (auto* normalElem = vertexLayout->find(VertexSemantic::NORMAL)) {
		// Fallback for Milestone 1 meshes without COLOR0 (hello_triangle.slang reads location 1 as COLOR)
		auto& attr	  = vertexAttributes.emplace_back();
		attr.location = 1;
		attr.binding  = 0;
		attr.format	  = VkUtil::getVkDataType(normalElem->dataType);
		attr.offset	  = normalElem->offset;
	}

	VkPipelineVertexInputStateCreateInfo vertexInputState{};
	vertexInputState.sType							 = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
	vertexInputState.vertexBindingDescriptionCount	 = 1;
	vertexInputState.pVertexBindingDescriptions		 = &vertexBinding;
	vertexInputState.vertexAttributeDescriptionCount = VkUtil::castUInt32(vertexAttributes.size());
	vertexInputState.pVertexAttributeDescriptions	 = vertexAttributes.data();
	pipelineCI.pVertexInputState					 = &vertexInputState;

	// Input Assembly State
	VkPipelineInputAssemblyStateCreateInfo inputAssemblyState{};
	inputAssemblyState.sType				  = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	//inputAssemblyState.pNext 				  = nullptr;
	//inputAssemblyState.flags 				  = 0;
	inputAssemblyState.topology				  = VkUtil::getVkPrimitiveTopology(primitive);
	inputAssemblyState.primitiveRestartEnable = VK_FALSE;
	pipelineCI.pInputAssemblyState			  = &inputAssemblyState;

	// Rasterization State
	VkPipelineRasterizationStateCreateInfo rasterizationState{};
	rasterizationState.sType				   = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
//	rasterizationState.pNext 				   = nullptr;
//	rasterizationState.flags 				   = 0;
	rasterizationState.depthClampEnable		   = VK_FALSE;
	rasterizationState.rasterizerDiscardEnable = VK_FALSE;
	rasterizationState.polygonMode			   = VK_POLYGON_MODE_FILL;
	rasterizationState.cullMode				   = VK_CULL_MODE_NONE;
	rasterizationState.frontFace			   = VK_FRONT_FACE_COUNTER_CLOCKWISE;
	rasterizationState.depthBiasEnable		   = VK_FALSE;
	rasterizationState.lineWidth			   = 1.0f;
	pipelineCI.pRasterizationState			   = &rasterizationState;

	// Multisample State
	VkPipelineMultisampleStateCreateInfo multisampleState{};
	multisampleState.sType				  = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	multisampleState.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
	multisampleState.sampleShadingEnable  = VK_FALSE;
	pipelineCI.pMultisampleState		  = &multisampleState;

	// Color Blend State
	VkPipelineColorBlendAttachmentState blendAttachment{};
	blendAttachment.colorWriteMask = 0xF;
	blendAttachment.blendEnable	   = VK_FALSE;

	VkPipelineColorBlendStateCreateInfo colorBlendState{};
	colorBlendState.sType			= VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	colorBlendState.logicOpEnable	= VK_FALSE;
	colorBlendState.logicOp			= VK_LOGIC_OP_COPY;
	colorBlendState.attachmentCount = 1;
	colorBlendState.pAttachments	= &blendAttachment;
	pipelineCI.pColorBlendState		= &colorBlendState;

	// Dynamic Rendering Formats
	VkPipelineRenderingCreateInfo renderingCI{};
	renderingCI.sType					= VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
	renderingCI.colorAttachmentCount	= 1;
	renderingCI.pColorAttachmentFormats = &imageFormat;
	renderingCI.depthAttachmentFormat	= VK_FORMAT_UNDEFINED;
	pipelineCI.pNext					= &renderingCI;

	VkPipeline newPipeline = VK_NULL_HANDLE;
	auto err = ::vkCreateGraphicsPipelines(*_dev, VK_NULL_HANDLE, 1, &pipelineCI, nullptr, &newPipeline);
	VkUtil::throwIfError(err);

	pipelines.emplace(key, newPipeline);
	return newPipeline;
}

void Context_Vk_Win32::_test_WaitForPreviousFrame() {
	auto& fence = fences[frameIndex];
	auto err = vkWaitForFences(*_dev, 1, &fence.handle(), true, UINT64_MAX);
	VkUtil::throwIfError(err);
	
	err = vkResetFences(*_dev, 1, &fence.handle());
	VkUtil::throwIfError(err);
}

void Context_Vk_Win32::onBeginRender() {
	if (!_isInitialized) {
		_initResources();
		_isInitialized = true;
	}
	
	// Skip rendering when window is minimized (extent 0x0)
	if (_swapChainFrameBufferSize.x <= 0 || _swapChainFrameBufferSize.y <= 0) {
		return;
	}
	
	if (updateSwapchain || !_swapChain_vk.handle()) {
		_recreateSwapChain();
		updateSwapchain = false;
	}
	
	_test_WaitForPreviousFrame();
	
	VkResult err = _swapChain_vk.acquireNextImage(swapChainImageIndex
								 , imageAcquiredSemaphores[frameIndex]
								 , VK_NULL_HANDLE
								 , UINT64_MAX);

	if (err != VK_SUCCESS && err != VK_SUBOPTIMAL_KHR) {
		VkUtil::throwIfError(err);
	}

	_onBeginFrame();
	_onRender_RenderGraph();
}

void Context_Vk_Win32::_onBeginFrame() {
	// Build command buffer
	auto& cb = commandBuffers[frameIndex];
	cb.resetAndReleaseResource();
	cb.beginCommand();
	
	VkRenderingAttachmentInfo colorAttachmentInfo{};
	colorAttachmentInfo.sType					= VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	colorAttachmentInfo.imageView				= swapchainImageViews[swapChainImageIndex]->handle();
	colorAttachmentInfo.imageLayout 			= VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL;
	colorAttachmentInfo.loadOp					= VK_ATTACHMENT_LOAD_OP_CLEAR;
	colorAttachmentInfo.storeOp 				= VK_ATTACHMENT_STORE_OP_STORE;
	colorAttachmentInfo.clearValue.color	 = {{0.0f, 0.2f, 0.4f, 1.0f} /*{0.0f, 0.0f, 0.0f, 1.0f}*/}; // clear color

#if 0
	VkRenderingAttachmentInfo depthAttachmentInfo{};
	depthAttachmentInfo.sType					= VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	depthAttachmentInfo.imageView				= depthImageView;
	depthAttachmentInfo.imageLayout 			= VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL;
	depthAttachmentInfo.loadOp					= VK_ATTACHMENT_LOAD_OP_CLEAR;
	depthAttachmentInfo.storeOp					= VK_ATTACHMENT_STORE_OP_DONT_CARE;
	depthAttachmentInfo.clearValue				= {};
	depthAttachmentInfo.clearValue.depthStencil = {1.0f,  0};
#endif
	
	{ // Transition swapchain image from UNDEFINED/PRESENT_SRC_KHR to ATTACHMENT_OPTIMAL for dynamic rendering
		VkImageMemoryBarrier2 renderBeginBarrier{};
		renderBeginBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
		renderBeginBarrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		renderBeginBarrier.newLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL;
		renderBeginBarrier.srcStageMask = VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT;
		renderBeginBarrier.srcAccessMask = 0;
		renderBeginBarrier.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
		renderBeginBarrier.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
		renderBeginBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		renderBeginBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		renderBeginBarrier.image = swapchainImages[swapChainImageIndex];
		renderBeginBarrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		renderBeginBarrier.subresourceRange.levelCount = 1;
		renderBeginBarrier.subresourceRange.layerCount = 1;

		VkDependencyInfo renderBeginDependencyInfo{};
		renderBeginDependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
		renderBeginDependencyInfo.imageMemoryBarrierCount = 1;
		renderBeginDependencyInfo.pImageMemoryBarriers = &renderBeginBarrier;

		vkCmdPipelineBarrier2(cb, &renderBeginDependencyInfo);
	}

	VkRenderingInfo renderingInfo{};
	renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
	Rect2i tmpRenderArea(0, 0, _swapChainFrameBufferSize.x, _swapChainFrameBufferSize.y);
	renderingInfo.renderArea = VkUtil::castVkRect2D(tmpRenderArea);
	renderingInfo.layerCount = 1;
	renderingInfo.colorAttachmentCount = 1;
	renderingInfo.pColorAttachments = &colorAttachmentInfo;
	renderingInfo.pDepthAttachment = nullptr; // &depthAttachmentInfo;
	
	vkCmdBeginRendering(cb, &renderingInfo);
}

void Context_Vk_Win32::_onRender_RenderGraph() {
	_onUpdate_RenderGraph();
}

void Context_Vk_Win32::_onUpdate_RenderGraph() { // like update uniform buffer
#if 0 // Update shader data
	shaderData.projection = glm::perspective(glm::radians(45.0f), (float)windowSize.x / (float)windowSize.y, 0.1f, 32.0f);
	shaderData.view = glm::translate(glm::mat4(1.0f), camPos);
	for (auto i = 0; i < 3; i++) {
		auto instancePos = glm::vec3((float)(i - 1) * 3.0f, 0.0f, 0.0f);
		shaderData.model[i] = glm::translate(glm::mat4(1.0f), instancePos) * glm::mat4_cast(glm::quat(objectRotations[i]));
	}
	memcpy(shaderDataBuffers[frameIndex].allocationInfo.pMappedData, &shaderData, sizeof(ShaderData));
#endif
	
#if 0
	std::array<VkImageMemoryBarrier2, 2> outputBarriers{
		VkImageMemoryBarrier2{
			.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
			.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
			.srcAccessMask = 0,
			.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
			.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
			.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
			.newLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
			.image = swapchainImages[imageIndex],
			.subresourceRange{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1 }
		},
		VkImageMemoryBarrier2{
			.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
			.srcStageMask = VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
			.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
			.dstStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT,
			.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
			.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
			.newLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
			.image = depthImage,
			.subresourceRange{.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT, .levelCount = 1, .layerCount = 1 }
		}
	};

	VkDependencyInfo barrierDependencyInfo{ .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 2, .pImageMemoryBarriers = outputBarriers.data() };
	vkCmdPipelineBarrier2(cb, &barrierDependencyInfo);
#endif
}

void Context_Vk_Win32::onCommit(RenderCommandBuffer& cmdBuf) {
	// Skip rendering when window is minimized (extent 0x0)  simple for now
	if (_swapChainFrameBufferSize.x <= 0 || _swapChainFrameBufferSize.y <= 0) {
		return;
	}
	
	_dispatch(this, cmdBuf);
	_onEndFrame();
}

void Context_Vk_Win32::_onEndFrame() {
	auto& cb = commandBuffers[frameIndex];

	vkCmdEndRendering(cb);
#if 0 // pipelineBarrier
	VkImageMemoryBarrier2 barrierPresent{
		.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
		.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
		.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		.dstAccessMask = 0,
		.oldLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
		.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
		.image = swapchainImages[imageIndex],
		.subresourceRange{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1 }
	};
	VkDependencyInfo barrierPresentDependencyInfo{ .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &barrierPresent };
#else
	VkImageMemoryBarrier2 barrier{};
	barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
	barrier.pNext = nullptr;
	barrier.oldLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL;
	barrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
	barrier.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
	barrier.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
	barrier.dstStageMask = VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT;
	barrier.dstAccessMask = 0;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.image = swapchainImages[swapChainImageIndex];  // Your current swapchain image
	barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	barrier.subresourceRange.baseMipLevel = 0;
	barrier.subresourceRange.levelCount = 1;
	barrier.subresourceRange.baseArrayLayer = 0;
	barrier.subresourceRange.layerCount = 1;

	// Create the dependency info that wraps the barrier
	VkDependencyInfo barrierPresentDependencyInfo{};
	barrierPresentDependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
	barrierPresentDependencyInfo.pNext = nullptr;
	barrierPresentDependencyInfo.dependencyFlags = 0;
	barrierPresentDependencyInfo.memoryBarrierCount = 0;
	barrierPresentDependencyInfo.pMemoryBarriers = nullptr;
	barrierPresentDependencyInfo.bufferMemoryBarrierCount = 0;
	barrierPresentDependencyInfo.pBufferMemoryBarriers = nullptr;
	barrierPresentDependencyInfo.imageMemoryBarrierCount = 1;
	barrierPresentDependencyInfo.pImageMemoryBarriers = &barrier;
#endif
	vkCmdPipelineBarrier2(cb, &barrierPresentDependencyInfo);
	cb.endCommand();
}


#if 1
void Context_Vk_Win32::onCmd_SetViewport(RenderCommand_SetViewport& cmd) {
	auto& cb = commandBuffers[frameIndex];

	::VkViewport vp {};

	const auto& rect = cmd.rect;
#if 1
	// flip Y - in vulkan Y is downward, while DX and OpenGL is up
	// VkViewport::height (VK_KHR_Maintenance1) can be negative
	vp.x        = rect.x;
	vp.y        = rect.h - rect.y;
	vp.width    = rect.w;
	vp.height   = -rect.h; // flip Y
#else
	vp.x        = rect.x;
	vp.y        = rect.y;
	vp.width    = rect.w;
	vp.height   = rect.h;
#endif
	vp.minDepth = cmd.minDepth;
	vp.maxDepth = cmd.maxDepth;
	
	::vkCmdSetViewport(cb, 0, 1, &vp);
}

void Context_Vk_Win32::onCmd_SetScissorRect(RenderCommand_SetScissorRect& cmd) {
	auto& cb = commandBuffers[frameIndex];
	auto& rect = cmd.rect;

	VkRect2D scissor{};
	scissor.offset.x	  = Math::max(static_cast<int32_t>(0), static_cast<int32_t>(rect.x));
	scissor.offset.y	  = Math::max(static_cast<int32_t>(0), static_cast<int32_t>(rect.y));
	scissor.extent.width  = static_cast<uint32_t>(Math::max(0.0f, rect.w));
	scissor.extent.height = static_cast<uint32_t>(Math::max(0.0f, rect.h));
	::vkCmdSetScissor(cb, 0, 1, &scissor);
}
#endif

void Context_Vk_Win32::onCmd_ClearFrameBuffers(RenderCommand_ClearFrameBuffers& cmd) {
	AXE_TODO("may Remove later");
	
	auto& cb = commandBuffers[frameIndex];
	
	Rect2i tmpClearRect(0, 0, _swapChainFrameBufferSize.x, _swapChainFrameBufferSize.y);
	
	// clear back buffer(color buffer)
	if (cmd.color.has_value()) {
		auto& clearColor = cmd.color.value();
		
		VkClearAttachment clearAtt = {};
		clearAtt.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		clearAtt.colorAttachment = 0;
		clearAtt.clearValue.color = {{clearColor.r, clearColor.g, clearColor.b, clearColor.a}};
		
		VkClearRect clearRect = {};
		clearRect.rect = VkUtil::castVkRect2D(tmpClearRect);
		clearRect.baseArrayLayer = 0;
		clearRect.layerCount = 1;

		vkCmdClearAttachments(cb, 1, &clearAtt, 1, &clearRect);
	}

#if 0 // TODO
	// clear depth&stencil buffer
	if (_depthStencilView && (cmd.depth.has_value() || cmd.stencil.has_value())) {
		ctx->ClearDepthStencilView(_depthStencilView, D3D11_CLEAR_DEPTH, *cmd.depth, static_cast<UINT8>(*cmd.stencil));
	}
#endif
}

void Context_Vk_Win32::onCmd_DrawCall(RenderCommand_DrawCall& cmd) {
	if (!cmd.vertexLayout) {
		AXE_ASSERT(false);
		return;
	}
	if (cmd.primitive == RenderPrimitiveType::None) {
		AXE_ASSERT(false);
		return;
	}

	auto* vertexBuffer = static_cast<GpuBuffer_Vk*>(cmd.vertexBuffer.ptr());
	if (!vertexBuffer && cmd.vertexCount <= 0) {
		AXE_ASSERT(false);
		return;
	}

	auto& cb  = commandBuffers[frameIndex];
	auto  pso = _getOrCreatePipeline(cmd.vertexLayout, cmd.primitive);
	::vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pso);

	if (vertexBuffer) {
		VkBuffer	 vkVB	 = vertexBuffer->vkBuffer();
		VkDeviceSize vOffset = static_cast<VkDeviceSize>(cmd.vertexOffsetInBytes);
		::vkCmdBindVertexBuffers(cb, 0, 1, &vkVB, &vOffset);
	}

	if (cmd.indexCount > 0) {
		auto* indexBuffer = static_cast<GpuBuffer_Vk*>(cmd.indexBuffer.ptr());
		if (!indexBuffer) {
			AXE_ASSERT(false);
			return;
		}
		VkIndexType indexType = (cmd.indexType == RenderDataType::UInt32)
			? VK_INDEX_TYPE_UINT32
			: VK_INDEX_TYPE_UINT16;
		::vkCmdBindIndexBuffer(cb, indexBuffer->vkBuffer(), static_cast<VkDeviceSize>(cmd.indexOffsetInBytes), indexType);
		::vkCmdDrawIndexed(cb, VkUtil::castUInt32(cmd.indexCount), 1, 0, 0, 0);
	} else if (cmd.vertexCount > 0) {
		::vkCmdDraw(cb, VkUtil::castUInt32(cmd.vertexCount), 1, 0, 0);
	}
}


void Context_Vk_Win32::onEndRender() {
	// Skip rendering when window is minimized (extent 0x0)  simple for now 
	if (_swapChainFrameBufferSize.x <= 0 || _swapChainFrameBufferSize.y <= 0) {
		return;
	}
	
	auto& cb = commandBuffers[frameIndex];

	// Submit to graphics queue
	VkPipelineStageFlags waitStages = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	VkSubmitInfo submitInfo{};
	submitInfo.sType				= VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitInfo.waitSemaphoreCount	= 1;
	submitInfo.pWaitSemaphores		= &imageAcquiredSemaphores[frameIndex].handle();
	submitInfo.pWaitDstStageMask	= &waitStages;
	submitInfo.commandBufferCount	= 1;
	submitInfo.pCommandBuffers		= &cb.handle();
	submitInfo.signalSemaphoreCount = 1;
	submitInfo.pSignalSemaphores	= &renderCompleteSemaphores[swapChainImageIndex].handle();
	
	Span<VkSubmitInfo> sInfos(&submitInfo, 1);
	_graphQueue_vk.submit(sInfos, fences[frameIndex]);
	
	VkPresentInfoKHR presentInfo {};
	presentInfo.sType				= VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
	presentInfo.waitSemaphoreCount	= 1;
	presentInfo.pWaitSemaphores 	= &renderCompleteSemaphores[swapChainImageIndex].handle();
	presentInfo.swapchainCount		= 1;
	presentInfo.pSwapchains			= &_swapChain_vk.handle();
	presentInfo.pImageIndices		= &swapChainImageIndex;
	
	auto err = vkQueuePresentKHR(_graphQueue_vk, &presentInfo);
	if (err == VK_ERROR_OUT_OF_DATE_KHR || err == VK_SUBOPTIMAL_KHR) {
		updateSwapchain = true;
	} else {
		VkUtil::throwIfError(err);
	}
	
	frameIndex = (frameIndex + 1) % maxFramesInFlight;
}

void Context_Vk_Win32::onSetSwapChainFrameBufferSize(const Vec2i& newSize) {
	Base::onSetSwapChainFrameBufferSize(newSize);
	
	updateSwapchain = true;
}

void Context_Vk_Win32::_recreateSwapChain() {
	AXE_ASSERT(_surface_vk.handle() != VK_NULL_HANDLE);
	_dev->waitIdle();
	
	VkSurfaceFormatKHR surfaceFormat;
	surfaceFormat.format		= VK_FORMAT_B8G8R8A8_SRGB; // VkUtil::getVkColorType(_swapChainDesc.colorDesc.colorType);
	surfaceFormat.colorSpace	= VK_COLORSPACE_SRGB_NONLINEAR_KHR; // VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;

	VkPresentModeKHR presentMode = _device->vsync() 
		? VK_PRESENT_MODE_FIFO_KHR
		: VK_PRESENT_MODE_IMMEDIATE_KHR;

	_swapChain_vk.create(*_dev
						, _surface_vk
						, surfaceFormat
						, maxFramesInFlight/*_swapChainDesc.backBufferCount*/
						, presentMode);

	auto cap = _surface_vk.getCapabilities();
	_createBackBuffers(VkUtil::castVec2i(cap.currentExtent));
}

void Context_Vk_Win32::_createBackBuffers(const Vec2i& frameSize) {
	AXE_ASSERT(_swapChain_vk.handle() != VK_NULL_HANDLE);
	_swapChainFrameBufferSize = Math::max(/*RenderSwapChain::kMinFrameSize*/ Vec2i(8,8), frameSize);
	
	_swapChain_vk.getImages(swapchainImages);

	const VkFormat imageFormat{ VK_FORMAT_B8G8R8A8_SRGB }; // same as surfaceFormat.format
	
	Int imageCount = swapchainImages.size();
	swapchainImageViews.resize(imageCount); // _backBuffers_vk.resize(imageCount);
	for (Int i = 0; i < imageCount; ++i) {
		auto& dst = swapchainImageViews[i];
		if (!dst)
			dst.reset(new AXE_VkImageView());
		dst->create(*_dev, swapchainImages[i], imageFormat);
	}
	
	// One render-complete semaphore per swapchain image so a semaphore is never reused
	// while the presentation engine still waits on it.
	Int prevRenderCompleteCount = renderCompleteSemaphores.size();
	renderCompleteSemaphores.resize(imageCount);
	for (Int i = prevRenderCompleteCount; i < imageCount; ++i) {
		renderCompleteSemaphores[i].create(*_dev);
	}
}

} // namespace axe

#endif // AXE_RENDER_HAS_VK