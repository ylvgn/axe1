#pragma once

#include "EditMesh.h"

namespace axe {

// wiki: https://en.wikipedia.org/wiki/Wavefront_.obj_file
// spec: https://www.martinreddy.net/gfx/3d/OBJ.spec
class WavefrontObjLoader : public NonCopyable {
public:
	static void loadFile(EditMesh& outMesh, StrView filename);
	static void loadMem(EditMesh& outMesh, ByteSpan data, StrView filename);
private:
	void _loadMem(EditMesh& outMesh, ByteSpan data, StrView filename);
	void _parseLine();

	void _nextLine();
	void _nextToken();

	void _parseLine_o();
	void _parseLine_s();

	void _parseLine_v();
	void _parseLine_vn();
	void _parseLine_vt();

	void _parseLine_f();

	void _error(StrView msg) {
		AXE_THROW_ERROR("{} line {}: {}", _filename, _lineNumber, msg);
	}

	void _simpleAddFace();
	void _fanTriangulation(size_t newAddVertexCount);

	String	_filename;

	StrView _source;
	StrView _sourceRemain;
	int		_lineNumber = 0;

	StrView _currentLine;
	StrView _lineRemain;
	String	_token;

	EditMesh*	_outMesh = nullptr;

	struct Info { // move to editmesh private struct .
		String objectName;
		String smoothingGroup;

		Vector< Tuple3f > v;
		Vector< Tuple3f > vt;
		Vector< Tuple3f > vn;

		Vector<int, 64> face_v;
		Vector<int, 64> face_vt;
		Vector<int, 64> face_vn;

		void clear();
		void clearFace();
	};
	Info _info;
};

} // namespace axe