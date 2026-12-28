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
    device array<vec<float, 4>, 1>& global64 [[id(2)]];
    device array<vec<float, 4>, 1>& global65 [[id(3)]];
    device array<vec<float, 4>, 1>& global66 [[id(4)]];
    unsigned __global45_ArrayLength [[id(5)]];
    unsigned __global64_ArrayLength [[id(6)]];
    unsigned __global65_ArrayLength [[id(7)]];
    unsigned __global66_ArrayLength [[id(8)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global38) == 1920);

static_assert(sizeof(__ArgumentBufferT_0_0::global45) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global64) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global65) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global66) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::__global45_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global64_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global65_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global66_ArrayLength) == 4);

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
template <typename T> T __wgslLog(T value) { if constexpr(__wgslMetalAppleGPUFamily < 9) { 
 volatile auto result = log(select(value, T(0), value < T(0) || value > T(numeric_limits<T>::infinity()))); return result; } else { 
 return log(select(value, T(0), value < T(0) || value > T(numeric_limits<T>::infinity()))); }
 }template<typename T, typename U>
 [[clang::always_inline]] static auto __wgslAddInt(T lhs, U rhs)
 {
 using V = decltype(lhs + rhs); return as_type<V>(make_unsigned_t<V>(lhs) + make_unsigned_t<V>(rhs)); }
template <typename T> T __wgslSqrt(T value) { return sqrt(select(value, T(0), value < T(0) || value > T(numeric_limits<T>::infinity()))); }unsigned function0(vec<unsigned, 3> parameter0, const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local0 = (__unpack(global38.field20) + 1u);
    return (parameter0.x + (local0.x * (parameter0.y + (local0.y * parameter0.z))));
}

vec<unsigned, 3> function1(const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local1 = (__unpack(global38.field20) + 1u);
    return vec<unsigned, 3>(1u, local1.x, (local1.x * local1.y));
}

vec<float, 3> function64(vec<int, 3> parameter129, const constant __type1_Packed& global38, device array<vec<float, 4>, 1>& global65, unsigned __global65_ArrayLength)
{
    vec<unsigned, 3> local129 = vec<unsigned, 3>(clamp(parameter129, vec<int, 3>(0, 0, 0), __wgslSubInt(vec<int, 3>(__unpack(global38.field20)), 1)));
    unsigned local130 = function0(local129, global38);
    vec<unsigned, 3> local131 = function1(global38);
    return (0.5 * (global65[__wgslMin(local130, (__wgslDiv(__global65_ArrayLength, 16u) - 1u))].xyz + vec<float, 3>(global65[__wgslMin((local130 + local131.x), (__wgslDiv(__global65_ArrayLength, 16u) - 1u))].x, global65[__wgslMin((local130 + local131.y), (__wgslDiv(__global65_ArrayLength, 16u) - 1u))].y, global65[__wgslMin((local130 + local131.z), (__wgslDiv(__global65_ArrayLength, 16u) - 1u))].z)));
}

bool function65(vec<int, 3> parameter130, const constant __type1_Packed& global38, device array<vec<float, 4>, 1>& global65, unsigned __global65_ArrayLength)
{
    return ((all((parameter130 >= vec<int, 3>(0, 0, 0))) && all((parameter130 < vec<int, 3>(__unpack(global38.field20))))) && (global65[__wgslMin(function0(vec<unsigned, 3>(parameter130), global38), (__wgslDiv(__global65_ArrayLength, 16u) - 1u))].w == 1.));
}

float function53(const constant __type1_Packed& global38)
{
    return (global38.field32 / 134217728.);
}

float function55(unsigned parameter102, const constant __type1_Packed& global38)
{
    return select(function53(global38), global38.field43, (parameter102 == 8u));
}

