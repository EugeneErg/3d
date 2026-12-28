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
    device array<vec<float, 4>, 1>& global64 [[id(1)]];
    device array<atomic_int, 1>& global45 [[id(2)]];
    device array<type3, 1>& global65 [[id(3)]];
    unsigned __global64_ArrayLength [[id(4)]];
    unsigned __global45_ArrayLength [[id(5)]];
    unsigned __global65_ArrayLength [[id(6)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global38) == 1920);

static_assert(sizeof(__ArgumentBufferT_0_0::global64) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global45) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global65) == 48);

static_assert(sizeof(__ArgumentBufferT_0_0::__global64_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global45_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global65_ArrayLength) == 4);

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

template <typename T> T __wgslLog(T value) { if constexpr(__wgslMetalAppleGPUFamily < 9) { 
 volatile auto result = log(select(value, T(0), value < T(0) || value > T(numeric_limits<T>::infinity()))); return result; } else { 
 return log(select(value, T(0), value < T(0) || value > T(numeric_limits<T>::infinity()))); }
 }vec<unsigned, 3> function3(vec<float, 3> parameter2, const constant __type1_Packed& global38)
{
    return __wgslFtoi<vec<unsigned, 3>>(clamp((parameter2 / global38.field24), vec<float, 3>(0., 0., 0.), (vec<float, 3>(__unpack(global38.field20)) - 0.0010000000474974513)));
}

unsigned function0(vec<unsigned, 3> parameter0, const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local0 = (__unpack(global38.field20) + 1u);
    return (parameter0.x + (local0.x * (parameter0.y + (local0.y * parameter0.z))));
}

float function24(thread type3* parameter39, const constant __type1_Packed& global38)
{
    float local29 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local30 = 0u; (local30 < global38.field33); local30++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local29 = (local29 + (*parameter39).field54[__wgslMin(unsigned(local30), (8u - 1u))]);
    }}}
    return local29;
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

float function64(unsigned parameter129, unsigned parameter130, const constant __type1_Packed& global38, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength)
{
    return (float(atomic_load_explicit((&global45[__wgslMin((((parameter129 * 72u) + 9u) + parameter130), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), memory_order_relaxed)) * function55(parameter130, global38));
}

float function23(unsigned parameter37, float parameter38, const constant __type1_Packed& global38)
{
    type0 local28 = global38.field48[__wgslMin(parameter37, (8u - 1u))];
    return select((local28.field4 + (local28.field7 * (parameter38 - local28.field2))), (local28.field6 * (parameter38 - local28.field2)), (parameter38 < local28.field2));
}

float function30(thread type3* parameter47, const constant __type1_Packed& global38)
{
    unsigned local42 = 0u;
    unsigned local43 = 0u;
    float local44 = function24(parameter47, global38);
    if ((local44 <= 0.)) {
        return global38.field39;
    }
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local45 = 0u; (local45 < global38.field33); local45++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        if (((*parameter47).field54[__wgslMin(unsigned(local45), (8u - 1u))] > (local44 * 9.999999974752427e-7))) {
            local42++;
            local43 = local45;
        }
    }}}
    if ((local42 == 1u)) {
        type0 local46 = global38.field48[__wgslMin(unsigned(local43), (8u - 1u))];
        float local47 = ((*parameter47).field55 / local44);
        if ((local47 < 0.)) {
            return max((local46.field2 + (local47 / local46.field6)), 1.);
        }
        return (local46.field2 + (max((local47 - local46.field4), 0.) / local46.field7));
    }
    float local48 = 1.;
    float local49 = 6000.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local50 = 0; (local50 < 26); local50 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        float local51 = (0.5 * (local48 + local49));
        float local52 = 0.;
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local53 = 0u; (local53 < global38.field33); local53++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            local52 = (local52 + ((*parameter47).field54[__wgslMin(unsigned(local53), (8u - 1u))] * function23(local53, local51, global38)));
        }}}
        if ((local52 > (*parameter47).field55)) {
            local49 = local51;
        } else {
            local48 = local51;
        }
    }}}
    return local48;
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

