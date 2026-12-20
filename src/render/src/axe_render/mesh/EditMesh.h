#pragma once

#include <axe_render/RenderCommonBase.h>

namespace axe {

class EditMesh;

#if 0
#pragma mark ========= EditMeshUtil ============
#endif
struct EditMeshUtil {
	EditMeshUtil() = delete;

	static void addVertexColors(EditMesh& src, const Color4b& solidColor);
	static void addVertexColorsByNormals(EditMesh& src);

	static Span<const u32> subIndices(const EditMesh& src, size_t count, size_t offset = 0);
	static Span<const Tuple3f> subPos(const EditMesh& src, size_t count, size_t offset = 0);
}; // EditMeshUtil


#if 0
#pragma mark ========= EditMesh ============
#endif
class EditMesh : public NonCopyable {
	using Util = EditMeshUtil;
public:
	static const u8 kUvCountMax = 4;

	RenderPrimitiveType	primitive = RenderPrimitiveType::Triangles;
	Vector<u32>			indices;

	Vector<Tuple3f>	pos;
	Vector<Tuple2f>	uv[kUvCountMax];
	Vector<Color4b> color;

	Vector<Tuple3f>	normal;
	Vector<Tuple3f>	tangent;
	Vector<Tuple3f>	binormal;

	void clear();

	void onFormat(fmt::format_context& ctx) const;
}; // EditMesh

AXE_FORMATTER(EditMesh)

} // namespace axe
