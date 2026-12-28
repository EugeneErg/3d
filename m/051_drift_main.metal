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
    device array<vec<float, 4>, 1>& global45 [[id(1)]];
    device array<atomic_int, 1>& global47 [[id(2)]];
    device array<vec<float, 4>, 1>& global48 [[id(3)]];
    device array<vec<float, 4>, 1>& global49 [[id(4)]];
    device array<vec<float, 4>, 1>& global50 [[id(5)]];
    device array<vec<float, 4>, 1>& global51 [[id(6)]];
    device array<vec<float, 4>, 1>& global52 [[id(7)]];
    unsigned __global45_ArrayLength [[id(8)]];
    unsigned __global47_ArrayLength [[id(9)]];
    unsigned __global48_ArrayLength [[id(10)]];
    unsigned __global49_ArrayLength [[id(11)]];
    unsigned __global50_ArrayLength [[id(12)]];
    unsigned __global51_ArrayLength [[id(13)]];
    unsigned __global52_ArrayLength [[id(14)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global38) == 1920);

static_assert(sizeof(__ArgumentBufferT_0_0::global45) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global47) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global48) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global49) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global50) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global51) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global52) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::__global45_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global47_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global48_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global49_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global50_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global51_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global52_ArrayLength) == 4);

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
template <typename T> T __wgslSqrt(T value) { return sqrt(select(value, T(0), value < T(0) || value > T(numeric_limits<T>::infinity()))); }unsigned function0(vec<unsigned, 3> parameter0, const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local0 = (__unpack(global38.field20) + 1u);
    return (parameter0.x + (local0.x * (parameter0.y + (local0.y * parameter0.z))));
}

bool function52(unsigned parameter100, device array<vec<float, 4>, 1>& global49, unsigned __global49_ArrayLength)
{
    return (global49[__wgslMin(parameter100, (__wgslDiv(__global49_ArrayLength, 16u) - 1u))].w == 2.);
}

vec<unsigned, 3> function1(const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local1 = (__unpack(global38.field20) + 1u);
    return vec<unsigned, 3>(1u, local1.x, (local1.x * local1.y));
}