float function33(thread type3* parameter52, float parameter53, const constant __type1_Packed& global38)
{
    float local61 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local62 = 0u; (local62 < global38.field33); local62++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        if (((*parameter52).field54[__wgslMin(unsigned(local62), (8u - 1u))] > 0.)) {
            local61 = (local61 + ((*parameter52).field54[__wgslMin(unsigned(local62), (8u - 1u))] * function26(local62, parameter53, function32(parameter52, local62, parameter53, global38), global38)));
        }
    }}}
    return local61;
}

float function37(thread type3* parameter59, float parameter60, const constant __type1_Packed& global38)
{
    return (ceil((((function33(parameter59, parameter60, global38) * global38.field25) / ((global38.field24 * global38.field24) * global38.field24)) * 4096.)) / 4096.);
}

unsigned function38(thread type3* parameter61, const constant __type1_Packed& global38)
{
    unsigned local68 = 0u;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local69 = 1u; (local69 < global38.field33); local69++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        if (((*parameter61).field54[__wgslMin(unsigned(local69), (8u - 1u))] > (*parameter61).field54[__wgslMin(unsigned(local68), (8u - 1u))])) {
            local68 = local69;
        }
    }}}
    return local68;
}

float function65(unsigned parameter131, unsigned parameter132, const constant __type1_Packed& global38, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength)
{
    float local129 = function61(parameter131, parameter132, global38, global45, __global45_ArrayLength);
    return select(0., clamp(((-function64(parameter131, parameter132, global38, global45, __global45_ArrayLength)) / max(local129, 1.0000000031710769e-30)), 0., 1.), (local129 > 0.));
}

