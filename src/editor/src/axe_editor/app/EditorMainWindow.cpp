#include "EditorMainWindow.h"
#include "EditorApp.h"

namespace axe {

void EditorMainWindow::EventHandler::test_mesh() {
#if 1
	EditMesh editMesh;
	WavefrontObjLoader::loadFile(editMesh, "Assets/Mesh/suzanne.obj");
	EditMeshUtil::addVertexColorsByNormals(editMesh);
	_renderMesh.create(editMesh);
#else
	EditMesh editMesh;

	editMesh.pos.emplace_back(0.0f, 0.5f, 0.0f);
	editMesh.pos.emplace_back(0.5f, -0.5f, 0.0f);
	editMesh.pos.emplace_back(-0.5f, -0.5f, 0.0f);

#if 0
	EditMeshUtil::addVertexColors(editMesh, Color4b::s_Red());
#else
	editMesh.color.emplace_back(255, 0, 0, 255);
	editMesh.color.emplace_back(0, 255, 0, 255);
	editMesh.color.emplace_back(0, 0, 255, 255);
#endif
	
	_renderMesh.create(editMesh);
#endif
}

void EditorMainWindow::EventHandler::onRender(RenderContext& renderContext) {
	AXE_RUN_ONCE(test_mesh());

	auto& clientRect = renderContext.window()->clientRect();

	renderContext.beginRender();

	_cmdBuf.reset(&renderContext);
	_cmdBuf.setViewport(clientRect);
	_cmdBuf.setScissorRect(clientRect);
	_cmdBuf.clearFrameBuffers()->setColor({0.0f, 0.2f, 0.4f, 1.0f});

	{ // draw mesh
		for (auto& sm : _renderMesh.subMeshes()) {
			auto* cmd = _cmdBuf.addDrawCall();
#if _DEBUG
			cmd->debugLoc = SrcLoc();
#endif
			cmd->primitive	  = sm.primitive();
			cmd->vertexLayout = sm.vertexLayout();
			cmd->vertexBuffer = sm.vertexBuffer();
			cmd->vertexCount  = sm.vertexCount();
			cmd->indexType	  = sm.indexType();
			cmd->indexBuffer  = sm.indexBuffer();
			cmd->indexCount	  = sm.indexCount();
		}
	}
	_cmdBuf.swapBuffers();
	renderContext.commit(_cmdBuf);

	renderContext.endRender();
}


#if 0
#pragma mark ========= EditorMainWindow ============
#endif
EditorMainWindow::EditorMainWindow() {
	AXE_ASSERT(renderContext() != nullptr);

	auto* renderDevice = renderContext()->device();

	{
		auto title = TempString::s_format("AXE Editor - [{}({}, MT: {}, VSync: {})]",
										  renderDevice->name()
										, renderDevice->api()
										, renderDevice->multithread()
										, renderDevice->vsync()
		);
		setWindowTitle(title);
		setWindowVisible(true);
	}

	renderContext()->setEventHandler(&_eventHandler);
}

void EditorMainWindow::onWindowCloseButton() {
	EditorApp::s_instance()->quit(0);
}

} // namespace axe