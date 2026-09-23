#pragma once

#include "../detect_platform/axe_detect_platform.h"
#include "axe_core-config.h"

//---- compiler
#include "AXE_COMPILER.h"

//---- os
#include "AXE_OS.h"

//---- c++ headers
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <functional>
#include <iostream>
#include <mutex>
#include <thread>
#include <algorithm>

#if AXE_CPLUSPLUS_17
	#include <shared_mutex>
#endif
//#include <stdfloat> require c++23

//---- externals
#include <nlohmann/json.hpp>

#include <fmt/format.h>

#include <EASTL/vector.h>
#include <EASTL/fixed_vector.h>
#include <EASTL/list.h>
#include <EASTL/string.h>
#include <EASTL/fixed_string.h>
#include <EASTL/string_view.h>
#include <EASTL/span.h>
#include <EASTL/algorithm.h>
#include <EASTL/optional.h>
#include <EASTL/map.h>
#include <EASTL/hash_map.h>
#include <EASTL/vector_map.h>
#include <EASTL/string_map.h>
#include <EASTL/set.h>
#include <EASTL/bitset.h>
#include <EASTL/any.h>
#include <EASTL/unique_ptr.h>
#include <EASTL/shared_ptr.h>
#include <EASTL/weak_ptr.h>
#include <EASTL/tuple.h>
#include <EASTL/internal/thread_support.h>

#if TRACY_ENABLE
	#include <tracy/Tracy.hpp>
	#include <tracy/TracyC.h>
#endif

//----
#include "axe_macro.h"

using Json = nlohmann::json;

namespace axe {

class StaticClass {
	StaticClass() = delete;
};
AXE_STATIC_ASSERT_NO_MEMBER_CLASS(StaticClass);

class NonCopyable {
	NonCopyable		(const NonCopyable&) = delete;
	void operator=	(const NonCopyable&) = delete;
public:
	NonCopyable() = default;
};

template<class T> AXE_INLINE constexpr T* axe_const_cast(const T* v) { return const_cast<T*>(v); }
template<class T> AXE_INLINE constexpr T& axe_const_cast(const T& v) { return const_cast<T&>(v); }

template<typename DST, typename SRC> AXE_INLINE constexpr
void axe_const_assign(const DST*& dst, const SRC& src) {
	using SrcType = std::decay_t<SRC>;
	using DstElem = std::remove_const_t<DST>;

	static_assert(std::is_pointer_v<SrcType> || 
				  std::is_convertible_v<SrcType, void*> ||
				  std::is_arithmetic_v<SrcType> ||
				  std::is_same_v<SrcType, std::nullptr_t> ||
				  "axe_const_assign: unsupported source type");
    
	auto*& o = const_cast<DST*&>(dst);
    
	if constexpr (std::is_same_v<SrcType, std::nullptr_t>) {
		o = nullptr;
	} else if constexpr (std::is_pointer_v<SrcType>) {
		using SrcElem = std::remove_pointer_t<SrcType>;
	    
		static_assert(std::is_same_v<SrcElem, DstElem> ||
					  std::is_base_of_v<DstElem, SrcElem> ||  // Upcast: Derived→Base
					  std::is_base_of_v<SrcElem, DstElem>,    // Downcast: Base→Derived
					  "axe_const_assign: incompatible pointer types");
		if constexpr (std::is_base_of_v<SrcElem, DstElem>) {
			o = dynamic_cast<DST*>(src);
			assert(src != nullptr && o != nullptr);
		} else {
			o = static_cast<DST*>(src);
		}
	} else if constexpr (std::is_convertible_v<SrcType, void*>) {
		o = static_cast<DST*>(src);
	} else if constexpr (std::is_arithmetic_v<SrcType> && 
						!std::is_same_v<SrcType, bool>) {
		o = reinterpret_cast<DST*>(static_cast<uintptr_t>(src));
	} else {
		assert(false);
	}
}

} // namespace axe

//---- basic types
namespace axe {

using Null       = ::std::nullptr_t;

using u8		 = uint8_t;
using u16		 = uint16_t;
using u32		 = uint32_t;
using u64		 = uint64_t;
using u128		 = uint128_t;

using i8		 = int8_t;
using i16		 = int16_t;
using i32		 = int32_t;
using i64		 = int64_t;
using i128		 = int128_t;

//using f16		 = half; // float16_t: require c++23
using f32		 = float;
using f64		 = double;
using f128		 = long double;

using Byte		 = u8;
using Int		 = i64;
using UInt		 = u64;
using Float		 = f64;

using StrLit	 = const char*; // TODO

using Char8		 = char; // char8_t: require c++20
using Char16	 = char16_t;
using Char32	 = char32_t;
using CharW		 = wchar_t;
using CharU		 = Char32; // unicode code point

AXE_STATIC_ASSERT(sizeof(i8)  == 1);
AXE_STATIC_ASSERT(sizeof(i16) == 2);
AXE_STATIC_ASSERT(sizeof(i32) == 4);
AXE_STATIC_ASSERT(sizeof(i64) == 8);
AXE_STATIC_ASSERT(sizeof(u8)  == 1);
AXE_STATIC_ASSERT(sizeof(u16) == 2);
AXE_STATIC_ASSERT(sizeof(u32) == 4);
AXE_STATIC_ASSERT(sizeof(u64) == 8);

#if AXE_CPLUSPLUS_20
// consteval - only construct from compile time and ensure the lifespan is permanent
consteval Int axe_consteval_Int(size_t v) {
	Int o = static_cast<Int>(v);
	if (o < 0) throw std::exception("axe_consteval_Int");
	return o;
}
#endif

constexpr Int axe_constexpr_Int(size_t v) {
	Int o = static_cast<Int>(v);
	if (o < 0) throw std::exception("axe_constexpr_Int");
	return o;
}

} // namespace axe

#if AXE_COMPILER_VC
	#define AXE_SZ_8_JOIN(A,B)	(""     A ## B)
	#define AXE_SZ_16_JOIN(A,B)	(u"" u##A ## u##B)
	#define AXE_SZ_32_JOIN(A,B)	(U"" U##A ## u##B)
	#define AXE_SZ_W_JOIN(A,B)	(L"" L##A ## L##B)

	#define AXE_SZ_8( sz)		(""   ##sz)
	#define AXE_SZ_16(sz)		(u"" u##sz)
	#define AXE_SZ_32(sz)		(U"" U##sz)
    #define AXE_SZ_W( sz)		(L"" L##sz)

	#define AXE_CH_8( c)		axe::Char8(    c)
    #define AXE_CH_16(c)		axe::Char16(u##c)
    #define AXE_CH_32(c)		axe::Char32(U##c)
    #define AXE_CH_W( c)		axe::CharW( L##c)