bool function62(vec<float, 3> parameter123, unsigned parameter124)
{
    return ((parameter123[__wgslMin(__wgslMod(parameter124, 3u), (3u - 1u))] >= 0.5) == (parameter124 > 2u));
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

float function52(thread type3* parameter100, float parameter101, const constant __type1_Packed& global38)
{
    return (floor((((function24(parameter100, global38) * function46(parameter100, parameter101, global38).field61) / ((global38.field32 / global38.field25) * 1000.)) * 65536.)) / 65536.);
}

[[kernel]]  void function66(vec<unsigned, 3> parameter133 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    device array<atomic_int, 1>& global45 = __ArgumentBuffer_0.global45;
    unsigned __global64_ArrayLength = __ArgumentBuffer_0.__global64_ArrayLength;
    const constant __type1_Packed& global38 = __ArgumentBuffer_0.global38;
    device array<type3, 1>& global65 = __ArgumentBuffer_0.global65;
    unsigned __global45_ArrayLength = __ArgumentBuffer_0.__global45_ArrayLength;
    unsigned __global65_ArrayLength = __ArgumentBuffer_0.__global65_ArrayLength;
    device array<vec<float, 4>, 1>& global64 = __ArgumentBuffer_0.global64;
    unsigned local130 = parameter133.x;
    if (((local130 >= global38.field21) || (global64[__wgslMin(local130, (__wgslDiv(__global64_ArrayLength, 16u) - 1u))].y < -500.))) {
        return;
    }
    unsigned local131 = function0(function3(global64[__wgslMin(local130, (__wgslDiv(__global64_ArrayLength, 16u) - 1u))].xyz, global38), global38);
    if (((atomic_load_explicit((&global45[__wgslMin(((local131 * 72u) + 51u), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), memory_order_relaxed) & 2) == 0)) {
        return;
    }
    type3 local132 = global65[__wgslMin(local130, (__wgslDiv(__global65_ArrayLength, 48u) - 1u))];
    float local133 = function24((&local132), global38);
    if ((local133 <= 0.)) {
        return;
    }
    float local134 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local135 = 0u; (local135 < global38.field33); local135++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local134 = (local134 + function61(local131, local135, global38, global45, __global45_ArrayLength));
    }}}
    float local136 = (local133 / max(local134, local133));
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local137 = 0u; (local137 < global38.field33); local137++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        float local138 = function64(local131, local137, global38, global45, __global45_ArrayLength);
        float local139 = function61(local131, local137, global38, global45, __global45_ArrayLength);
        if ((local138 != 0.)) {
            local132.field54[__wgslMin(unsigned(local137), (8u - 1u))] = max((local132.field54[__wgslMin(unsigned(local137), (8u - 1u))] + (local138 * select(local136, (local132.field54[__wgslMin(unsigned(local137), (8u - 1u))] / max(local139, 1.0000000031710769e-30)), (local139 > 0.)))), 0.);
        }
    }}}
    if ((global38.field38 == 0.)) {
        local132.field55 = (local132.field55 + (function64(local131, 8u, global38, global45, __global45_ArrayLength) * local136));
    } else {
        type3 local140 = global65[__wgslMin(local130, (__wgslDiv(__global65_ArrayLength, 48u) - 1u))];
        float local141 = function30((&local140), global38);
        vec<float, 3> local142 = fract((global64[__wgslMin(local130, (__wgslDiv(__global64_ArrayLength, 16u) - 1u))].xyz / global38.field24));
        float local143 = function37((&local140), local141, global38);
        float local144 = max((float(atomic_load_explicit((&global45[__wgslMin(((local131 * 72u) + 60u), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), memory_order_relaxed)) / 4096.), 0.0010000000474974513);
        local132.field55 = (local132.field55 * (1. - function65(local131, function38((&local140), global38), global38, global45, __global45_ArrayLength)));
        float local145 = function64(local131, 8u, global38, global45, __global45_ArrayLength);
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local146 = 0u; (local146 < global38.field33); local146++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            local145 = (local145 + (((function65(local131, local146, global38, global45, __global45_ArrayLength) * float(atomic_load_explicit((&global45[__wgslMin((((local131 * 72u) + 61u) + local146), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), memory_order_relaxed))) * global38.field43) * 32.));
        }}}
        local132.field55 = (local132.field55 + ((local145 * local143) / local144));
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local147 = 0u; (local147 < 6u); local147++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            float local148 = (float(atomic_load_explicit((&global45[__wgslMin((((local131 * 72u) + 45u) + local147), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), memory_order_relaxed)) * global38.field43);
            if ((local148 == 0.)) {
                continue;
            }
            float local149 = (float(atomic_load_explicit((&global45[__wgslMin((((local131 * 72u) + 52u) + local147), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), memory_order_relaxed)) / 4096.);
            if ((local149 < 0.009999999776482582)) {
                local132.field55 = (local132.field55 + ((local148 * local143) / local144));
            } else if (function62(local142, local147)) {
                local132.field55 = (local132.field55 + ((local148 * local143) / local149));
            }
        }}}
        float local150 = (float(atomic_load_explicit((&global45[__wgslMin(((local131 * 72u) + 59u), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), memory_order_relaxed)) / 65536.);
        float local151 = (float(atomic_load_explicit((&global45[__wgslMin(((local131 * 72u) + 69u), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), memory_order_relaxed)) / 65536.);
        if (((local150 > 0.) && (local151 > 0.))) {
            float local152 = ((float(atomic_load_explicit((&global45[__wgslMin(((local131 * 72u) + 58u), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), memory_order_relaxed)) / 1024.) / local151);
            float local153 = ((global38.field32 / global38.field25) * 1000.);
            local132.field55 = (local132.field55 + (((function52((&local140), local141, global38) * local153) * min(((((((3. * global38.field24) * local144) * local144) / local150) * global38.field46) / (local151 * local153)), 0.25)) * (local152 - local141)));
        }
    }
    local132.field58 = function37((&local132), function30((&local132), global38), global38);
    global65[__wgslMin(local130, (__wgslDiv(__global65_ArrayLength, 48u) - 1u))] = local132;
}

