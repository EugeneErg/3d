#include <metal_stdlib>
#include <metal_types>

using namespace metal;

template<typename T>
struct __UnpackedTypeImpl;

template<typename T>
struct __PackedTypeImpl;

template<typename T>
using __UnpackedType = typename __UnpackedTypeImpl<T>::Type;

template<typename T>
using __PackedType = typename __PackedTypeImpl<T>::Type;

template<typename T>
struct PackedVec3 {
    union { T x; T r; };
    union { T y; T g; };
    union { T z; T b; };
    uint8_t __padding[sizeof(T)];
    
    PackedVec3() { }
    
    PackedVec3(packed_vec<T, 3> v) : x(v.x), y(v.y), z(v.z) { }
    
    operator vec<T, 3>() const thread { return vec<T, 3>(x, y, z); }
    operator vec<T, 3>() const device { return vec<T, 3>(x, y, z); }
    operator vec<T, 3>() const constant { return vec<T, 3>(x, y, z); }
    operator vec<T, 3>() const threadgroup { return vec<T, 3>(x, y, z); }
    operator packed_vec<T, 3>() const thread { return packed_vec<T, 3>(x, y, z); }
    operator packed_vec<T, 3>() const device { return packed_vec<T, 3>(x, y, z); }
    operator packed_vec<T, 3>() const constant { return packed_vec<T, 3>(x, y, z); }
    operator packed_vec<T, 3>() const threadgroup { return packed_vec<T, 3>(x, y, z); }
    
    T operator[](int i) const { return i ? i == 2 ? z : y : x; }
    T operator[](int i) const device { return i ? i == 2 ? z : y : x; }
    device T& operator[](int i) device { return i ? i == 2 ? z : y : x; }
    constant T& operator[](int i) constant { return i ? i == 2 ? z : y : x; }
    thread T& operator[](int i) thread { return i ? i == 2 ? z : y : x; }
    threadgroup T& operator[](int i) threadgroup { return i ? i == 2 ? z : y : x; }
};

template<typename T, int C>
struct PackedMatrix {
    PackedVec3<T> columns[C];
};

template<typename T>
static __attribute__((always_inline)) vec<T, 3> __unpack(packed_vec<T, 3> packed) { return packed; }

template<typename T>
static vec<T, 3> __unpack(PackedVec3<T> packed) { return packed; }

template<typename T, int C>
static __attribute__((always_inline)) matrix<T, C, 3> __unpack(PackedMatrix<T, C> packed)
{
    matrix<T, C, 3> unpacked;
    for (int i = 0; i < C; i++)
        unpacked[i] = vec<T, 3>(packed.columns[i]);
    return unpacked;
}

template<typename T, typename U, typename V = conditional_t<is_scalar_v<U>, T, U>>
static V __wgslDiv(T lhs, U rhs)
{
    auto predicate = V(rhs) == V(0);
    if constexpr (is_signed_v<U>)
        predicate = predicate || (V(lhs) == V(numeric_limits<T>::lowest()) && V(rhs) == V(-1));
    return lhs / select(V(rhs), V(1), predicate);
}

template<typename T, typename U, typename V = conditional_t<is_scalar_v<U>, T, U>>
static V __wgslMod(T lhs, U rhs)
{
    auto predicate = V(rhs) == V(0);
    if constexpr (is_signed_v<U>)
        predicate = predicate || (V(lhs) == V(numeric_limits<T>::lowest()) && V(rhs) == V(-1));
    return select(lhs % V(rhs), V(0), predicate);
}

