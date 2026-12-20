#pragma once

#include <axe_core/math/Tuple4.h>

namespace axe {

#define ColorModel_ENUM_LIST(E) \
	E(None,) \
	E(R,) \
	E(RG,) \
	E(RGB,) \
	E(RGBA,) \
	E(L,)  /* Luminance */ \
	E(LA,) /* Luminance Alpha */ \
	E(HSV,) \
	E(HSVA,) \
	E(BlockCompression,) \
//----
AXE_ENUM_CLASS(ColorModel, u8)

#define ColorElementType_ENUM_LIST(E) \
	E(None,) \
	E(UNorm8,) \
	E(UNorm16,) \
	E(Float16,) \
	E(Float32,) \
	E(Float64,) \
//-------
AXE_ENUM_CLASS(ColorElementType, u8)

struct ColorElementTypeUtil {
	ColorElementTypeUtil() = delete;

	using Type = ColorElementType;

	template<class T> static constexpr Type get();

	template<> static constexpr Type get<u8 >() { return Type::UNorm8; }
	template<> static constexpr Type get<u16>() { return Type::UNorm16; }
//	template<> static constexpr Type get<f16>() { return Type::Float16; }
	template<> static constexpr Type get<f32>() { return Type::Float32; }
	template<> static constexpr Type get<f64>() { return Type::Float64; }
};

#define ColorCompressType_ENUM_LIST(E) \
	E(None,) \
	E(BC1,) \
	E(BC2,) \
	E(BC3,) \
	E(BC4,) \
	E(BC5,) \
	E(BC6h,) \
	E(BC7,) \
//-------
AXE_ENUM_CLASS(ColorCompressType, u8);


enum class ColorType : u16;
using ColorType_IntType = Type_EnumInt<ColorType>;

constexpr AXE_INLINE ColorType ColorType_make(ColorModel model, ColorElementType elem) {
	return static_cast<ColorType>(
			  (static_cast<u32>(model) << 8)
			| (static_cast<u32>(elem))
			);
}

constexpr AXE_INLINE ColorType ColorType_make(ColorModel model, ColorCompressType compress) {
	return static_cast<ColorType>(
			  (static_cast<u32>(model) << 8)
			| (static_cast<u32>(compress))
			);
}

constexpr AXE_INLINE ColorType_IntType ColorType_int(ColorModel model, ColorElementType elem) {
	return static_cast<ColorType_IntType>(ColorType_make(model, elem));
}
constexpr AXE_INLINE ColorType_IntType ColorType_int(ColorModel model, ColorCompressType compress) {
	return static_cast<ColorType_IntType>(ColorType_make(model, compress));
}

#define ColorType_ENUM_LIST(E) \
	E(None,) \
	E(Rb,		= ColorType_int(ColorModel::R,		ColorElementType::UNorm8 )) \
	E(Rs,		= ColorType_int(ColorModel::R,		ColorElementType::UNorm16)) \
	E(Rh,		= ColorType_int(ColorModel::R,		ColorElementType::Float16)) \
	E(Rf,		= ColorType_int(ColorModel::R,		ColorElementType::Float32)) \
	\
	E(Lb,		= ColorType_int(ColorModel::L,		ColorElementType::UNorm8 )) \
	E(Ls,		= ColorType_int(ColorModel::L,		ColorElementType::UNorm16)) \
	E(Lh,		= ColorType_int(ColorModel::L,		ColorElementType::Float16)) \
	E(Lf,		= ColorType_int(ColorModel::L,		ColorElementType::Float32)) \
	\
	E(LAb,		= ColorType_int(ColorModel::LA,		ColorElementType::UNorm8 )) \
	E(LAs,		= ColorType_int(ColorModel::LA,		ColorElementType::UNorm16)) \
	E(LAh,		= ColorType_int(ColorModel::LA,		ColorElementType::Float16)) \
	E(LAf,		= ColorType_int(ColorModel::LA,		ColorElementType::Float32)) \
	\
	E(RGb,		= ColorType_int(ColorModel::RG,		ColorElementType::UNorm8 )) \
	E(RGs,		= ColorType_int(ColorModel::RG,		ColorElementType::UNorm16)) \
	E(RGh,		= ColorType_int(ColorModel::RG,		ColorElementType::Float16)) \
	E(RGf,		= ColorType_int(ColorModel::RG,		ColorElementType::Float32)) \
	\
	E(RGBb,		= ColorType_int(ColorModel::RGB,	ColorElementType::UNorm8 )) \
	E(RGBs,		= ColorType_int(ColorModel::RGB,	ColorElementType::UNorm16)) \
	E(RGBh,		= ColorType_int(ColorModel::RGB,	ColorElementType::Float16)) \
	E(RGBf,		= ColorType_int(ColorModel::RGB,	ColorElementType::Float32)) \
	\
	E(RGBAb,	= ColorType_int(ColorModel::RGBA,	ColorElementType::UNorm8 )) \
	E(RGBAs,	= ColorType_int(ColorModel::RGBA,	ColorElementType::UNorm16)) \
	E(RGBAh,	= ColorType_int(ColorModel::RGBA,	ColorElementType::Float16)) \
	E(RGBAf,	= ColorType_int(ColorModel::RGBA,	ColorElementType::Float32)) \
	\
	E(HSVAb, 	= ColorType_int(ColorModel::HSVA, 	ColorElementType::UNorm8 )) \
	E(HSVAs, 	= ColorType_int(ColorModel::HSVA, 	ColorElementType::UNorm16)) \
	E(HSVAh, 	= ColorType_int(ColorModel::HSVA, 	ColorElementType::Float16)) \
	E(HSVAf, 	= ColorType_int(ColorModel::HSVA, 	ColorElementType::Float32)) \
	E(HSVAd, 	= ColorType_int(ColorModel::HSVA, 	ColorElementType::Float64)) \
	\
	/* Texture Block Compression: https://learn.microsoft.com/en-us/windows/win32/direct3d11/texture-block-compression-in-direct3d-11 */ \
	E(BC1,		= ColorType_int(ColorModel::BlockCompression, ColorCompressType::BC1 )) /* DXT1 */ \
	E(BC2,		= ColorType_int(ColorModel::BlockCompression, ColorCompressType::BC2 )) /* DXT2 DXT3 */ \
	E(BC3,		= ColorType_int(ColorModel::BlockCompression, ColorCompressType::BC3 )) /* DXT4 DXT5 */ \
	E(BC4,		= ColorType_int(ColorModel::BlockCompression, ColorCompressType::BC4 )) /* ATI1 */ \
	E(BC5,		= ColorType_int(ColorModel::BlockCompression, ColorCompressType::BC5 )) /* ATI2 */ \
	E(BC6h,		= ColorType_int(ColorModel::BlockCompression, ColorCompressType::BC6h)) \
	E(BC7,		= ColorType_int(ColorModel::BlockCompression, ColorCompressType::BC7 )) \
//----
AXE_ENUM_CLASS(ColorType, ColorType_IntType)

template<class T>
struct ColorR {
	using ElementType = T;
	static const size_t kElementCount = 1;
	static constexpr int kAlphaBits	= 0;
	static constexpr ColorType kColorType = ColorType_make(ColorModel::R, ColorElementTypeUtil::get<T>());

