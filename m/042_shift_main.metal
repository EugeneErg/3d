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

struct type6 {
    vec<float, 3> field69;
    vec<unsigned, 3> field70;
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
    device array<vec<float, 4>, 1>& global51 [[id(2)]];
    device array<vec<float, 4>, 1>& global50 [[id(3)]];
    device array<vec<float, 4>, 1>& global52 [[id(4)]];
    device array<type3, 1>& global53 [[id(5)]];
    device array<vec<float, 4>, 1>& global46 [[id(6)]];
    unsigned __global45_ArrayLength [[id(7)]];
    unsigned __global51_ArrayLength [[id(8)]];
    unsigned __global50_ArrayLength [[id(9)]];
    unsigned __global52_ArrayLength [[id(10)]];
    unsigned __global53_ArrayLength [[id(11)]];
    unsigned __global46_ArrayLength [[id(12)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global38) == 1920);

static_assert(sizeof(__ArgumentBufferT_0_0::global45) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global51) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global50) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global52) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global53) == 48);

static_assert(sizeof(__ArgumentBufferT_0_0::global46) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::__global45_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global51_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global50_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global52_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global53_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global46_ArrayLength) == 4);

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

float function34(thread type3* parameter54, float parameter55, const constant __type1_Packed& global38)
{
    float local63 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local64 = 0u; (local64 < global38.field33); local64++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local63 = (local63 + ((*parameter54).field54[__wgslMin(unsigned(local64), (8u - 1u))] * function32(parameter54, local64, parameter55, global38)));
    }}}
    return (local63 / max(function24(parameter54, global38), 1.0000000031710769e-30));
}

bool function35(thread type3* parameter56, const constant __type1_Packed& global38)
{
    return ((function24(parameter56, global38) > 0.) && (function34(parameter56, function30(parameter56, global38), global38) > 0.6000000238418579));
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

unsigned function0(vec<unsigned, 3> parameter0, const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local0 = (__unpack(global38.field20) + 1u);
    return (parameter0.x + (local0.x * (parameter0.y + (local0.y * parameter0.z))));
}

float function55(vec<float, 3> parameter104, const constant __type1_Packed& global38, device array<vec<float, 4>, 1>& global46, unsigned __global46_ArrayLength, device array<vec<float, 4>, 1>& global50, unsigned __global50_ArrayLength)
{
    type2 local137 = function4(parameter104, 3u, global38);
    float local138 = 0.;
    float local139 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local140 = 0u; (local140 < 8u); local140++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<unsigned, 3> local141 = function5(local140);
        unsigned local142 = function0((local137.field52 + local141), global38);
        float local143 = function6(local141, local137.field53);
        if ((global46[__wgslMin(local142, (__wgslDiv(__global46_ArrayLength, 16u) - 1u))].x != 1.)) {
            local138 = (local138 + (local143 * global50[__wgslMin(local142, (__wgslDiv(__global50_ArrayLength, 16u) - 1u))].w));
            local139 = (local139 + local143);
        }
    }}}
    return smoothstep(0.4000000059604645, 0.5, (local138 / max(local139, 0.00009999999747378752)));
}

vec<unsigned, 3> function3(vec<float, 3> parameter2, const constant __type1_Packed& global38)
{
    return __wgslFtoi<vec<unsigned, 3>>(clamp((parameter2 / global38.field24), vec<float, 3>(0., 0., 0.), (vec<float, 3>(__unpack(global38.field20)) - 0.0010000000474974513)));
}

bool function52(unsigned parameter100, thread bool& global47, device array<vec<float, 4>, 1>& global46, unsigned __global46_ArrayLength)
{
    return ((global47 && (global46[__wgslMin(parameter100, (__wgslDiv(__global46_ArrayLength, 16u) - 1u))].x == 0.)) && (global46[__wgslMin(parameter100, (__wgslDiv(__global46_ArrayLength, 16u) - 1u))].w < -1.75));
}

type6 function53(vec<float, 3> parameter101, vec<float, 3> parameter102, const constant __type1_Packed& global38, thread bool& global47, device array<vec<float, 4>, 1>& global46, unsigned __global46_ArrayLength)
{
    type6 local124 = type6({
        parameter101,
        vec<unsigned, 3>(0u, 0u, 0u),
    });
    vec<float, 3> local125 = (vec<float, 3>(__unpack(global38.field20)) * global38.field24);
    float local126 = (global38.field24 * 0.019999999552965164);
    unsigned local127 = min((1u + __wgslFtoi<unsigned>(((length(parameter102) / global38.field24) * 2.))), 8u);
    vec<float, 3> local128 = (parameter102 / float(local127));
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local129 = 0u; (local129 < 3u); local129++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local130 = 0u; (local130 < local127); local130++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            float local131 = local124.field69[__wgslMin(unsigned(local129), (3u - 1u))];
            local124.field69[__wgslMin(unsigned(local129), (3u - 1u))] = (local124.field69[__wgslMin(unsigned(local129), (3u - 1u))] + local128[__wgslMin(unsigned(local129), (3u - 1u))]);
            bool local132 = ((local124.field69[__wgslMin(unsigned(local129), (3u - 1u))] < local126) || (local124.field69[__wgslMin(unsigned(local129), (3u - 1u))] > (local125[__wgslMin(unsigned(local129), (3u - 1u))] - local126)));
            unsigned local133 = function0(function3(local124.field69, global38), global38);
            float local134 = global46[__wgslMin(local133, (__wgslDiv(__global46_ArrayLength, 16u) - 1u))].x;
            bool local135 = function52(local133, global47, global46, __global46_ArrayLength);
            if ((((local132 || (local134 == 1.)) || ((local134 == 2.) && (global38.field26 > 0.))) || local135)) {
                float local136 = select(((floor((local131 / global38.field24)) * global38.field24) + local126), (((floor((local131 / global38.field24)) + 1.) * global38.field24) - local126), (local128[__wgslMin(unsigned(local129), (3u - 1u))] > 0.));
                local124.field69[__wgslMin(unsigned(local129), (3u - 1u))] = clamp(local136, local126, (local125[__wgslMin(unsigned(local129), (3u - 1u))] - local126));
                local124.field70[__wgslMin(unsigned(local129), (3u - 1u))] = select(1u, 2u, local135);
                break;
            }
        }}}
    }}}
    return local124;
}