template<typename T, unsigned N>
static T __wgslDot(vec<T, N> lhs, vec<T, N> rhs)
{
    if constexpr (is_floating_point_v<T>)
        return dot(lhs, rhs);
    if constexpr (is_integral_v<T>) {
        using U = make_unsigned_t<T>;
        vec<U, N> l = vec<U, N>(lhs);
        vec<U, N> r = vec<U, N>(rhs);
        U result = l[0] * r[0] + l[1] * r[1];
        if constexpr (N > 2) result += l[2] * r[2];
        if constexpr (N > 3) result += l[3] * r[3];
        return as_type<T>(result);
    }
    auto result = lhs[0] * rhs[0] + lhs[1] * rhs[1];
    if constexpr (N > 2) result += lhs[2] * rhs[2];
    if constexpr (N > 3) result += lhs[3] * rhs[3];
    return result;
}
static uint __attribute__((always_inline)) __wgslMin(uint a, uint b)
{
return min(a, b);
}

template <typename T, typename S>
static T __wgslFtoi(S value)
{
    if constexpr (is_same_v<make_scalar_t<S>, half>)
    return T(select(clamp(value, max(S(numeric_limits<T>::min()), numeric_limits<S>::lowest()), numeric_limits<S>::max()), S(0), isnan(value)));
    else
    return T(select(clamp(value, S(numeric_limits<T>::min()), S(numeric_limits<T>::max() - ((128 << (!is_signed_v<T>)) - 1))), S(0), isnan(value)));
}

struct type0 {
    float field0;
    float field1;
    float field2;
    float field3;
    float field4;
    float field5;
    float field6;
    float field7;
    float field8;
    float field9;
    float field10;
    float field11;
    float field12;
    float field13;
    float field14;
    float field15;
    float field16;
    float field17;
    float field18;
    float field19;
};

struct type1 {
    vec<unsigned, 3> field20;
    unsigned field21;
    vec<float, 3> field22;
    float field23;
    float field24;
    float field25;
    float field26;
    float field27;
    vec<float, 4> field28;
    vec<float, 4> field29;
    float field30;
    float field31;
    float field32;
    unsigned field33;
    array<vec<float, 4>, 4> field34;
    float field35;
    float field36;
    float field37;
    float field38;
    float field39;
    float field40;
    float field41;
    float field42;
    float field43;
    float field44;
    float field45;
    float field46;
    vec<float, 4> field47;
    array<type0, 8> field48;
    array<vec<float, 4>, 2> field49;
    vec<float, 4> field50;
    array<vec<float, 4>, 63> field51;
};

struct type2 {
    vec<unsigned, 3> field52;
    vec<float, 3> field53;
};

struct type3 {
    array<float, 8> field54;
    float field55;
    float field56;
    float field57;
    float field58;
};

struct type4 {
    float field59;
    float field60;
    float field61;
    float field62;
    float field63;
    float field64;
};

struct type5 {
    float field65;
    float field66;
    float field67;
    array<float, 8> field68;
};

struct __type1_Packed {
    packed_uint3 field20;
    unsigned field21;
    packed_float3 field22;
    float field23;
    float field24;
    float field25;
    float field26;
    float field27;
    vec<float, 4> field28;
    vec<float, 4> field29;
    float field30;
    float field31;
    float field32;
    unsigned field33;
    array<vec<float, 4>, 4> field34;
    float field35;
    float field36;
    float field37;
    float field38;
    float field39;
    float field40;
    float field41;
    float field42;
    float field43;
    float field44;
    float field45;
    float field46;
    vec<float, 4> field47;
    array<type0, 8> field48;
    array<vec<float, 4>, 2> field49;
    vec<float, 4> field50;
    array<vec<float, 4>, 63> field51;
};

template<> struct __PackedTypeImpl<type1> { using Type = __type1_Packed; };
template<> struct __UnpackedTypeImpl<__type1_Packed> { using Type = type1; };

struct __ArgumentBufferT_0_0 {
    const constant __type1_Packed& global38 [[id(0)]];
    device array<atomic_int, 1>& global45 [[id(1)]];
    unsigned __global45_ArrayLength [[id(2)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global38) == 1920);

static_assert(sizeof(__ArgumentBufferT_0_0::global45) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global45_ArrayLength) == 4);