	union {
		struct { T r; };
		T data[kElementCount];
	};

	ColorR() = default;
	constexpr ColorR(const T& r_)
		: r(r_) {}

	constexpr void set(const T& r_) { r = r_; }
	constexpr void set(const ColorR& v) { *this = v; }
	constexpr void setAll(const T& s) { set(s); }

	constexpr ColorR operator+ (const T& s) const { return ColorR(r+s); }
	constexpr ColorR operator- (const T& s) const { return ColorR(r-s); }
	constexpr ColorR operator* (const T& s) const { return ColorR(r*s); }
	constexpr ColorR operator/ (const T& s) const { return ColorR(r/s); }

	bool operator== (const ColorR<T>& v) const { return r == v.r }
	bool operator!= (const ColorR<T>& v) const { return r != v.r }

	template<class COLOR>
	static ColorR s_cast(const COLOR& r) {
		ColorR o {0};
		for (int i = 0; i < COLOR::kElementCount && i < kElementCount; ++i) {
			o.data[i] = static_cast<T>(r.data[i]);
		}
		return o;
	}

	template<class SE>
	void onJson(SE& se) {
		AXE_NAMED_IO(se, r);
	}
};

template<class T>
struct ColorRG {
	using ElementType = T;
	static const size_t kElementCount = 2;
	static constexpr int kAlphaBits	= 0;
	static constexpr ColorType kColorType = ColorType_make(ColorModel::RG, ColorElementTypeUtil::get<T>());