#else
	#define AXE_SZ_8_JOIN(A,B)	(""  A ## B)
	#define AXE_SZ_16_JOIN(A,B)	(u"" A ## B)
	#define AXE_SZ_32_JOIN(A,B)	(U"" A ## B)
	#define AXE_SZ_W_JOIN(A,B)	(L"" A ## B)

	#define AXE_SZ_8( sz)		(""  sz)
	#define AXE_SZ_16(sz)		(u"" sz)
    #define AXE_SZ_32(sz)		(U"" sz)
    #define AXE_SZ_W( sz)		(L"" sz)

    #define AXE_CH_8( c)		axe::Char8(    c)
    #define AXE_CH_16(c)		axe::Char16(u##c)
    #define AXE_CH_32(c)		axe::Char32(U##c)
    #define AXE_CH_W( c)		axe::CharW (L##c)
#endif

#define AXE_SZ_U AXE_SZ_32
#define AXE_CH_U AXE_CH_32

#define	AXE_TYPE_LIST_BOOL(op) \
	op( bool ) \
//------

#define	AXE_TYPE_LIST_CHAR_OTHER_THAN_CHAR8(op) \
	op( ::axe::CharW  ) \
	op( ::axe::Char16 ) \
	op( ::axe::Char32 ) \
//----

#define	AXE_TYPE_LIST_CHAR(op) \
	op( ::axe::Char8  ) \
	AXE_TYPE_LIST_CHAR_OTHER_THAN_CHAR8(op) \
//----

#define	AXE_TYPE_LIST_SINT(op) \
	op( ::axe::i8   ) \
	op( ::axe::i16  ) \
	op( ::axe::i32  ) \
	op( ::axe::i64  ) \
	op( ::axe::i128 ) \
//----

#define	AXE_TYPE_LIST_UINT(op) \
	op( ::axe::u8   ) \
	op( ::axe::u16  ) \
	op( ::axe::u32  ) \
	op( ::axe::u64  ) \
	op( ::axe::u128 ) \
//----

#define	AXE_TYPE_LIST_FLOAT(op) \
/*  op(::axe::f16) */ \
	op( ::axe::f32  ) \
	op( ::axe::f64  ) \
	op( ::axe::f128 ) \
//----

#define AXE_TYPE_LIST_ALL_PRIMITIVES(op) \
	AXE_TYPE_LIST_BOOL(op)  \
	AXE_TYPE_LIST_SINT(op)  \
	AXE_TYPE_LIST_UINT(op)  \
	AXE_TYPE_LIST_FLOAT(op) \
	AXE_TYPE_LIST_CHAR(op)  \
//----

#include "TypeTraits.h"

//---- utils
template<class T, class... Args > AXE_INLINE
void axe_call_constructor(T* pDst, Args&&... args) noexcept {
	::new (pDst) T(AXE_FORWARD(args)...);
}

template<class T> AXE_INLINE
void axe_call_destructor(T* p) noexcept {
	p->~T();
}

AXE_INLINE void axe_force_crash() {
	::std::cout << "!!! axe_force_crash !!!\n";
	*reinterpret_cast<int*>(1) = 0;
}

template<class T> AXE_INLINE void axe_delete(T* p)			 noexcept { delete p; }
template<class T> AXE_INLINE void axe_delete_set_null(T* &p) noexcept { axe_delete<T>(p); p = nullptr; }

template <class Rep> AXE_INLINE void axe_sleep(Rep milliseconds) {
	::std::this_thread::sleep_for(::std::chrono::duration<Rep, ::std::milli>(milliseconds));
}

namespace axe {

template<class T> using Type_EnumInt = typename ::std::underlying_type_t<T>;
template<class T> AXE_INLINE constexpr typename Type_EnumInt<T> enumInt(T  value) { return static_cast<Type_EnumInt<T>>(value); }

template<class T> AXE_INLINE constexpr typename underlying_type_t_reference<T>		 enumIntRef(      T& value) { return *reinterpret_cast<underlying_type_t_pointer<T>>(&value); }
template<class T> AXE_INLINE constexpr typename underlying_type_t_const_reference<T> enumIntRef(const T& value) { return *reinterpret_cast<underlying_type_t_const_pointer<T>>(&value); }

template<class T> AXE_INLINE bool constexpr enumHas(const T& a, const T& b) { return static_cast<T>(enumInt(a) & enumInt(b)) != static_cast<T>(0); }

template<class T> AXE_INLINE T* constCast(const T* v) { return const_cast<T*>(v); }
template<class T> AXE_INLINE T& constCast(const T& v) { return const_cast<T&>(v); }

template<class T> AXE_INLINE void swap(T& a, T& b) { T tmp(AXE_MOVE(a)); a = AXE_MOVE(b); b = AXE_MOVE(tmp); }

template <class Obj, class Member> constexpr
intptr_t memberOffset(Member Obj::* ptrToMember) {
	Obj* c = nullptr;
	Member* m = &(c->*ptrToMember);
	return reinterpret_cast<intptr_t>(m);
}

template <class T, class R = size_t> constexpr
R charStrlen(const T* sz) {
	const auto* p = sz;
	while (*p) ++p;
	return static_cast<R>(p - sz);
}

template <class T, size_t N>
size_t arraySize(T (&arr)[N]) {
	return N;
}

} // namespace axe

//---- container
#include "../allocator/Allocator.h"

namespace axe {

template<class A, class B> using Pair = ::eastl::pair<A, B>;
template<class A, class B = typename A> AXE_NODISCARD constexpr auto Pair_make() { return Pair<A, B>(A(), B()); }
template<class A, class B> AXE_NODISCARD constexpr auto Pair_make(const A & a, const B & b) { return Pair<A, B>(a, b); }
template<class A, class B> AXE_NODISCARD constexpr auto Pair_make(A && a, B && b) { return Pair<A, B>(AXE_FORWARD(a), AXE_FORWARD(b)); }

template <class T> using UPtr = typename ::eastl::unique_ptr<T>;
template <class T, class... Args> AXE_NODISCARD AXE_INLINE
UPtr<T> UPtr_make(Args&&... args) {
	return ::eastl::make_unique<T>(AXE_FORWARD(args)...);
}

//! Reverse Enumerator
template<class T>
class Span_RevForEach_ {
	using This = Span_RevForEach_;
public:
	constexpr operator Span_RevForEach_<const T>() const { return Span_RevForEach_<const T>(_begin, _end); }
	
	class	Iter {
	public:
		constexpr Iter( T* p=nullptr ) : _p(p) {}
		constexpr operator const T*	()  { return  _p; }
		constexpr T &		operator*	()	{ return *_p; }
		constexpr void	operator++	()	{ --_p; }
		constexpr bool	operator==	( const Iter & rhs )	{ return _p == rhs._p; }
		constexpr bool	operator!=	( const Iter & rhs )	{ return _p != rhs._p; }
	private:
		T*	_p;
	};

	constexpr Iter	begin	()	const	{ return Iter(_begin); }
	constexpr Iter	end		()	const	{ return Iter(_end);   }

	constexpr static This s_make(T* begin, T* end) {
		if (begin && end) {
			return This(end - 1, begin - 1);
		} else {
			return This(nullptr, nullptr);
		}
	}
private:
	constexpr Span_RevForEach_(T* begin, T* end) : _begin(begin), _end(end) {}
	