float function61(unsigned parameter121, unsigned parameter122, const constant __type1_Packed& global38, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength)
{
    return ((float(atomic_load_explicit((&global45[__wgslMin((((parameter121 * 72u) + 0u) + parameter122), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), memory_order_relaxed)) * function55(parameter122, global38)) * 32.);
}

float function24(thread type3* parameter39, const constant __type1_Packed& global38)
{
    float local29 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local30 = 0u; (local30 < global38.field33); local30++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local29 = (local29 + (*parameter39).field54[__wgslMin(unsigned(local30), (8u - 1u))]);
    }}}
    return local29;
}

float function23(unsigned parameter37, float parameter38, const constant __type1_Packed& global38)
{
    type0 local28 = global38.field48[__wgslMin(parameter37, (8u - 1u))];
    return select((local28.field4 + (local28.field7 * (parameter38 - local28.field2))), (local28.field6 * (parameter38 - local28.field2)), (parameter38 < local28.field2));
}

float function32(thread type3* parameter49, unsigned parameter50, float parameter51, const constant __type1_Packed& global38)
{
    type0 local57 = global38.field48[__wgslMin(parameter50, (8u - 1u))];
    float local58 = (*parameter49).field54[__wgslMin(parameter50, (8u - 1u))];
    if ((local58 <= 0.)) {
        return 0.;
    }
    if ((parameter51 < (local57.field2 - 0.009999999776482582))) {
        return 1.;
    }
    if ((parameter51 > (local57.field2 + 0.009999999776482582))) {
        return 0.;
    }
    float local59 = (*parameter49).field55;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local60 = 0u; (local60 < global38.field33); local60++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        if ((local60 != parameter50)) {
            local59 = (local59 - ((*parameter49).field54[__wgslMin(unsigned(local60), (8u - 1u))] * function23(local60, parameter51, global38)));
        }
    }}}
    return clamp((1. - (local59 / (local58 * local57.field4))), 0., 1.);
}

float function26(unsigned parameter41, float parameter42, float parameter43, const constant __type1_Packed& global38)
{
    type0 local33 = global38.field48[__wgslMin(parameter41, (8u - 1u))];
    return mix(((1. + (local33.field12 * max((parameter42 - local33.field2), 0.))) / local33.field0), (1. / local33.field17), parameter43);
}

float function45(unsigned parameter82, float parameter83, const constant __type1_Packed& global38)
{
    type0 local88 = global38.field48[__wgslMin(parameter82, (8u - 1u))];
    return (local88.field13 * exp(clamp(((local88.field14 / 8.314000129699707) * ((1. / parameter83) - (1. / local88.field3))), -20., 20.)));
}

type4 function46(thread type3* parameter84, float parameter85, const constant __type1_Packed& global38)
{
    float local89 = max(function24(parameter84, global38), 1.0000000031710769e-30);
    type4 local90 = type4 { .field59 = 0., .field60 = 0., .field61 = 0., .field62 = 0., .field63 = 0., .field64 = 0.,  };
    float local91 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local92 = 0u; (local92 < global38.field33); local92++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        float local93 = (max((*parameter84).field54[__wgslMin(unsigned(local92), (8u - 1u))], 0.) / local89);
        if ((local93 <= 0.)) {
            continue;
        }
        type0 local94 = global38.field48[__wgslMin(unsigned(local92), (8u - 1u))];
        float local95 = function32(parameter84, local92, parameter85, global38);
        local90.field64 = (local90.field64 + (local93 * local95));
        local91 = (local91 + (local93 * function26(local92, parameter85, local95, global38)));
        local90.field60 = (local90.field60 + (local93 * mix(local94.field10, local94.field9, local95)));
        local90.field61 = (local90.field61 + (local93 * mix(local94.field7, local94.field6, local95)));
        local90.field62 = (local90.field62 + ((local93 * (1. - local95)) * local94.field12));
        local90.field63 = (local90.field63 + (local93 * __wgslLog(function45(local92, max(parameter85, local94.field2), global38))));
    }}}
    local90.field59 = (1. / max(local91, 1.0000000031710769e-30));
    local90.field63 = (exp(local90.field63) * pow(max((1. - (local90.field64 / 0.6000000238418579)), 0.0010000000474974513), -1.5));
    return local90;
}