	union {
		struct { T r, g; };
		T data[kElementCount];
	};

	ColorRG() = default;
	constexpr ColorRG(const T& r_, const T& g_)
		: r(r_), g(g_) {}

	constexpr void set(const T& r_, const T& g_) { r = r_; g = g_; }
	constexpr void set(const ColorRG& v) { *this = v; }
	constexpr void setAll(const T& s) { set(s,s); }

	constexpr ColorRG operator+ (const T& s) const { return ColorRG(r+s, g+s); }
	constexpr ColorRG operator- (const T& s) const { return ColorRG(r-s, g-s); }
	constexpr ColorRG operator* (const T& s) const { return ColorRG(r*s, g*s); }
	constexpr ColorRG operator/ (const T& s) const { return ColorRG(r/s, g/s); }

	bool operator== (const ColorRG<T>& v) const { return r == v.r && g == v.g; }
	bool operator!= (const ColorRG<T>& v) const { return r != v.r || g != v.g; }

	template<class COLOR>
	static ColorRG s_cast(const COLOR& r) {
		ColorRG o {0,0};
		for (int i = 0; i < COLOR::kElementCount && i < kElementCount; ++i) {
			o.data[i] = static_cast<T>(r.data[i]);
		}
		return o;
	}

	template<class SE>
	void onJson(SE& se) {
		AXE_NAMED_IO(se, r);
		AXE_NAMED_IO(se, g);
	}
};

template<class T>
struct ColorRGB {
	using ElementType = T;
	static const size_t kElementCount = 3;
	static constexpr int kAlphaBits	= 0;
	static constexpr ColorType kColorType = ColorType_make(ColorModel::RGB, ColorElementTypeUtil::get<T>());

	union {
		struct { T r, g, b; };
		T data[kElementCount];
	};

	ColorRGB() = default;
	constexpr ColorRGB(const T& r_, const T& g_, const T& b_)
		: r(r_), g(g_), b(b_) {}

	constexpr void set(const T& r_, const T& g_, const T& b_) { r = r_; g = g_; b = b_; }
	constexpr void set(const ColorRGB& v) { *this = v; }
	constexpr void setAll(const T& s) { set(s,s,s); }

	Tuple3<T>	toTuple() const { return Tuple3<T>(r,g,b); }
	operator Tuple3<T>()  const { return toTuple(); }

	constexpr ColorRGB operator+ (const T& s) const { return ColorRGB(r+s, g+s, b+s); }
	constexpr ColorRGB operator- (const T& s) const { return ColorRGB(r-s, g-s, b-s); }
	constexpr ColorRGB operator* (const T& s) const { return ColorRGB(r*s, g*s, b*s); }
	constexpr ColorRGB operator/ (const T& s) const { return ColorRGB(r/s, g/s, b/s); }

	bool operator== (const ColorRGB<T>& v) const { return r == v.r && g == v.g && b == v.b; }
	bool operator!= (const ColorRGB<T>& v) const { return r != v.r || g != v.g || b != v.b; }

	template<class COLOR>
	static ColorRGB s_cast(const COLOR& r) {
		ColorRGB o {0,0,0};
		for (int i = 0; i < COLOR::kElementCount && i < kElementCount; ++i) {
			o.data[i] = static_cast<T>(r.data[i]);
		}
		return o;
	}

	template<class SE>
	void onJson(SE& se) {
		AXE_NAMED_IO(se, r);
		AXE_NAMED_IO(se, g);
		AXE_NAMED_IO(se, b);
	}
};

template<class T>
struct ColorRGBA {
	using ElementType = T;
	static const size_t kElementCount = 4;
	static constexpr int kAlphaBits	= sizeof(T) * 8;
	static constexpr ColorType kColorType = ColorType_make(ColorModel::RGBA, ColorElementTypeUtil::get<T>());
	static constexpr ColorModel kColorModel = ColorModel::RGBA;

	union {
		struct { T r, g, b, a; };
		T data[kElementCount];
	};