vec<float, 3> function54(vec<float, 3> parameter103, const constant __type1_Packed& global38, device array<vec<float, 4>, 1>& global46, unsigned __global46_ArrayLength)
{
    return select(parameter103, vec<float, 3>(0., -1000., 0.), (global46[__wgslMin(function0(function3(parameter103, global38), global38), (__wgslDiv(__global46_ArrayLength, 16u) - 1u))].x == 2.));
}

[[kernel]]  void function56(vec<unsigned, 3> parameter105 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    bool global47 = false;
    unsigned __global46_ArrayLength = __ArgumentBuffer_0.__global46_ArrayLength;
    device array<vec<float, 4>, 1>& global50 = __ArgumentBuffer_0.global50;
    unsigned __global51_ArrayLength = __ArgumentBuffer_0.__global51_ArrayLength;
    device array<type3, 1>& global53 = __ArgumentBuffer_0.global53;
    device array<vec<float, 4>, 1>& global52 = __ArgumentBuffer_0.global52;
    unsigned __global53_ArrayLength = __ArgumentBuffer_0.__global53_ArrayLength;
    unsigned __global50_ArrayLength = __ArgumentBuffer_0.__global50_ArrayLength;
    device array<vec<float, 4>, 1>& global51 = __ArgumentBuffer_0.global51;
    device array<vec<float, 4>, 1>& global46 = __ArgumentBuffer_0.global46;
    const constant __type1_Packed& global38 = __ArgumentBuffer_0.global38;
    unsigned __global52_ArrayLength = __ArgumentBuffer_0.__global52_ArrayLength;
    unsigned __global45_ArrayLength = __ArgumentBuffer_0.__global45_ArrayLength;
    device array<vec<float, 4>, 1>& global45 = __ArgumentBuffer_0.global45;
    unsigned local144 = parameter105.x;
    if (((local144 >= global38.field21) || (global45[__wgslMin(local144, (__wgslDiv(__global45_ArrayLength, 16u) - 1u))].y < -500.))) {
        return;
    }
    type3 local145 = global53[__wgslMin(local144, (__wgslDiv(__global53_ArrayLength, 48u) - 1u))];
    if (((global38.field38 > 0.) && function35((&local145), global38))) {
        return;
    }
    global47 = true;
    vec<float, 3> local146 = global45[__wgslMin(local144, (__wgslDiv(__global45_ArrayLength, 16u) - 1u))].xyz;
    vec<float, 3> local147 = vec<float, 3>(0., 0., 0.);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local148 = 0u; (local148 < 3u); local148++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        type2 local149 = function4(local146, local148, global38);
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local150 = 0u; (local150 < 8u); local150++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            vec<unsigned, 3> local151 = function5(local150);
            local147[__wgslMin(unsigned(local148), (3u - 1u))] = (local147[__wgslMin(unsigned(local148), (3u - 1u))] + (function6(local151, local149.field53) * global52[__wgslMin(function0((local149.field52 + local151), global38), (__wgslDiv(__global52_ArrayLength, 16u) - 1u))][__wgslMin(unsigned(local148), (4u - 1u))]));
        }}}
    }}}
    local147 = (local147 * (global38.field23 * function55(local146, global38, global46, __global46_ArrayLength, global50, __global50_ArrayLength)));
    local147 = (local147 * min(1., ((0.25 * global38.field24) / max(length(local147), 9.999999974752427e-7))));
    vec<float, 3> local152 = function54(function53(local146, local147, global38, global47, global46, __global46_ArrayLength).field69, global38, global46, __global46_ArrayLength);
    global45[__wgslMin(local144, (__wgslDiv(__global45_ArrayLength, 16u) - 1u))] = vec<float, 4>(local152, global45[__wgslMin(local144, (__wgslDiv(__global45_ArrayLength, 16u) - 1u))].w);
    if ((local152.y < -500.)) {
        return;
    }
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local153 = 0u; (local153 < 3u); local153++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        global51[__wgslMin(((local144 * 3u) + local153), (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].x = (global51[__wgslMin(((local144 * 3u) + local153), (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].x + __wgslDot(global51[__wgslMin(((local144 * 3u) + local153), (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].yzw, (local152 - local146)));
    }}}
}