vec<float, 3> function54(unsigned parameter102, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength)
{
    int local124 = atomic_load_explicit((&global47[__wgslMin(((parameter102 * 24u) + 0u), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed);
    if ((local124 <= 0)) {
        return vec<float, 3>(0., 0., 0.);
    }
    unsigned local125 = (unsigned(__wgslSubInt(local124, 1)) * 24u);
    return vec<float, 3>((float(atomic_load_explicit((&global47[__wgslMin((local125 + 2u), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed)) / 8192.), (float(atomic_load_explicit((&global47[__wgslMin((local125 + 1u), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed)) / 8192.), float(atomic_load_explicit((&global47[__wgslMin((local125 + 20u), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed)));
}

float function55(vec<unsigned, 3> parameter103, const constant __type1_Packed& global38, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength, device array<vec<float, 4>, 1>& global49, unsigned __global49_ArrayLength, device array<vec<float, 4>, 1>& global52, unsigned __global52_ArrayLength)
{
    if (((global38.field42 == 0.) || (global49[__wgslMin(function0(parameter103, global38), (__wgslDiv(__global49_ArrayLength, 16u) - 1u))].w != 0.))) {
        return 0.;
    }
    unsigned local126 = function0(parameter103, global38);
    if ((global52[__wgslMin((local126 + function1(global38).y), (__wgslDiv(__global52_ArrayLength, 16u) - 1u))].x != 1.)) {
        return 0.;
    }
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local127 = 0u; (local127 < 4u); local127++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        unsigned local128 = (__wgslDiv(local127, 2u) * 2u);
        bool local129 = ((local127 & 1u) == 1u);
        if (((!local129) && (parameter103[__wgslMin(local128, (3u - 1u))] == 0u))) {
            continue;
        }
        if ((global52[__wgslMin(select((local126 - function1(global38)[__wgslMin(local128, (3u - 1u))]), (local126 + function1(global38)[__wgslMin(local128, (3u - 1u))]), local129), (__wgslDiv(__global52_ArrayLength, 16u) - 1u))].x == 1.)) {
            vec<float, 3> local130 = function54(local126, global47, __global47_ArrayLength);
            return ((((0.30000001192092896 * ((local130.x / max(global38.field31, 0.00009999999747378752)) - local130.y)) / max(local130.z, 1.)) * global38.field24) / global38.field23);
        }
    }}}
    return 0.;
}

bool function53(unsigned parameter101, device array<vec<float, 4>, 1>& global49, unsigned __global49_ArrayLength)
{
    return (global49[__wgslMin(parameter101, (__wgslDiv(__global49_ArrayLength, 16u) - 1u))].w == 1.);
}

type2 function4(vec<float, 3> parameter3, unsigned parameter4, const constant __type1_Packed& global38)
{
    vec<float, 3> local2 = (parameter3 / global38.field24);
    vec<float, 3> local3 = vec<float, 3>(__unpack(global38.field20));
    vec<float, 3> local4 = clamp((local2 - 0.5), vec<float, 3>(0., 0., 0.), (local3 - 1.000100016593933));
    if ((parameter4 < 3u)) {
        local4[__wgslMin(parameter4, (3u - 1u))] = clamp(local2[__wgslMin(parameter4, (3u - 1u))], 0., (local3[__wgslMin(parameter4, (3u - 1u))] - 0.00009999999747378752));
    }
    vec<unsigned, 3> local5 = __wgslFtoi<vec<unsigned, 3>>(local4);
    return type2({
        local5,
        (local4 - vec<float, 3>(local5)),
    });
}

vec<unsigned, 3> function5(unsigned parameter5)
{
    return vec<unsigned, 3>((parameter5 & 1u), ((parameter5 >> 1u) & 1u), (parameter5 >> 2u));
}

float function6(vec<unsigned, 3> parameter6, vec<float, 3> parameter7)
{
    vec<float, 3> local6 = mix((1. - parameter7), parameter7, vec<float, 3>(parameter6));
    return ((local6.x * local6.y) * local6.z);
}

float function56(vec<float, 3> parameter104, unsigned parameter105, const constant __type1_Packed& global38, device array<vec<float, 4>, 1>& global45, unsigned __global45_ArrayLength)
{
    type2 local131 = function4(parameter104, parameter105, global38);
    float local132 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local133 = 0u; (local133 < 8u); local133++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<unsigned, 3> local134 = function5(local133);
        local132 = (local132 + (function6(local134, local131.field53) * global45[__wgslMin(function0((local131.field52 + local134), global38), (__wgslDiv(__global45_ArrayLength, 16u) - 1u))][__wgslMin(parameter105, (4u - 1u))]));
    }}}
    return local132;
}

float function12(vec<float, 3> parameter17, const constant __type1_Packed& global38)
{
    float local17 = (-__wgslDot(__unpack(global38.field22), parameter17));
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local18 = 0; (local18 < 4); local18 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<float, 3> local19 = (global38.field34[__wgslMin(unsigned(local18), (4u - 1u))].xyz - parameter17);
        local17 = (local17 - (global38.field34[__wgslMin(unsigned(local18), (4u - 1u))].w / __wgslSqrt((__wgslDot(local19, local19) + 0.0024999999441206455))));
    }}}
    return local17;
}

float function28(unsigned parameter46, const constant __type1_Packed& global38)
{
    return global38.field49[__wgslMin(__wgslDiv(parameter46, 4u), (2u - 1u))][__wgslMin(__wgslMod(parameter46, 4u), (4u - 1u))];
}

float function29(const constant __type1_Packed& global38)
{
    float local40 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local41 = 0u; (local41 < global38.field33); local41++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local40 = (local40 + (function28(local41, global38) * global38.field48[__wgslMin(unsigned(local41), (8u - 1u))].field1));
    }}}
    return ((101325. / (8.314000129699707 * global38.field39)) * local40);
}