	AXE_META_TYPE(ColorRGBA, NoBaseClass) {
		AXE_META_FIELD(r) {};
		AXE_META_FIELD(g) {};
		AXE_META_FIELD(b) {};
		AXE_META_FIELD(a) {};
		using OwnFields = Tuple<r,g,b,a>;
	};
	
	ColorRGBA() = default;
	constexpr ColorRGBA(const T& r_, const T& g_, const T& b_, const T& a_)
		: r(r_), g(g_), b(b_), a(a_) {}

	ColorRGB<T> rgb()		const { return ColorRGB<T>(r,g,b); }

	Tuple4<T>	toTuple()	const { return Tuple4<T>(r,g,b,a); }
	operator Tuple4<T>()	const { return toTuple(); }

	constexpr void set(const T& r_, const T& g_, const T& b_, const T& a_) { r = r_; g = g_; b = b_; a = a_; }
	constexpr void set(const ColorRGBA& v) { *this = v; }
	constexpr void setAll(const T& s) { set(s,s,s,s); }

	constexpr ColorRGBA operator+ (const T& s) const { return ColorRGBA(r+s, g+s, b+s, a+s); }
	constexpr ColorRGBA operator- (const T& s) const { return ColorRGBA(r-s, g-s, b-s, a-s); }
	constexpr ColorRGBA operator* (const T& s) const { return ColorRGBA(r*s, g*s, b*s, a*s); }
	constexpr ColorRGBA operator/ (const T& s) const { return ColorRGBA(r/s, g/s, b/s, a/s); }

	bool operator== (const ColorRGBA<T>& v) const { return r == v.r && g == v.g && b == v.b && a == v.a; }
	bool operator!= (const ColorRGBA<T>& v) const { return r != v.r || g != v.g || b != v.b || a != v.a; }

	static ColorRGBA s_Red() 	{ return ColorRGBA(T(255),	T(0),	T(0),	T(255)); }
	static ColorRGBA s_Green() 	{ return ColorRGBA(T(0),	T(255),	T(0),	T(255)); }
	static ColorRGBA s_Blue() 	{ return ColorRGBA(T(0),	T(0),	T(255),	T(255)); }

	template<class COLOR>
	static ColorRGBA s_cast(const COLOR& r) {
		ColorRGBA o {0,0,0,0};
		for (int i = 0; i < COLOR::kElementCount && i < kElementCount; ++i) {
			o.data[i] = static_cast<T>(r.data[i]);
		}
		return o;
	}

	template<class SE>
	void onJson(SE& se) {
		AXE_NAMED_IO(se, r);
		AXE_NAMED_IO(se, g);
		AXE_NAMED_IO(se, b);
		AXE_NAMED_IO(se, a);
	}
};

template<class T>
struct ColorL {
	using ElementType = T;
	static const size_t kElementCount = 1;
	static constexpr int kAlphaBits	= 0;
	static constexpr ColorType kColorType = ColorType_make(ColorModel::L, ColorElementTypeUtil::get<T>());

	union {
		struct { T l; };
		T data[kElementCount];
	};

	ColorL() = default;
	constexpr ColorL(const T& l_)
		: l(l_) {}

	constexpr void set(const T& l_) {
		l = l_;
	}

	constexpr void set(const ColorL<T>& v) { *this = v; }

	constexpr ColorL operator+ (const T& s) const { return ColorL(l + s); }
	constexpr ColorL operator- (const T& s) const { return ColorL(l - s); }
	constexpr ColorL operator* (const T& s) const { return ColorL(l * s); }
	constexpr ColorL operator/ (const T& s) const { return ColorL(l / s); }

	bool operator== (const ColorL<T>& v) const { return l == v.l; }
	bool operator!= (const ColorL<T>& v) const { return l != v.l; }

	template<class COLOR>
	static ColorL s_cast(const COLOR& r) {
		ColorL o {0};
		for (int i = 0; i < COLOR::kElementCount && i < kElementCount; ++i) {
			o.data[i] = static_cast<T>(r.data[i]);
		}
		return o;
	}

	template<class SE>
	void onJson(SE& se) {
		AXE_NAMED_IO(se, l);
	}
};

template<class T>
struct ColorLA {
	using ElementType = T;
	static const size_t kElementCount = 2;
	static constexpr int kAlphaBits	= sizeof(T) * 8;
	static constexpr ColorType kColorType = ColorType_make(ColorModel::LA, ColorElementTypeUtil::get<T>());