	T*		_begin;
	T*		_end;
};

template <class T> using Span = typename ::eastl::span<T>; // mutable
using ByteSpan = Span<const u8>;

template <class DST, class SRC> AXE_INLINE 
Span<DST> spanCast(Span<SRC> src) {
	size_t sizeInBytes = src.size() * sizeof(SRC);
	return Span<DST>(reinterpret_cast<DST*>(src.data()), sizeInBytes / sizeof(DST));
}

template <class T, size_t N, bool bEnableOverflow = true>
struct Vector_Base {
	using Type = typename ::eastl::fixed_vector<T, N, bEnableOverflow>;
};

template <class T>
struct Vector_Base<T, 0, true> {
	using Type = typename ::eastl::vector<T>;
};

template <class T, size_t N = 0, bool bEnableOverflow = true>
class Vector : public Vector_Base<T, N, bEnableOverflow>::Type {
	using Base = typename Vector_Base<T, N, bEnableOverflow>::Type;
	using This = Vector;
public:

	using Base::begin;
	using Base::end;
	using Base::kMaxSize;
	using Base::resize;
	using Base::size;

#if 1 // let compiler gen move semantics code, and if you hava custom ctor or custom ctor impl then use #else version  
	using Base::Base;
#else
	Vector() EA_NOEXCEPT_IF(EA_NOEXCEPT_EXPR(EASTL_VECTOR_DEFAULT_ALLOCATOR)) = default;
	Vector(::std::initializer_list<T> ilist) noexcept : Base(ilist) {}
	Vector(This && x)			   noexcept = default;
	This& operator=(const This& x) noexcept = default;
	This& operator=(This&& x)				= default;
	Vector(size_t n, const T& value)		= default;
#endif

	void appendRange(const Span<const T>& rhs) { Base::insert(end(), rhs.begin(), rhs.end()); }
	
	template<Int M>
	constexpr void appendRange(Vector<T, M> && src) { Base::operator=(AXE_MOVE(src)); }

	Span<      T> span()			{ return Span<      T>(begin(), end()); }
	Span<const T> span() const		{ return Span<const T>(begin(), end()); }

	operator Span<      T>()		{ return span(); }
	operator Span<const T>() const	{ return span(); }

	Span<      T> subspan(size_t offset, size_t count)			{ return Span<      T>(begin() + offset, count); }
	Span<const T> subspan(size_t offset, size_t count) const	{ return Span<const T>(begin() + offset, count); }

	Span<      T> subspan(size_t offset)		{ return subspan(offset, size() - offset); }
	Span<const T> subspan(size_t offset) const	{ return subspan(offset, size() - offset); }

	bool inBound(int i) const { return i >= 0 && i < Base::size(); }

	void remove(const T& value) { ::eastl::remove(begin(), end(), value); }

	void eraseUnsorted(const T& value) {
		auto it = ::eastl::find(begin(), end(), value);
		if (it != end()) {
			Base::erase_unsorted(it);
		}
	}

	void resizeToLocalBufSize() { Base::resize(N); }

	void move(This& rhs) { Base::clear(); *this = ::eastl::move(rhs); }

	void eraseAllIfEquals(const T& value) {
		Base::erase(::eastl::remove_if(begin(), end(),
			[value](const T& one) {
				return one == value;
			}), 
			end()
		);
	}
	
	template<class TT> using RevForEach_ = Span_RevForEach_<TT>;
	constexpr auto revForEach	()			{ return RevForEach_<      T>::s_make( data(), data() + size() ); }
	constexpr auto revForEach	() const{ return RevForEach_<const T>::s_make( data(), data() + size() ); }
}; // Vector


template <class T> using List_Base = typename ::eastl::list<T>;
template <class T>
class List : public List_Base<T> {
	using Base		= typename List_Base<T>;
	using size_type = typename Base::size_type;
public:

	using Base::begin;
	using Base::end;
	using Base::size;

			 List() = default;
	explicit List(size_type n)						noexcept : Base(n)	   {}
			 List(::std::initializer_list<T> ilist)	noexcept : Base(ilist) {}

	Span<      T> span()			{ return Span<      T>(begin(), end()); }
	Span<const T> span() const		{ return Span<const T>(begin(), end()); }

	operator Span<      T>()		{ return span(); }
	operator Span<const T>() const	{ return span(); }

	void appendRange(const Span<const T>& r) { Base::insert_range(r.begin(), r.end()); }

	bool inBound(int i) const { return i >= 0 && i < size(); }
}; // List


template <class KEY, class VALUE>	using Map		= typename ::eastl::map<KEY, VALUE>;
template <class KEY, class VALUE>	using HashMap	= typename ::eastl::hash_map<KEY, VALUE>;
template <class KEY, class VALUE>	using VectorMap	= typename ::eastl::vector_map<KEY, VALUE>;
template <class VALUE>				using StringMap	= typename ::eastl::string_map<VALUE>;
template <class KEY>				using Set		= typename ::eastl::set<KEY>;
template <size_t N>					using Bitset	= typename ::eastl::bitset<N>;
template <class T>					using Opt		= typename ::eastl::optional<T>;

using Any = typename ::eastl::any;

template <class T, class... Args> AXE_NODISCARD
AXE_INLINE Any Any_make(Args&&... args) {
	return ::eastl::make_any<T>(AXE_FORWARD(args)...);
}

enum class StrCase : u8 {
	Ignore,
	Sensitive,
};

enum class CmpResult : u8 {
	Equal,
	Greater,
	Lesser,
};

AXE_INLINE constexpr CmpResult CmpResult_fromInt(Int v) {
	return v == 0 ? CmpResult::Equal
		  : v > 0 ? CmpResult::Greater
				  : CmpResult::Lesser; 
}

template<class T, size_t N, bool bEnableOverflow = true> class StringT;

template<class T> using StrViewT_Base = typename ::eastl::basic_string_view<T>;
template<class T>
class StrViewT : public StrViewT_Base<T> { // mutable strview
	using Base			= typename StrViewT_Base<T>;
	using const_pointer = typename Base::const_pointer;

	using Base::mnCount;
	using Base::mpBegin;

public:
	using size_type	= typename Base::size_type;
	
	using SplitResult = Pair<StrViewT<T>, StrViewT<T>>;
	
	using Base::begin;
	using Base::end;
	using Base::empty;
	using Base::size;
	using Base::find;
	using Base::compare;
	using Base::data;
	using Base::front;
	using Base::back;

						constexpr StrViewT() = default;
						constexpr StrViewT(const StrViewT& other)				 noexcept : Base(other) {}
						constexpr StrViewT(const T* s)							 noexcept : Base(s) {}
						constexpr explicit StrViewT(const T* s, size_type count) noexcept : Base(s, count) {}
						constexpr explicit StrViewT(T& ch)						 noexcept : Base(&ch, 1) {}
						constexpr StrViewT(const Base& s)						 noexcept : Base(s.data(), s.size()) {}
	template<size_t N>	constexpr StrViewT(const StringT<T, N>& s)				 noexcept : Base(s.data(), s.size()) {}

	explicit operator bool() const { return !empty(); }

	
	Span<      T> span()			{ return Span<      T>(begin(), end()); }
	Span<const T> span() const		{ return Span<const T>(begin(), end()); }
	