float function14(float parameter19, const constant __type1_Packed& global38)
{
    float local21 = (0.17000000178813934 * global38.field24);
    return ((local21 * local21) * parameter19);
}

[[kernel]]  void function66(vec<unsigned, 3> parameter131 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    device array<vec<float, 4>, 1>& global66 = __ArgumentBuffer_0.global66;
    device array<vec<float, 4>, 1>& global64 = __ArgumentBuffer_0.global64;
    unsigned __global45_ArrayLength = __ArgumentBuffer_0.__global45_ArrayLength;
    const constant __type1_Packed& global38 = __ArgumentBuffer_0.global38;
    unsigned __global64_ArrayLength = __ArgumentBuffer_0.__global64_ArrayLength;
    unsigned __global66_ArrayLength = __ArgumentBuffer_0.__global66_ArrayLength;
    device array<atomic_int, 1>& global45 = __ArgumentBuffer_0.global45;
    unsigned __global65_ArrayLength = __ArgumentBuffer_0.__global65_ArrayLength;
    device array<vec<float, 4>, 1>& global65 = __ArgumentBuffer_0.global65;
    if (any((parameter131 >= __unpack(global38.field20)))) {
        return;
    }
    unsigned local132 = function0(parameter131, global38);
    global66[__wgslMin(local132, (__wgslDiv(__global66_ArrayLength, 16u) - 1u))].w = 0.;
    if (((global65[__wgslMin(local132, (__wgslDiv(__global65_ArrayLength, 16u) - 1u))].w != 1.) || (global64[__wgslMin(local132, (__wgslDiv(__global64_ArrayLength, 16u) - 1u))].z == 0.))) {
        return;
    }
    vec<int, 3> local133 = vec<int, 3>(parameter131);
    vec<float, 3> local134 = function64(local133, global38, global65, __global65_ArrayLength);
    matrix<float, 3, 3> local135 { };
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local136 = 0u; (local136 < 3u); local136++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<int, 3> local137 = vec<int, 3>(0, 0, 0);
        local137[__wgslMin(unsigned(local136), (3u - 1u))] = 1;
        bool local138 = function65(__wgslAddInt(local133, local137), global38, global65, __global65_ArrayLength);
        bool local139 = function65(__wgslSubInt(local133, local137), global38, global65, __global65_ArrayLength);
        local135[__wgslMin(unsigned(local136), (3u - 1u))] = ((select(local134, function64(__wgslAddInt(local133, local137), global38, global65, __global65_ArrayLength), local138) - select(local134, function64(__wgslSubInt(local133, local137), global38, global65, __global65_ArrayLength), local139)) / (global38.field24 * max((float(local138) + float(local139)), 1.)));
    }}}
    matrix<float, 3, 3> local140 = (0.5 * (local135 + transpose(local135)));
    type3 local141 { };
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local142 = 0u; (local142 < global38.field33); local142++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local141.field54[__wgslMin(unsigned(local142), (8u - 1u))] = function61(local132, local142, global38, global45, __global45_ArrayLength);
    }}}
    local141.field55 = function61(local132, 8u, global38, global45, __global45_ArrayLength);
    type4 local143 = function46((&local141), global64[__wgslMin(local132, (__wgslDiv(__global64_ArrayLength, 16u) - 1u))].x, global38);
    global66[__wgslMin(local132, (__wgslDiv(__global66_ArrayLength, 16u) - 1u))].w = ((local143.field63 / global38.field30) + (global64[__wgslMin(local132, (__wgslDiv(__global64_ArrayLength, 16u) - 1u))].z * function14(__wgslSqrt((2. * ((__wgslDot(local140[__wgslMin(unsigned(0), (3u - 1u))], local140[__wgslMin(unsigned(0), (3u - 1u))]) + __wgslDot(local140[__wgslMin(unsigned(1), (3u - 1u))], local140[__wgslMin(unsigned(1), (3u - 1u))])) + __wgslDot(local140[__wgslMin(unsigned(2), (3u - 1u))], local140[__wgslMin(unsigned(2), (3u - 1u))])))), global38)));
}