	union {
		struct { T l, a; };
		T data[kElementCount];
	};

	ColorLA() = default;
	constexpr ColorLA(const T& l_, const T& a_)
		: l(l_), a(a_) {}

	constexpr void set(const T& l_, const T& a_) {
		l = l_;
		a = a_;
	}

	constexpr void set(const ColorLA<T>& v) { *this = v; }

	constexpr ColorLA operator+ (const T& s) const { return ColorLA(l + s, a + s); }
	constexpr ColorLA operator- (const T& s) const { return ColorLA(l - s, a - s); }
	constexpr ColorLA operator* (const T& s) const { return ColorLA(l * s, a * s); }
	constexpr ColorLA operator/ (const T& s) const { return ColorLA(l / s, a / s); }

	bool operator== (const ColorLA<T>& v) const { return l == v.l; && a == v.a; }
	bool operator!= (const ColorLA<T>& v) const { return l != v.l; || a != v.a; }

	template<class COLOR>
	static ColorLA s_cast(const COLOR& r) {
		ColorLA o {0,0};
		for (int i = 0; i < COLOR::kElementCount && i < kElementCount; ++i) {
			o.data[i] = static_cast<T>(r.data[i]);
		}
		return o;
	}

	template<class SE>
	void onJson(SE& se) {
		AXE_NAMED_IO(se, l);
		AXE_NAMED_IO(se, a);
	}
};

using ColorRGBAf = ColorRGBA<float>;
using ColorRGBAb = ColorRGBA<u8>;
using ColorRGBAs = ColorRGBA<u16>;

using Color4f = ColorRGBAf;
using Color4b = ColorRGBAb;

using ColorRf = ColorR<float>;
using ColorRb = ColorR<u8>;
using ColorRs = ColorR<u16>;

using ColorLf = ColorL<float>;
using ColorLb = ColorL<u8>;
using ColorLs = ColorL<u16>;

using ColorLAf = ColorLA<float>;
using ColorLAb = ColorLA<u8>;
using ColorLAs = ColorLA<u16>;

struct ColorBC1 {
	using ElementType = void;
	static constexpr ColorType kColorType = ColorType::BC1;
	static constexpr ColorModel kColorModel = ColorModel::BlockCompression;
	static constexpr int kAlphaBits	= 1;
	static constexpr int kBytesPerPixelBlock = 8;
};

struct ColorBC2 {
	using ElementType = void;
	static constexpr ColorType kColorType = ColorType::BC2;
	static constexpr ColorModel kColorModel = ColorModel::BlockCompression;
	static constexpr int kAlphaBits	= 4;
	static constexpr int kBytesPerPixelBlock = 16;
};

struct ColorBC3 {
	using ElementType = void;
	static constexpr ColorType kColorType = ColorType::BC3;
	static constexpr ColorModel kColorModel = ColorModel::BlockCompression;
	static constexpr int kAlphaBits	= 8;
	static constexpr int kBytesPerPixelBlock = 16;
};

struct ColorBC4 {
	using ElementType = void;
	static constexpr ColorType kColorType = ColorType::BC4;
	static constexpr ColorModel kColorModel = ColorModel::BlockCompression;
	static constexpr int kAlphaBits	= 0;
	static constexpr int kBytesPerPixelBlock = 8;
};

class ColorBC5 {
public:
	using ElementType = void;
	static constexpr ColorType kColorType = ColorType::BC5;
	static constexpr ColorModel kColorModel = ColorModel::BlockCompression;
	static constexpr int kAlphaBits	= 0;
	static constexpr int kBytesPerPixelBlock = 16;
};

class ColorBC6h {
public:
	using ElementType = void;
	static constexpr ColorType kColorType = ColorType::BC6h;
	static constexpr ColorModel kColorModel = ColorModel::BlockCompression;
	static constexpr int kAlphaBits	= 0;
	static constexpr int kBytesPerPixelBlock = 16;
};

class ColorBC7 {
public:
	using ElementType = void;
	static constexpr ColorType kColorType = ColorType::BC7;
	static constexpr ColorModel kColorModel = ColorModel::BlockCompression;
	static constexpr int kAlphaBits	= 8;
	static constexpr int kBytesPerPixelBlock = 16;
};

} // namespace axe