static __attribute__((always_inline)) __type1_Packed __pack(type1 unpacked)
{
    __type1_Packed packed;
    packed.field20 = unpacked.field20;
    packed.field21 = unpacked.field21;
    packed.field22 = unpacked.field22;
    packed.field23 = unpacked.field23;
    packed.field24 = unpacked.field24;
    packed.field25 = unpacked.field25;
    packed.field26 = unpacked.field26;
    packed.field27 = unpacked.field27;
    packed.field28 = unpacked.field28;
    packed.field29 = unpacked.field29;
    packed.field30 = unpacked.field30;
    packed.field31 = unpacked.field31;
    packed.field32 = unpacked.field32;
    packed.field33 = unpacked.field33;
    packed.field34 = unpacked.field34;
    packed.field35 = unpacked.field35;
    packed.field36 = unpacked.field36;
    packed.field37 = unpacked.field37;
    packed.field38 = unpacked.field38;
    packed.field39 = unpacked.field39;
    packed.field40 = unpacked.field40;
    packed.field41 = unpacked.field41;
    packed.field42 = unpacked.field42;
    packed.field43 = unpacked.field43;
    packed.field44 = unpacked.field44;
    packed.field45 = unpacked.field45;
    packed.field46 = unpacked.field46;
    packed.field47 = unpacked.field47;
    packed.field48 = unpacked.field48;
    packed.field49 = unpacked.field49;
    packed.field50 = unpacked.field50;
    packed.field51 = unpacked.field51;
    return packed;
}

static type1 __unpack(__type1_Packed packed)
{
    type1 unpacked;
    unpacked.field20 = packed.field20;
    unpacked.field21 = packed.field21;
    unpacked.field22 = packed.field22;
    unpacked.field23 = packed.field23;
    unpacked.field24 = packed.field24;
    unpacked.field25 = packed.field25;
    unpacked.field26 = packed.field26;
    unpacked.field27 = packed.field27;
    unpacked.field28 = packed.field28;
    unpacked.field29 = packed.field29;
    unpacked.field30 = packed.field30;
    unpacked.field31 = packed.field31;
    unpacked.field32 = packed.field32;
    unpacked.field33 = packed.field33;
    unpacked.field34 = packed.field34;
    unpacked.field35 = packed.field35;
    unpacked.field36 = packed.field36;
    unpacked.field37 = packed.field37;
    unpacked.field38 = packed.field38;
    unpacked.field39 = packed.field39;
    unpacked.field40 = packed.field40;
    unpacked.field41 = packed.field41;
    unpacked.field42 = packed.field42;
    unpacked.field43 = packed.field43;
    unpacked.field44 = packed.field44;
    unpacked.field45 = packed.field45;
    unpacked.field46 = packed.field46;
    unpacked.field47 = packed.field47;
    unpacked.field48 = packed.field48;
    unpacked.field49 = packed.field49;
    unpacked.field50 = packed.field50;
    unpacked.field51 = packed.field51;
    return unpacked;
}

template<typename T, typename U>
 [[clang::always_inline]] static auto __wgslSubInt(T lhs, U rhs)
 {
 using V = decltype(lhs - rhs); return as_type<V>(make_unsigned_t<V>(lhs) - make_unsigned_t<V>(rhs)); }
template<typename T, typename U>
 [[clang::always_inline]] static auto __wgslAddInt(T lhs, U rhs)
 {
 using V = decltype(lhs + rhs); return as_type<V>(make_unsigned_t<V>(lhs) + make_unsigned_t<V>(rhs)); }
unsigned function53(unsigned parameter102, unsigned parameter103, const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local124 = (__unpack(global38.field20) + 1u);
    return (((((local124.x * local124.y) * local124.z) * 20u) + (parameter102 * 128u)) + parameter103);
}