	const 	T&		operator[]	(int i)		const	{ return at(i); }
	const 	T&		at			(int i)		const	{ _checkBound(i); return mpBegin[i]; }
	const 	T&		unsafe_at	(int i)		const	{ return mpBegin[i]; }
	 	  	T*		tryAt		(int i)				{ return inBound(i) ? &mpBegin[i] : nullptr; }
	const 	T*		tryAt		(int i)		const	{ return inBound(i) ? &mpBegin[i] : nullptr; }
	const 	T&		back		(int i = 0)	const	{ return at(mnCount - i - 1); }
	const 	T&		unsafe_back	(int i = 0)	const	{ return unsafe_at(mnCount - i - 1); }

			bool	inBound		(int i)		const	{ return i >= 0 && i < mnCount; }

	StrViewT<T> extractFromPrefix(StrViewT prefix) const {
		return starts_with(prefix) ? sliceFrom(prefix.size()) : StrViewT();
	}

	StrViewT<T> sliceFrom(Int offset)			const { return slice(offset, mnCount - offset); }
	StrViewT<T> sliceBack(Int offset)			const { return slice(mnCount - offset, offset); }
	StrViewT<T> sliceFromAndBack(Int offset)	const { return slice(offset, mnCount - offset - offset); }

	StrViewT<T> slice(Int offset, Int size) const {
		if (offset < 0 || size < 0 || offset + size > static_cast<Int>(mnCount)) // Warning C4018 : '>': signed/unsigned mismatch
			throw std::out_of_range("StrViewT::slice");
		return StrViewT(begin() + offset, size);
	}

	SplitResult splitByIndex (Opt<int> index, Int separatorSize);
	
	Opt<Int>  find	  (StrViewT str, StrCase sc);
	Opt<Int>  findBack(StrViewT str, StrCase sc);
	
	CmpResult compare (StrViewT r, StrCase sc) noexcept;
	
	constexpr SplitResult split(StrViewT str, StrCase sc = StrCase::Sensitive) {
		return splitByIndex(find(str, sc), str.size());
	}
	constexpr SplitResult splitBack(StrViewT str, StrCase sc = StrCase::Sensitive) {
		return splitByIndex(findBack(str, sc), str.size());
	}
	
private:
	void _checkBound(int i) const {
		if (!inBound(i))
			throw std::out_of_range("StrViewT::_checkBound");
	}
}; // StrViewT

template<class T> AXE_INLINE
auto StrViewT<T>::splitByIndex(Opt<int> index, Int separatorSize) -> SplitResult {
	using Size_T = decltype(separatorSize);
	if (empty() || !index || index.value() < 0) {
		return Pair_make( *this, SplitResult::second_type() );
	} else if (index.value() >= size()) {
		return Pair_make( SplitResult::second_type(), *this );
	} else {
		Size_T second = ::eastl::min(index.value() + separatorSize, static_cast<Size_T>(size()));
		return Pair_make( slice(0, index.value()), sliceFrom(second) );
	}
}

template<class T> AXE_INLINE
Opt<Int> StrViewT<T>::find(StrViewT<T> str, StrCase sc) {
	Int sliceSize = str.size();
	if (sliceSize > static_cast<Int>(size())) return eastl::nullopt; // Warning C4018 : '>': signed/unsigned mismatch
	Int loop = size() - str.size() + 1;
	for (Int i = 0; i < loop; ++i) {
		auto ret = slice(i, sliceSize).compare(str, sc);
		if (ret == CmpResult::Equal) {
			return i;
		}
	}
	return eastl::nullopt;
}

template<class T> AXE_INLINE
Opt<Int> StrViewT<T>::findBack(StrViewT<T> str, StrCase sc) {
	Int sliceSize = str.size();
	if (sliceSize > static_cast<Int>(size())) return eastl::nullopt; // Warning C4018 : '>': signed/unsigned mismatch
	Int loop = size() - str.size() + 1;
	static_assert(std::is_signed_v<Int>);
	for (Int i = loop - 1; i >= 0; --i) {
		auto ret = slice(i, sliceSize).compare(str, sc);
		if (ret == CmpResult::Equal) {
			return i;
		}
	}
	return eastl::nullopt;
}

template<class T> AXE_INLINE
CmpResult StrViewT<T>::compare(StrViewT<T> r, StrCase sc) noexcept {
	auto funcSensitive = [&](const T& a, const T& b) -> CmpResult {
		auto diff = a - b;
		return CmpResult_fromInt(diff);
	};
	auto isUpper = [&](const T& ch) -> bool {
		return ch >= 'A' && ch <= 'Z';
	};
	auto toLower = [&](const T& ch) -> T {
		return isUpper(ch) ? (ch - 'A' + 'a') : ch;
	};
	auto funcIgnored = [&](const T& a_, const T& b_) -> CmpResult {
		auto a = toLower(a_);
		auto b = toLower(b_);
		return funcSensitive(a, b);
	};
	
	if (size() == 0 && r.size() == 0) return CmpResult::Equal;
	if (size() == r.size() && r.data() == data()) return CmpResult::Equal;
	
	Int n = eastl::min(size(), r.size());
	const T* p0 = data();
	const T* p1 = r.data();

	for (Int i = 0; i < n; ++p0, ++p1, i++) {
		CmpResult res;
		if (sc == StrCase::Ignore) {
			res = funcIgnored(*p0, *p1);
		} else {
			res = funcSensitive(*p0, *p1);
		}
		if (res != CmpResult::Equal) return res;
	}
	return CmpResult_fromInt(size() - r.size());
}

using StrViewA  = StrViewT<Char8>;
using StrViewW  = StrViewT<CharW>;

using StrView8  = StrViewT<Char8>;
using StrView16 = StrViewT<Char16>;
using StrView32 = StrViewT<Char32>;


template<class T, size_t N, bool bEnableOverflow = true>
class StringT_Base {
public:
	using Type = typename ::eastl::fixed_string<T, N, bEnableOverflow>;
};

template<class T>
class StringT_Base<T, 0, true> {
public:
	using Type = typename ::eastl::basic_string<T>;
};

template<class T, size_t N, bool bEnableOverflow /*= true*/>
class StringT : public StringT_Base<T, N, bEnableOverflow>::Type {
	using This = StringT;
	using Base = typename StringT_Base<T, N, bEnableOverflow>::Type;
public:
	using view_type = typename ::eastl::basic_string_view<T>;
	using StrViewT	= typename StrViewT<T>;

	using Base::npos;
	using Base::append;
	using Base::assign;
	using Base::copy;
	
	using Base::begin;
	using Base::end;
	using Base::empty;
	using Base::data;
	using Base::size;

						StringT() = default;
						StringT(const T* begin, const T* end)	noexcept : Base(begin, end) {}
						StringT(const T* p, size_t n)			noexcept : Base(p, n) {}
						StringT(StrViewT view)					noexcept : Base(view.data(), view.size()) {}
						StringT(StringT&& str)					noexcept : Base(std::move(str)) {}
						StringT(const T* sz)					noexcept : Base(sz) {}
						StringT(const StringT& s)				noexcept : Base(s.data(), s.size()) {}
						StringT(const Base& s)					noexcept : Base(s.data(), s.size()) {}
	template<size_t M>	StringT(const StringT<T, M>& s)			noexcept : Base(s.data(), s.size()) {}