[[kernel]]  void function57(vec<unsigned, 3> parameter106 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    unsigned __global51_ArrayLength = __ArgumentBuffer_0.__global51_ArrayLength;
    unsigned __global50_ArrayLength = __ArgumentBuffer_0.__global50_ArrayLength;
    device array<atomic_int, 1>& global47 = __ArgumentBuffer_0.global47;
    device array<vec<float, 4>, 1>& global51 = __ArgumentBuffer_0.global51;
    device array<vec<float, 4>, 1>& global50 = __ArgumentBuffer_0.global50;
    unsigned __global52_ArrayLength = __ArgumentBuffer_0.__global52_ArrayLength;
    device array<vec<float, 4>, 1>& global48 = __ArgumentBuffer_0.global48;
    unsigned __global47_ArrayLength = __ArgumentBuffer_0.__global47_ArrayLength;
    device array<vec<float, 4>, 1>& global52 = __ArgumentBuffer_0.global52;
    unsigned __global49_ArrayLength = __ArgumentBuffer_0.__global49_ArrayLength;
    const constant __type1_Packed& global38 = __ArgumentBuffer_0.global38;
    unsigned __global48_ArrayLength = __ArgumentBuffer_0.__global48_ArrayLength;
    unsigned __global45_ArrayLength = __ArgumentBuffer_0.__global45_ArrayLength;
    device array<vec<float, 4>, 1>& global45 = __ArgumentBuffer_0.global45;
    device array<vec<float, 4>, 1>& global49 = __ArgumentBuffer_0.global49;
    if (any((parameter106 > __unpack(global38.field20)))) {
        return;
    }
    unsigned local135 = function0(parameter106, global38);
    vec<float, 3> local136 = vec<float, 3>(0., 0., 0.);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local137 = 0u; (local137 < 3u); local137++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        if ((parameter106[__wgslMin(unsigned(local137), (3u - 1u))] == 0u)) {
            continue;
        }
        if ((((local137 == 1u) && function52(local135, global49, __global49_ArrayLength)) && (global49[__wgslMin((local135 - function1(global38).y), (__wgslDiv(__global49_ArrayLength, 16u) - 1u))].w == 0.))) {
            local136.y = function55((parameter106 - vec<unsigned, 3>(0u, 1u, 0u)), global38, global47, __global47_ArrayLength, global49, __global49_ArrayLength, global52, __global52_ArrayLength);
            continue;
        }
        if ((function52(local135, global49, __global49_ArrayLength) || function52((local135 - function1(global38)[__wgslMin(unsigned(local137), (3u - 1u))]), global49, __global49_ArrayLength))) {
            continue;
        }
        unsigned local138 = (local135 - function1(global38)[__wgslMin(unsigned(local137), (3u - 1u))]);
        if ((function53(local135, global49, __global49_ArrayLength) || function53(local138, global49, __global49_ArrayLength))) {
            local136[__wgslMin(unsigned(local137), (3u - 1u))] = global48[__wgslMin(local135, (__wgslDiv(__global48_ArrayLength, 16u) - 1u))][__wgslMin(unsigned(local137), (4u - 1u))];
            continue;
        }
        if (((global49[__wgslMin(local135, (__wgslDiv(__global49_ArrayLength, 16u) - 1u))].w == 3.) && (global49[__wgslMin(local138, (__wgslDiv(__global49_ArrayLength, 16u) - 1u))].w == 3.))) {
            continue;
        }
        vec<float, 3> local139 = ((vec<float, 3>(parameter106) + 0.5) * global38.field24);
        local139[__wgslMin(unsigned(local137), (3u - 1u))] = (local139[__wgslMin(unsigned(local137), (3u - 1u))] - (0.5 * global38.field24));
        vec<float, 3> local140 = vec<float, 3>(function56(local139, 0u, global38, global45, __global45_ArrayLength), function56(local139, 1u, global38, global45, __global45_ArrayLength), function56(local139, 2u, global38, global45, __global45_ArrayLength));
        vec<float, 3> local141 = (local139 - ((0.5 * global38.field23) * local140));
        vec<float, 3> local142 = (local139 - (global38.field23 * vec<float, 3>(function56(local141, 0u, global38, global45, __global45_ArrayLength), function56(local141, 1u, global38, global45, __global45_ArrayLength), function56(local141, 2u, global38, global45, __global45_ArrayLength))));
        float local143 = max(global51[__wgslMin(local135, (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].y, 0.00009999999747378752);
        float local144 = max(global51[__wgslMin(local138, (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].y, 0.00009999999747378752);
        float local145 = (0.5 * (local143 + local144));
        vec<float, 3> local146 = ((vec<float, 3>(parameter106) + 0.5) * global38.field24);
        vec<float, 3> local147 = local146;
        local147[__wgslMin(unsigned(local137), (3u - 1u))] = (local147[__wgslMin(unsigned(local137), (3u - 1u))] - global38.field24);
        local136[__wgslMin(unsigned(local137), (3u - 1u))] = (function56(local142, local137, global38, global45, __global45_ArrayLength) + ((((function12(local147, global38) - function12(local146, global38)) / global38.field24) * (1. - (function29(global38) / local145))) * global38.field23));
    }}}
    global50[__wgslMin(local135, (__wgslDiv(__global50_ArrayLength, 16u) - 1u))] = vec<float, 4>(local136, 0.);
}