float function54(unsigned parameter104, unsigned parameter105, const constant __type1_Packed& global38, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength)
{
    return as_type<float>(atomic_load_explicit((&global45[__wgslMin(function53(parameter104, parameter105, global38), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), memory_order_relaxed));
}

float function59(int parameter115, const constant __type1_Packed& global38, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength)
{
    if (((global38.field38 == 0.) || (parameter115 <= 0))) {
        return 0.;
    }
    unsigned local128 = unsigned(__wgslSubInt(parameter115, 1));
    float local129 = function54(local128, 14u, global38, global45, __global45_ArrayLength);
    return select(local129, 1000000., ((local129 > 0.) && (atomic_load_explicit((&global45[__wgslMin(function53(local128, 1u, global38), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), memory_order_relaxed) != 0)));
}

float function65(unsigned parameter124, unsigned parameter125, const constant __type1_Packed& global38, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength)
{
    return (float(atomic_exchange_explicit((&global45[__wgslMin(function53(parameter124, parameter125, global38), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), 0, memory_order_relaxed)) / 131072.);
}

void function56(unsigned parameter108, unsigned parameter109, float parameter110, const constant __type1_Packed& global38, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength)
{
    atomic_store_explicit((&global45[__wgslMin(function53(parameter108, parameter109, global38), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), as_type<int>(parameter110), memory_order_relaxed);
}

void function57(unsigned parameter111, unsigned parameter112, vec<float, 3> parameter113, const constant __type1_Packed& global38, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength)
{
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local125 = 0u; (local125 < 3u); local125++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        function56(parameter111, (parameter112 + local125), parameter113[__wgslMin(unsigned(local125), (3u - 1u))], global38, global45, __global45_ArrayLength);
    }}}
}

vec<float, 3> function55(unsigned parameter106, unsigned parameter107, const constant __type1_Packed& global38, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength)
{
    return vec<float, 3>(function54(parameter106, parameter107, global38, global45, __global45_ArrayLength), function54(parameter106, (parameter107 + 1u), global38, global45, __global45_ArrayLength), function54(parameter106, (parameter107 + 2u), global38, global45, __global45_ArrayLength));
}

vec<float, 3> function64(unsigned parameter122, vec<float, 3> parameter123, const constant __type1_Packed& global38, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength)
{
    vec<float, 3> local133 = function55(parameter122, 16u, global38, global45, __global45_ArrayLength);
    vec<float, 3> local134 = function55(parameter122, 19u, global38, global45, __global45_ArrayLength);
    return vec<float, 3>((((local133.x * parameter123.x) + (local134.x * parameter123.y)) + (local134.z * parameter123.z)), (((local134.x * parameter123.x) + (local133.y * parameter123.y)) + (local134.y * parameter123.z)), (((local134.z * parameter123.x) + (local134.y * parameter123.y)) + (local133.z * parameter123.z)));
}

[[kernel]]  void function66(vec<unsigned, 3> parameter126 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    unsigned __global45_ArrayLength = __ArgumentBuffer_0.__global45_ArrayLength;
    device array<atomic_int, 1>& global45 = __ArgumentBuffer_0.global45;
    const constant __type1_Packed& global38 = __ArgumentBuffer_0.global38;
    unsigned local135 = parameter126.x;
    if ((local135 >= 4096u)) {
        return;
    }
    float local136 = function59(__wgslAddInt(int(local135), 1), global38, global45, __global45_ArrayLength);
    if ((local136 == 0.)) {
        return;
    }
    vec<float, 3> local137 = vec<float, 3>(function65(local135, 28u, global38, global45, __global45_ArrayLength), function65(local135, 29u, global38, global45, __global45_ArrayLength), function65(local135, 30u, global38, global45, __global45_ArrayLength));
    vec<float, 3> local138 = vec<float, 3>(function65(local135, 31u, global38, global45, __global45_ArrayLength), function65(local135, 32u, global38, global45, __global45_ArrayLength), function65(local135, 33u, global38, global45, __global45_ArrayLength));
    if ((local136 == 1000000.)) {
        return;
    }
    function57(local135, 22u, (local137 / function54(local135, 15u, global38, global45, __global45_ArrayLength)), global38, global45, __global45_ArrayLength);
    function57(local135, 25u, function64(local135, local138, global38, global45, __global45_ArrayLength), global38, global45, __global45_ArrayLength);
}