	explicit operator bool() const { return !Base::empty(); }

						void operator= (const StringT& s)		{ Base::assign(s.data(), s.size()); }
	template<size_t N>	void operator= (const StringT<T, N>& s)	{ Base::assign(s.data(), s.size()); }
	template<class R>	void operator= (R&& r)					{ Base::operator=(AXE_FORWARD(r)); }

						void operator+=(StrViewT s)				{ Base::append(s.begin(), s.end()); }
	template<size_t N>	void operator+=(const StringT<T, N>& s) { Base::append(s.begin(), s.end()); }
	template<class R>	void operator+=(const R& r)				{ Base::operator+=(r); }

						void append(const StrViewT& s)			{ Base::append(s.data(), s.size()); }
						void append(T& ch)						{ Base::append(StrViewT(ch)); }
						void append(const StringT& s)			{ Base::append(s.data(), s.size()); }
	template<size_t M>	void append(const StringT<T, M>& s)		{ Base::append(s.data(), s.size()); }

						void assign(const StrViewT& s)			{ Base::assign(s.data(), s.size()); }

	template <class... ARGS>
	void append(ARGS&&... args) {
		StrViewT views[]{ AXE_FORWARD(args)... };
		size_t n = sizeof...(args);
		if (!n) return;
		for (size_t i = 0; i < n; ++i) {
			const auto& sv = views[i];
			if (sv) append(sv);
		}
	}

	template <class... ARGS>
	void appendFormat(ARGS&&... args) {
		fmt::format_to(std::back_inserter(*this), AXE_FORWARD(args)...);
	}

	template <class... ARGS>
	void set(ARGS&&... args) {
		Base::clear();
		append(AXE_FORWARD(args)...);
	}

	template <class... ARGS>
	void format(ARGS&&... args) {
		Base::clear();
		appendFormat(AXE_FORWARD(args)...);
	}

	template <class... ARGS>
	static This s_format(ARGS&&... args) {
		This str;
		str.format(AXE_FORWARD(args)...);
		return str;
	}

	StrViewT	view() const { return StrViewT(data(), size()); }

	void replaceChars(T from, T to) {
		auto* s = begin();
		auto* e = end();
		for ( ; s < e; ++ s) {
			if (*s == from) *s = to;
		}
	}

	void resizeToLocalBufSize() { Base::resize(N); }
	
	static This s_make(const T* sz) {
		return This(StrView_c_str(sz));
	}
}; // StringT


template<size_t N, bool bEnableOverflow = true> using StringA_  = StringT<Char8, N, bEnableOverflow>;
template<size_t N, bool bEnableOverflow = true> using StringW_  = StringT<CharW, N, bEnableOverflow>;

template<size_t N, bool bEnableOverflow = true> using String8_  = StringT<Char8,  N, bEnableOverflow>;
template<size_t N, bool bEnableOverflow = true> using String16_ = StringT<Char16, N, bEnableOverflow>;
template<size_t N, bool bEnableOverflow = true> using String32_ = StringT<Char32, N, bEnableOverflow>;

using TempStringA = StringA_<220>;
using TempStringW = StringW_<220>;

using StringA = StringA_<0>;
using StringW = StringW_<0>;

using StrView = StrViewA;
using String  = StringA;

template<class T, size_t N> inline bool operator==(const StringT<T, N>& lhs, StrViewT<T> rhs) { return lhs.compare(rhs.data()) == 0; }
template<class T, size_t N> inline bool operator!=(const StringT<T, N>& lhs, StrViewT<T> rhs) { return lhs.compare(rhs.data()) != 0; }

template<class T, size_t N, size_t M> inline bool operator==(const StringT<T, N>& lhs, const StringT<T, M>& rhs) { return lhs.compare(rhs.data()) == 0; }
template<class T, size_t N, size_t M> inline bool operator!=(const StringT<T, N>& lhs, const StringT<T, M>& rhs) { return lhs.compare(rhs.data()) != 0; }

template<class T, size_t N> inline bool operator==(StrViewT<T> lhs, const StringT<T, N>& rhs) { return rhs.compare(lhs.data()) == 0; }
template<class T, size_t N> inline bool operator!=(StrViewT<T> lhs, const StringT<T, N>& rhs) { return rhs.compare(lhs.data()) != 0; }

template<class T> inline bool operator==(StrViewT<T> lhs, const T* rhs) { return lhs.compare(rhs) == 0; }
template<class T> inline bool operator!=(StrViewT<T> lhs, const T* rhs) { return lhs.compare(rhs) != 0; }

template<class T, size_t N> inline
StringT<T, N> operator+(const StringT<T, N>& a, StrViewT<T> b) {
	StringT<T, N> o;
	o.reserve(a.size() + b.size());
	o.append(a.begin(), a.end());
	o.append(b.begin(), b.end());
	return o;
}

template<class T, size_t N, size_t M> inline
StringT<T, N> operator+(const StringT<T, N>& a, const StringT<T, M>& b) {
	return a + b.view();
}

template<class T, size_t N> inline
StringT<T, N> operator+(const StringT<T, N>& a, const T* b) {
	StrViewT<T> view(b, charStrlen(b));
	return a + view;
}

AXE_NODISCARD AXE_INLINE StrView StrView_make(ByteSpan s) {
	return StrView(reinterpret_cast<const char*>(s.data()), s.size());
}

AXE_NODISCARD AXE_INLINE ByteSpan ByteSpan_make(StrView v) {
	return ByteSpan(reinterpret_cast<const u8*>(v.data()), v.size());
}

template<class SRC> inline
ByteSpan ByteSpan_make(Span<SRC> v) {
	using DST = typename ByteSpan::element_type;
	return spanCast<DST>(v);
}

template<size_t N> using String_ = StringA_<N>;
using TempString = TempStringA;

template<size_t N> struct CharBySize;
template<> struct CharBySize<AXE_SIZEOF(Char8)>  { using Type = Char8; };
template<> struct CharBySize<AXE_SIZEOF(Char16)> { using Type = Char16; };
template<> struct CharBySize<AXE_SIZEOF(Char32)> { using Type = Char32; };

using CharW_Native = typename CharBySize<AXE_SIZEOF(CharW)>::Type;

struct WCharUtil {
	WCharUtil() = delete;

	using Char = typename CharBySize<sizeof(CharW)>::Type;

	 Char  toChar(CharW c) { return static_cast< Char>(c); }
	CharW toWChar(Char  c) { return static_cast<CharW>(c); }
};

AXE_INLINE			CharW_Native	CharW_toNative(      CharW   v) { return static_cast<           CharW_Native  >(v); }
AXE_INLINE			CharW_Native&	CharW_toNative(      CharW&  v) { return reinterpret_cast<      CharW_Native& >(v); }
AXE_INLINE			CharW_Native*	CharW_toNative(      CharW*  v) { return reinterpret_cast<      CharW_Native* >(v); }
AXE_INLINE			CharW_Native**	CharW_toNative(      CharW** v) { return reinterpret_cast<      CharW_Native**>(v); }
AXE_INLINE	const	CharW_Native&	CharW_toNative(const CharW&  v) { return reinterpret_cast<const CharW_Native& >(v); }
AXE_INLINE	const	CharW_Native*	CharW_toNative(const CharW*  v) { return reinterpret_cast<const CharW_Native* >(v); }
AXE_INLINE	const	CharW_Native**	CharW_toNative(const CharW** v) { return reinterpret_cast<const CharW_Native**>(v); }

inline StrView8  StrView_c_str(const Char8  * s) { return s ? StrView8 (s, strlen(s))	  : StrView8 (); }
inline StrView16 StrView_c_str(const Char16 * s) { return s ? StrView16(s, charStrlen(s)) : StrView16(); }
inline StrView32 StrView_c_str(const Char32 * s) { return s ? StrView32(s, charStrlen(s)) : StrView32(); }
inline StrViewW  StrView_c_str(const CharW  * s) { return s ? StrViewW (s, wcslen(s))	  : StrViewW (); }


template <class T> using AtomicT = typename ::eastl::atomic<T>;
using AtomicInt8	= AtomicT<i8>;
using AtomicInt16	= AtomicT<i16>;
using AtomicInt32	= AtomicT<i32>;
using AtomicInt64	= AtomicT<i64>;

using AtomicUInt8	= AtomicT<u8>;
using AtomicUInt16	= AtomicT<u16>;
using AtomicUInt32	= AtomicT<u32>;
using AtomicUInt64	= AtomicT<u64>;

using AtomicInt		= AtomicT<int>;
using AtomicUInt	= AtomicT<unsigned int>;

template <int... ints>	 using IntSequence		  = typename ::eastl::integer_sequence<int, ints...>;
template <int N>		 using IntSequence_make	  = typename ::eastl::make_integer_sequence<int, N>;
template <int N>		 using IndexSequence_make = typename IntSequence_make<N>;
template <typename... T> using IndexSequenceFor	  = typename IndexSequence_make<sizeof...(T)>;

template <class... ARGS> using TupleT_Base = typename ::eastl::tuple<ARGS...>;
template <class... ARGS> class Tuple;

template<
	class TUPLE0, int... INDEX0,
	class TUPLE1, int... INDEX1
> AXE_INLINE constexpr
auto Tuple_join_helper(	const TUPLE0& t0, const IntSequence<INDEX0...>&,
						const TUPLE1& t1, const IntSequence<INDEX1...>&)
{
	return Tuple_make(
		t0.template get<INDEX0>() ...,
		t1.template get<INDEX1>() ...
	);
}

template<class TUPLE0, class TUPLE1>
AXE_INLINE constexpr
auto Tuple_join(const TUPLE0& t0, const TUPLE1& t1) {
	return Tuple_join_helper(t0, IntSequence_make<TUPLE0::kSize>(),
							 t1, IntSequence_make<TUPLE1::kSize>());
}

template<class...T> struct Tuple_JoinType_Helper;

template<
	class TUPLE0, Int... INDEX0,
	class TUPLE1, Int... INDEX1
>
struct Tuple_JoinType_Helper<	TUPLE0, IntSequence<INDEX0...>, 
								TUPLE1, IntSequence<INDEX1...> >
{
	using Type = Tuple<	typename TUPLE0::template Element<INDEX0> ...,
						typename TUPLE1::template Element<INDEX1> ...
						>;
};

template<class TUPLE0, class TUPLE1>
struct Tuple_JoinType {
	using Type = typename Tuple_JoinType_Helper<	TUPLE0, IntSequence_make<TUPLE0::kSize>,
													TUPLE1, IntSequence_make<TUPLE1::kSize>
													>::Type;
};

template<class TUPLE, class FUNC, Int N>
struct Tuple_ForEach {
	static void onEach(TUPLE* tuple, FUNC func) {
		static constexpr Int index = N-1;
		static_assert(index >= 0 && index < TUPLE::kSize);

		Tuple_ForEach<TUPLE, FUNC, index>::onEach(tuple, func);
		func(index, tuple->template get<index>());
	}
};
template<class TUPLE, class FUNC> 
struct Tuple_ForEach<TUPLE, FUNC, 0> { static void onEach(TUPLE* tuple, FUNC h) {} };

template<class TUPLE, class HANDLER, Int N, class... ARGS>
struct Tuple_ForEachType {
	static void onEach(ARGS&&... args) {
		if constexpr (TUPLE::kSize <= 0) {
			return;
		} else {
			static constexpr Int index = N-1;
			static_assert(index >= 0 && index < TUPLE::kSize);

			using Elem = typename TUPLE::template Element<index>;

			if constexpr (index > 0) {
				Tuple_ForEachType<TUPLE, HANDLER, index, ARGS...>::onEach(AXE_FORWARD(args)...);
			}

			HANDLER::template onEach<index, Elem>(AXE_FORWARD(args)...);
		}
	}
};

template <class... ARGS>
class Tuple : public TupleT_Base<ARGS...> {
	using This = Tuple;
	using Base = typename TupleT_Base<ARGS...>;
public:
	static constexpr size_t kSize = ::eastl::tuple_size_v<This>;

	AXE_INLINE constexpr size_t size() const { return kSize; }

	using Base::tuple;

	template<int INDEX> using Element = typename ::eastl::tuple_element<INDEX, Base>::type;
	template<int INDEX, class T = Element<INDEX>> AXE_INLINE constexpr       T& get()				{ return ::eastl::get<INDEX>(*this); }
	template<int INDEX, class T = Element<INDEX>> AXE_INLINE constexpr const T& get() const			{ return ::eastl::get<INDEX>(*this); }

	//template<class FUNC>	constexpr void forEach(FUNC& h)					{ UnrollHelper<      This, FUNC, kSize>::call(this, h); } // TODO will remove later
	//template<class FUNC>	constexpr void forEach(FUNC&& h) const			{ UnrollHelper<const This, FUNC, kSize>::call(this, h); } // TODO will remove later
	template<class HANDLER> constexpr static void s_forEachType(HANDLER& h) { UnrollTypeHelper<HANDLER, kSize>::call(h); }

	template<class FUNC>	constexpr void forEachReverse(FUNC& h)				   { UnrollHelperReverse<      This, FUNC, kSize>::call(this, h); }
	template<class FUNC>	constexpr void forEachReverse(FUNC&& h) const		   { UnrollHelperReverse<const This, FUNC, kSize>::call(this, h); }
	template<class HANDLER> constexpr static void s_forEachTypeReverse(HANDLER& h) { UnrollTypeHelperReverse<HANDLER, kSize>::call(h); }

	template<class TUPLE2> auto join(const TUPLE2& tuple2) const { return Tuple_join(*this, tuple2); }

	template<class TUPLE2>
	using JoinType = typename Tuple_JoinType<This, TUPLE2>::Type;
	
	template<class FUNC>
	constexpr void forEach(FUNC func) {
		Tuple_ForEach<This, FUNC, kSize>::onEach(this, func);
	}

	template<class FUNC>
	constexpr void forEach(FUNC func) const {
		Tuple_ForEach<const This, FUNC, kSize>::onEach(this, func);
	}

	template<class HANDLER, class... ARGS>
	constexpr static void ForEachType(ARGS&&... args) {
		Tuple_ForEachType<This, HANDLER, kSize, ARGS...>::onEach(AXE_FORWARD(args)...);
	}
	
	void onFormat(fmt::format_context& ctx) const {
		TempString s("Tuple[");
		forEach([&s](auto index, const auto& value) {
			if (index > 0) s.append(", ");
			s.appendFormat("{}", value);
		});
		s.append("]");
		fmt::format_to(ctx.out(), s);
	}

private:
	template<class TUPLE, class FUNC, int N> struct UnrollHelper;
	template<class TUPLE, class FUNC> struct UnrollHelper<TUPLE, FUNC, 0> { static void call(TUPLE* tuple, FUNC& func) {} };

	template<class TUPLE, class FUNC, int N>
	struct UnrollHelper {
		static void call(TUPLE* tuple, FUNC& func) {
			static constexpr int INDEX = N-1;
			UnrollHelper<TUPLE, FUNC, INDEX>::call(tuple, func);
			func(INDEX, tuple->template get<INDEX>());
		}
	};

	template<class TUPLE, class FUNC, int N> struct UnrollHelperReverse;
	template<class TUPLE, class FUNC> struct UnrollHelperReverse<TUPLE, FUNC, 0> { static void call(TUPLE* tuple, FUNC& func) {} };
	template<class TUPLE, class FUNC, int N>
	struct UnrollHelperReverse {
		static void call(TUPLE* tuple, FUNC& func) {
			static constexpr int INDEX = N-1;
			if (INDEX >= 0)
			{
				func(INDEX, tuple->template get<INDEX>());
				UnrollHelperReverse<TUPLE, FUNC, INDEX>::call(tuple, func);
			}
		}
	};

	template<class HANDLER, int N> struct UnrollTypeHelper;
	template<class HANDLER> struct UnrollTypeHelper<HANDLER, 0> { static void call(HANDLER& h) {} };

	template<class HANDLER, int N>
	struct UnrollTypeHelper {
		static void call(HANDLER& h) {
			static constexpr int INDEX = N-1;
			using Field = typename Tuple::template Element<INDEX>;
			UnrollTypeHelper<HANDLER, INDEX>::call(h);
			h.template handle< INDEX, Field >();
		}
	};

	template<class HANDLER, int N> struct UnrollTypeHelperReverse;
	template<class HANDLER> struct UnrollTypeHelperReverse<HANDLER, 0> { static void call(HANDLER& h) {} };

	template<class HANDLER, int N>
	struct UnrollTypeHelperReverse {
		static void call(HANDLER& h) {
			static constexpr int INDEX = N-1;
			using Field = typename Tuple::template Element<INDEX>;
			if (INDEX >= 0)
			{
				h.template handle< INDEX, Field >();
				UnrollTypeHelperReverse<HANDLER, INDEX>::call(h);
			}
		}
	};
}; // Tuple

template <class... ARGS> AXE_NODISCARD
AXE_INLINE constexpr auto Tuple_make(ARGS&&... args) {
	return Tuple<ARGS...>(AXE_FORWARD(args)...);
}

} // namespace axe

namespace eastl {
	// kind of EASTL/tuple.h
	template <class... Ts>
	struct tuple_size<::axe::Tuple<Ts...> > : public eastl::integral_constant<size_t, sizeof...(Ts)> {};

	template <size_t I, class... Ts>
	struct tuple_element<I, ::axe::Tuple<Ts...> > : public eastl::tuple_element<I, ::axe::Tuple<Ts...>> {};
} // namespace eastl


#include "../string/Fmt.h"

template<>
struct fmt::formatter<axe::StrViewA> {
	static auto parse(fmt::format_parse_context& ctx) { return ctx.begin(); }
	static auto format(const axe::StrViewA& v, fmt::format_context& ctx) {
		auto it = *ctx.out();
		for (const auto& c : v) {
			it = c;
			it++;
		}
		return ctx.out();
	}
};

template<class T>
struct fmt::formatter<T, typename ::axe::enable_if_t<::axe::is_enum_v<T>, char>> {
	static auto parse(fmt::format_parse_context& ctx) { return ctx.begin(); }
	static auto format(const T& v, fmt::format_context& ctx) {
		using namespace axe;
		return formatter<StrView>::format(StrView_c_str(enumStr(v)), ctx);
	}
};

namespace axe {

class SrcLoc {
public:
	AXE_INLINE SrcLoc(const char* func_ = "" , const char* file_ = "", int line_ = 0) noexcept
		: file(file_)
		, func(func_)
		, line(line_)
	{}

	void onFormat(fmt::format_context& ctx) const {
		fmt::format_to(ctx.out(), "Source: {}:{} - {}", StrView_c_str(file), line, StrView_c_str(func));
	}

	const char* file = "";
	const char* func = "";
	int			line = 0;
}; // SrcLoc

// AXE_FORMATTER(SrcLoc) vs2026 issue ???
// AXE_FORMATTER_T(class... ARGS, Tuple<ARGS...>) vs2026 issue ???

} // namespace axe


template<>
struct fmt::formatter<::axe::SrcLoc> {
	static auto parse(fmt::format_parse_context& ctx) { return ctx.begin(); }
	static auto format(const ::axe::SrcLoc& v, fmt::format_context& ctx) {
		v.onFormat(ctx);
		return ctx.out();
	}
};

template<class... ARGS>
struct fmt::formatter<::axe::Tuple<ARGS...>> {
	static auto parse(fmt::format_parse_context& ctx) { return ctx.begin(); }
	static auto format(const ::axe::Tuple<ARGS...>& v, fmt::format_context& ctx) {
		v.onFormat(ctx);
		return ctx.out();
	}
};


AXE_INLINE
std::ostream& operator<<(std::ostream& s, const axe::SrcLoc& loc) {
	s << " Source: " << loc.file << ":" << loc.line << " - " << loc.func;
	return s;
}

#include "Error.h"

//---- safecast
namespace axe {

template <class T, class ENABLE = void>
struct Type_IntOrEnumInt_T { using Type = T; }; 

template <class T>
struct Type_IntOrEnumInt_T<T, axe::enable_if_t< axe::is_enum_v<T> >> {
	using Type = underlying_type_t<T>;
}; 

template<class T> using Type_IntOrEnumInt = typename Type_IntOrEnumInt_T<T>::Type;

template<class DST, class SRC> AXE_INLINE
constexpr bool axe_try_safe_assign_(DST& dst, const SRC& src) noexcept {
	if constexpr (is_same_v<remove_cv_t<DST>, remove_cv_t<SRC>>) {
		dst = src;
		return true;
	} else if constexpr (is_floating_point_v<SRC> && is_floating_point_v<DST>) {
		// float -> float
		dst = static_cast<DST>(src);
		return true;
	} else if constexpr (is_integral_v<SRC> && is_floating_point_v<DST>) {
		// int -> float
		dst = static_cast<DST>(src);
		return true;
	} else if constexpr (is_floating_point_v<SRC> && is_integral_v<DST>) {
		// float -> int
		using DST_LIMIT = std::numeric_limits<DST>;
		using FLOAT_TYPE = SRC;
		if (src < static_cast<FLOAT_TYPE>(DST_LIMIT::lowest())) { AXE_ASSERT(false); return false; }
		if (src > static_cast<FLOAT_TYPE>(DST_LIMIT::max()   )) { AXE_ASSERT(false); return false; }
		dst = static_cast<DST>(src);
		return true;
	} else {
		// enum/int -> enum/int
		using DST_INT = Type_IntOrEnumInt<DST>;
		using SRC_INT = Type_IntOrEnumInt<SRC>;
		
		if (!::eastl::in_range<DST_INT>(static_cast<SRC_INT>(src))) {
			AXE_ASSERT(false);
			return false;
		}
		dst = static_cast<DST>(src);
		return true;
	}
}

template<class DST, class SRC> AXE_INLINE
constexpr void axe_try_safe_assign(DST& dst, const SRC& src) {
	if constexpr (is_same_v<remove_cv_t<DST>, remove_cv_t<SRC>>) {
		dst = src;
	} else {
		if (false == axe_try_safe_assign_<DST>(dst, src)) {
			throw Error_SafeCast(AXE_LOC);
		}
	}
}

template<class DST, class SRC> constexpr
DST axe_safe_cast_to(const SRC& src) {
	DST o; axe_try_safe_assign(o, src); return o;
}

template<class SRC>
struct axe_safe_cast_from {
	const SRC& src;
	constexpr axe_safe_cast_from(const SRC& src_) : src(src_) {}
	template <typename DST>	constexpr operator DST() const { return axe_safe_cast_to<DST>(src); }
};

template<class SRC>
struct axe_static_cast_from {
	SRC& src;
	constexpr axe_static_cast_from(SRC& src_) : src(src_) {}
	template <typename DST>	constexpr operator DST() const { return static_cast<DST>(src); }
};

template<class SRC>
struct axe_reinterpret_cast_from {
	SRC& src;
	constexpr axe_reinterpret_cast_from(SRC& src_) : src(src_) {}
	template <typename DST>	constexpr operator DST() const { return reinterpret_cast<DST>(src); }
};

// this cast can over come function pointer to void*
template<class DST, class SRC> AXE_INLINE
constexpr DST axe_bit_cast(const SRC& src) {
	// std::bit_cast needs c++20, so use union work around
	union Wrap {
		constexpr Wrap(const SRC& src_) : src(src_) {}
		DST dst;
		SRC src;
	};
	static_assert(sizeof(DST) == sizeof(SRC));
	return Wrap(src).dst;
}

} // namespace axe

//---- scoped
namespace axe {

template<class T>
class ScopedValue : public NonCopyable {
public:
	explicit ScopedValue(T& p)						noexcept : _p(&p) { _oldValue = p; }
	explicit ScopedValue(T& p, const T& newValue)	noexcept : ScopedValue(p) { p = newValue; }

	explicit ScopedValue(ScopedValue && r) noexcept {
		_p = r._p;
		_oldValue = r._oldValue;
		r._p = nullptr;
	}

	~ScopedValue() noexcept { discard(); }

	void discard() noexcept {
		if (_p) {
			*_p = _oldValue;
			_p = nullptr;
		}
	}

	explicit operator bool() const { return _p != nullptr; }

	T* ptr()		{ return _p; }
	T& value()		{ return *_p; }

	T* operator->() { return _p; }

private:
	T* _p = nullptr;
	T _oldValue;
}; // ScopedValue

template<class T> AXE_NODISCARD AXE_INLINE auto ScopedValue_make(T& p)					 { return ScopedValue<T>(p); }
template<class T> AXE_NODISCARD AXE_INLINE auto ScopedValue_make(T& p, const T& newValue) { return ScopedValue<T>(p, newValue); }

template<class ST_FUNC, class ED_FUNC>
class ScopedAction : public NonCopyable {
public:
	using StartFuncPtrType = typename decay_t<ST_FUNC>;
	using EndFuncPtrType   = typename decay_t<ED_FUNC>;

	AXE_NODISCARD explicit ScopedAction(ST_FUNC && stFunc, ED_FUNC && edFunc) noexcept
		: _edFunc(AXE_FORWARD(edFunc))
		, _valid(true)
	{
		stFunc();
	}
	
	AXE_NODISCARD ScopedAction(ScopedAction && r) noexcept 
		: _edFunc(AXE_MOVE(r._edFunc))
		, _valid(AXE_MOVE(r._valid))
	{
		r._valid = false;
	}

	~ScopedAction() { if (_valid) _edFunc(); }
	
	void detach() {
		_valid  = false;
		_edFunc = nullptr;
	}

private:
	EndFuncPtrType _edFunc = nullptr;
	bool _valid : 1;
}; // ScopedAction

template <class ST_FUNC, class ED_FUNC> AXE_NODISCARD AXE_INLINE auto ScopedAction_make(ST_FUNC&& st, ED_FUNC&& ed) {
	return ScopedAction(AXE_FORWARD(st), AXE_FORWARD(ed));
}

template<class DATA, class OWNER, void (OWNER::*FUNC)()>
class ScopedMemFuncProxy0 : public NonCopyable {
public:
	AXE_NODISCARD ScopedMemFuncProxy0(DATA && data, OWNER* owner)
		: _data(AXE_FORWARD(data)), _owner(owner) {}

	AXE_NODISCARD ScopedMemFuncProxy0(ScopedMemFuncProxy0 && r) noexcept {
		std::swap(_data,  r._data);
		std::swap(_owner, r._owner);
	}
	~ScopedMemFuncProxy0() { if (_owner) (_owner->*FUNC)(); }
	
	DATA& data()		{ return _data; }
	operator DATA&()	{ return _data; }
	DATA* operator->()	{ return &_data; }
	
private:
	DATA	_data;
	OWNER*	_owner = nullptr;
}; // ScopedMemFuncProxy0

template<class DATA, class OWNER, class PARAM0, void (OWNER::*FUNC)(PARAM0)>
class ScopedMemFuncProxy1 : public NonCopyable {
public:
	AXE_NODISCARD ScopedMemFuncProxy1(DATA && data, OWNER* owner, PARAM0 && param0)
		: _data(AXE_FORWARD(data)), _owner(owner), _param0(AXE_FORWARD(param0)) {}

	AXE_NODISCARD ScopedMemFuncProxy1(ScopedMemFuncProxy1 && r) noexcept {
		std::swap(_data,   r._data);
		std::swap(_owner,  r._owner);
		std::swap(_param0, r._param0);
	}
	~ScopedMemFuncProxy1() { if (_owner) (_owner->*FUNC)(std::move(_param0)); }
	
	DATA& data()		{ return _data; }
	operator DATA&()	{ return _data; }
	DATA* operator->()	{ return &_data; }
	
private:
	DATA	_data;
	OWNER*	_owner = nullptr;
	PARAM0	_param0;
}; // ScopedMemFuncProxy1

} // namespace axe