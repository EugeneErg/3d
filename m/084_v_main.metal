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
template<typename T>
static T __wgslSign(T e)
{
    return select(select(T(-1), T(1), e > 0), T(0), e == 0);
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
    vec<float, 3> field0;
    float field1;
    vec<float, 3> field2;
    float field3;
    vec<float, 3> field4;
    float field5;
    vec<float, 3> field6;
    float field7;
    vec<float, 2> field8;
    float field9;
    float field10;
    vec<float, 3> field11;
    float field12;
    vec<float, 3> field13;
    float field14;
    vec<float, 4> field15;
    vec<float, 3> field16;
    float field17;
    vec<float, 3> field18;
    float field19;
    array<vec<float, 4>, 8> field20;
    vec<float, 3> field21;
    float field22;
    vec<float, 3> field23;
    float field24;
    vec<float, 3> field25;
    float field26;
    vec<float, 3> field27;
    float field28;
    vec<float, 3> field29;
    float field30;
    vec<float, 3> field31;
    float field32;
    vec<float, 3> field33;
    float field34;
    vec<float, 3> field35;
    float field36;
    vec<float, 3> field37;
    float field38;
};

struct type1 {
    vec<float, 4> field39;
    vec<float, 4> field40;
    vec<float, 4> field41;
    vec<float, 4> field42;
};

struct type2 {
    float field43;
    vec<float, 3> field44;
    int field45;
};

struct type3 {
    float field46;
    unsigned field47;
    vec<float, 3> field48;
    vec<float, 3> field49;
};

struct type4 {
    vec<float, 3> field50;
    vec<float, 3> field51;
    vec<float, 3> field52;
    int field53;
    float field54;
};

struct type5 {
    vec<float, 2> field55;
    float field56;
};

struct __type0_Packed {
    packed_float3 field0;
    float field1;
    packed_float3 field2;
    float field3;
    packed_float3 field4;
    float field5;
    packed_float3 field6;
    float field7;
    vec<float, 2> field8;
    float field9;
    float field10;
    packed_float3 field11;
    float field12;
    packed_float3 field13;
    float field14;
    vec<float, 4> field15;
    packed_float3 field16;
    float field17;
    packed_float3 field18;
    float field19;
    array<vec<float, 4>, 8> field20;
    packed_float3 field21;
    float field22;
    packed_float3 field23;
    float field24;
    packed_float3 field25;
    float field26;
    packed_float3 field27;
    float field28;
    packed_float3 field29;
    float field30;
    packed_float3 field31;
    float field32;
    packed_float3 field33;
    float field34;
    packed_float3 field35;
    float field36;
    packed_float3 field37;
    float field38;
};

template<> struct __PackedTypeImpl<type0> { using Type = __type0_Packed; };
template<> struct __UnpackedTypeImpl<__type0_Packed> { using Type = type0; };

struct __ArgumentBufferT_0_0 {
    const constant __type0_Packed& global0 [[id(0)]];
    const device array<type1, 1>& global3 [[id(1)]];
    texture3d<float, access::sample> global4 [[id(2)]];
    texture3d<float, access::sample> global5 [[id(3)]];
    texture3d<float, access::sample> global6 [[id(4)]];
    sampler global7 [[id(5)]];
    texture2d_array<float, access::sample> global15 [[id(6)]];
    device array<atomic_uint, 1>& global16 [[id(7)]];
    device array<float, 1>& global17 [[id(8)]];
    unsigned __global3_ArrayLength [[id(9)]];
    unsigned __global16_ArrayLength [[id(10)]];
    unsigned __global17_ArrayLength [[id(11)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global0) == 432);

static_assert(sizeof(__ArgumentBufferT_0_0::global3) == 64);

static_assert(sizeof(__ArgumentBufferT_0_0::global16) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global17) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global3_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global16_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global17_ArrayLength) == 4);

static __attribute__((always_inline)) __type0_Packed __pack(type0 unpacked)
{
    __type0_Packed packed;
    packed.field0 = unpacked.field0;
    packed.field1 = unpacked.field1;
    packed.field2 = unpacked.field2;
    packed.field3 = unpacked.field3;
    packed.field4 = unpacked.field4;
    packed.field5 = unpacked.field5;
    packed.field6 = unpacked.field6;
    packed.field7 = unpacked.field7;
    packed.field8 = unpacked.field8;
    packed.field9 = unpacked.field9;
    packed.field10 = unpacked.field10;
    packed.field11 = unpacked.field11;
    packed.field12 = unpacked.field12;
    packed.field13 = unpacked.field13;
    packed.field14 = unpacked.field14;
    packed.field15 = unpacked.field15;
    packed.field16 = unpacked.field16;
    packed.field17 = unpacked.field17;
    packed.field18 = unpacked.field18;
    packed.field19 = unpacked.field19;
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
    return packed;
}

static type0 __unpack(__type0_Packed packed)
{
    type0 unpacked;
    unpacked.field0 = packed.field0;
    unpacked.field1 = packed.field1;
    unpacked.field2 = packed.field2;
    unpacked.field3 = packed.field3;
    unpacked.field4 = packed.field4;
    unpacked.field5 = packed.field5;
    unpacked.field6 = packed.field6;
    unpacked.field7 = packed.field7;
    unpacked.field8 = packed.field8;
    unpacked.field9 = packed.field9;
    unpacked.field10 = packed.field10;
    unpacked.field11 = packed.field11;
    unpacked.field12 = packed.field12;
    unpacked.field13 = packed.field13;
    unpacked.field14 = packed.field14;
    unpacked.field15 = packed.field15;
    unpacked.field16 = packed.field16;
    unpacked.field17 = packed.field17;
    unpacked.field18 = packed.field18;
    unpacked.field19 = packed.field19;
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
    return unpacked;
}

template<typename T, typename U>
 [[clang::always_inline]] static auto __wgslAddInt(T lhs, U rhs)
 {
 using V = decltype(lhs + rhs); return as_type<V>(make_unsigned_t<V>(lhs) + make_unsigned_t<V>(rhs)); }
template<typename T, typename U>
 [[clang::always_inline]] static auto __wgslSubInt(T lhs, U rhs)
 {
 using V = decltype(lhs - rhs); return as_type<V>(make_unsigned_t<V>(lhs) - make_unsigned_t<V>(rhs)); }
template <typename T> T __wgslSqrt(T value) { return sqrt(select(value, T(0), value < T(0) || value > T(numeric_limits<T>::infinity()))); }array<vec<float, 3>, 2> function31(vec<unsigned, 2> parameter70, vec<float, 2> parameter71, vec<float, 2> parameter72, const constant __type0_Packed& global0)
{
    vec<float, 2> local135 = ((((((vec<float, 2>(parameter70) + 0.5) + parameter72) / global0.field30) * 2.) - 1.) * global0.field26);
    vec<float, 3> local136 = ((__unpack(global0.field23) + (__unpack(global0.field27) * local135.x)) + (__unpack(global0.field29) * local135.y));
    vec<float, 3> local137 = normalize((((((__unpack(global0.field27) * local135.x) + (__unpack(global0.field29) * local135.y)) * global0.field22) - __unpack(global0.field21)) - (((__unpack(global0.field27) * parameter71.x) + (__unpack(global0.field29) * parameter71.y)) * global0.field24)));
    return array<vec<float, 3>, 2>({
        (local136 - (local137 * min((2.5 * global0.field26), (0.949999988079071 / max(global0.field22, 9.999999717180685e-10))))),
        local137,
    });
}

vec<float, 2> function18(vec<float, 3> parameter31, vec<float, 3> parameter32, vec<float, 3> parameter33, vec<float, 3> parameter34)
{
    vec<float, 3> local35 = ((parameter31 - parameter33) / parameter34);
    vec<float, 3> local36 = ((parameter32 - parameter33) / parameter34);
    vec<float, 3> local37 = min(local35, local36);
    vec<float, 3> local38 = max(local35, local36);
    return vec<float, 2>(max(local37.x, max(local37.y, local37.z)), min(local38.x, min(local38.y, local38.z)));
}

vec<float, 3> function19(vec<float, 3> parameter35, vec<float, 3> parameter36, vec<float, 3> parameter37)
{
    vec<float, 3> local39 = ((((2. * parameter37) - parameter35) - parameter36) / (parameter36 - parameter35));
    vec<float, 3> local40 = abs(local39);
    return select(select(vec<float, 3>(0., 0., __wgslSign(local39.z)), vec<float, 3>(0., __wgslSign(local39.y), 0.), (local40.y > local40.z)), vec<float, 3>(__wgslSign(local39.x), 0., 0.), (local40.x > max(local40.y, local40.z)));
}

type2 function20(vec<float, 3> parameter38, vec<float, 3> parameter39, const constant __type0_Packed& global0, const device array<type1, 1>& global3, unsigned __global3_ArrayLength)
{
    type2 local41 = type2 { .field43 = 1000000000., .field44 = vec<float, 3>(0., 1., 0.), .field45 = -2,  };
    if (((parameter39.y < 0.) && (parameter38.y > global0.field36))) {
        local41.field43 = ((global0.field36 - parameter38.y) / parameter39.y);
        local41.field45 = -1;
    }
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local42 = 0; (local42 < __wgslFtoi<int>(global0.field5)); local42 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<float, 2> local43 = function18(global3[__wgslMin(unsigned(local42), (__wgslDiv(__global3_ArrayLength, 64u) - 1u))].field39.xyz, global3[__wgslMin(unsigned(local42), (__wgslDiv(__global3_ArrayLength, 64u) - 1u))].field40.xyz, parameter38, parameter39);
        if ((((local43.x < local43.y) && (local43.x > -0.00009999999747378752)) && (local43.x < local41.field43))) {
            local41.field43 = max(local43.x, 0.);
            local41.field45 = local42;
        }
    }}}
    if ((local41.field45 >= 0)) {
        local41.field44 = function19(global3[__wgslMin(unsigned(local41.field45), (__wgslDiv(__global3_ArrayLength, 64u) - 1u))].field39.xyz, global3[__wgslMin(unsigned(local41.field45), (__wgslDiv(__global3_ArrayLength, 64u) - 1u))].field40.xyz, (parameter38 + (parameter39 * local41.field43)));
    }
    return local41;
}

vec<float, 4> function10(vec<float, 3> parameter22, texture3d<float, access::sample> global5, sampler global7, const constant __type0_Packed& global0)
{
    return global5.sample(global7,(parameter22 / (__unpack(global0.field11) * global0.field12)), level(0.));
}

float function11(float parameter23, float parameter24)
{
    float local17 = max((1. - abs((parameter23 - parameter24))), 0.);
    return (max(parameter23, parameter24) + ((local17 * local17) * 0.25));
}

vec<float, 2> function12(vec<float, 3> parameter25, texture3d<float, access::sample> global5, sampler global7, const constant __type0_Packed& global0, texture3d<float, access::sample> global4)
{
    vec<float, 4> local18 = global4.sample(global7,(parameter25 / (__unpack(global0.field11) * global0.field12)), level(0.));
    float local19 = (local18.x - 0.5001000165939331);
    vec<float, 4> local20 = function10(parameter25, global5, global7, global0);
    return vec<float, 2>(max(function11(min(local19, (0.5 - local18.z)), local20.y), (local18.x - 0.75)), local20.x);
}

vec<float, 2> function13(vec<float, 3> parameter26, texture3d<float, access::sample> global5, const constant __type0_Packed& global0)
{
    vec<int, 3> local21 = vec<int, 3>(uint3(global5.get_width(), global5.get_height(), global5.get_depth()));
    vec<float, 3> local22 = (((parameter26 / (__unpack(global0.field11) * global0.field12)) * vec<float, 3>(local21)) - 0.5);
    vec<float, 3> local23 = floor(local22);
    vec<float, 3> local24 = (local22 - local23);
    float local25 = 0.;
    float local26 = 0.;
    vec<float, 2> local27 = vec<float, 2>(0., 0.);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local28 = 0; (local28 < 8); local28 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<int, 3> local29 = vec<int, 3>((local28 & 1), ((local28 >> 1u) & 1), (local28 >> 2u));
        vec<float, 4> local30 = global5.read(uint3(clamp(__wgslAddInt(__wgslFtoi<vec<int, 3>>(local23), local29), vec<int, 3>(0, 0, 0), __wgslSubInt(local21, 1))), 0);
        if ((local30.x <= -1.)) {
            continue;
        }
        vec<float, 3> local31 = mix((1. - local24), local24, vec<float, 3>(local29));
        float local32 = ((local31.x * local31.y) * local31.z);
        local26 = (local26 + local32);
        if ((global0.field20[__wgslMin(__wgslFtoi<unsigned>(local30.z), (8u - 1u))].w > 0.)) {
            local25 = (local25 + local32);
            if ((local32 > local27.x)) {
                local27 = vec<float, 2>(local32, local30.z);
            }
        }
    }}}
    return vec<float, 2>((local25 / max(local26, 9.999999974752427e-7)), local27.y);
}

unsigned function14(vec<float, 3> parameter27, texture3d<float, access::sample> global5, sampler global7, const constant __type0_Packed& global0, texture3d<float, access::sample> global4)
{
    vec<float, 2> local33 = function12(parameter27, global5, global7, global0, global4);
    if ((local33.y > 0.)) {
        if (((global0.field34 > 0.) && (function13(parameter27, global5, global0).x > 0.5))) {
            return 3u;
        }
        return 2u;
    }
    return select(0u, 1u, (local33.x > 0.));
}

vec<float, 4> function2(vec<float, 3> parameter2, const constant __type0_Packed& global0)
{
    vec<float, 3> local1 = (__unpack(global0.field21) + ((__unpack(global0.field23) - parameter2) * global0.field22));
    float local2 = length(local1);
    return vec<float, 4>((local1 / local2), local2);
}

vec<float, 3> function6(vec<float, 3> parameter9, float parameter10, float parameter11)
{
    return ((((3.141590118408203 * parameter9) * parameter10) * parameter10) * max(parameter11, 0.));
}

float function9(float parameter20, float parameter21)
{
    float local16 = ((1. + (parameter21 * parameter21)) - ((2. * parameter21) * parameter20));
    return ((1. - (parameter21 * parameter21)) / ((12.566360473632812 * local16) * __wgslSqrt(local16)));
}

type5 function21(vec<float, 3> parameter40, const constant __type0_Packed& global0)
{
    vec<float, 3> local44 = (parameter40 - __unpack(global0.field23));
    float local45 = (-__wgslDot(local44, __unpack(global0.field21)));
    float local46 = (1. + (local45 * global0.field22));
    return type5({
        (((vec<float, 2>(__wgslDot(local44, __unpack(global0.field27)), __wgslDot(local44, __unpack(global0.field29))) / (local46 * global0.field26)) * 0.5) + 0.5),
        local45,
    });
}

vec<float, 3> function22(vec<float, 3> parameter41, const constant __type0_Packed& global0, texture2d_array<float, access::sample> global15)
{
    type5 local47 = function21(parameter41, global0);
    if (any((abs((local47.field55 - 0.5)) > vec<float, 2>(0.46000000834465027, 0.46000000834465027)))) {
        return vec<float, 3>(1., 1., 1.);
    }
    vec<float, 2> local48 = ((local47.field55 * global0.field30) - 0.5);
    vec<float, 2> local49 = floor(local48);
    vec<float, 2> local50 = (local48 - local49);
    float local51 = (((4. * global0.field26) / global0.field30) + 0.0010000000474974513);
    vec<float, 3> local52 = vec<float, 3>(0., 0., 0.);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local53 = 0; (local53 < 4); local53 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<float, 2> local54 = vec<float, 2>(float((local53 & 1)), float((local53 >> 1u)));
        vec<float, 2> local55 = mix((1. - local50), local50, local54);
        vec<float, 4> local56 = global15.read(uint2(__wgslFtoi<vec<int, 2>>((local49 + local54))), 0, 0);
        vec<float, 4> local57 = global15.read(uint2(__wgslFtoi<vec<int, 2>>((local49 + local54))), 1, 0);
        local52 = (local52 + ((local55.x * local55.y) * select(select(local56.rgb, vec<float, 3>(0., 0., 0.), (local47.field56 > (local57.w + local51))), local57.rgb, (local47.field56 > (local56.w + ((48. * global0.field26) / global0.field30))))));
    }}}
    return local52;
}

void function23(float parameter42, float parameter43, vec<float, 3> parameter44, vec<float, 3> parameter45, vec<float, 3> parameter46, float parameter47, bool parameter48, const constant __type0_Packed& global0, texture2d_array<float, access::sample> global15, thread bool& global14, thread vec<float, 3>& global12, thread vec<float, 3>& global13)
{
    if ((!global14)) {
        global12 = (global12 * exp((((-parameter42) * parameter43) * select(0.15, 0.3, parameter48))));
        return;
    }
    vec<float, 4> local58 = function2(parameter44, global0);
    vec<float, 3> local59 = (function6(__unpack(global0.field25), (global0.field24 / local58.w), 1.) * parameter47);
    vec<float, 3> local60 = ((0.5 * (__unpack(global0.field33) + (global0.field32 * __unpack(global0.field33)))) / 3.141590118408203);
    vec<float, 3> local61 = ((local59 * mix(0.07957753539085388, function9(__wgslDot(local58.xyz, parameter45), 0.800000011920929), 0.5)) + local60);
    if (parameter48) {
        local61 = (((0.800000011920929 * parameter46) * (((local59 * function22(parameter44, global0, global15)) * 0.5) + __unpack(global0.field33))) / 3.141590118408203);
    }
    float local62 = (1. - exp(((-parameter42) * parameter43)));
    global13 = (global13 + ((global12 * local62) * local61));
    global12 = (global12 * (1. - local62));
}

type3 function24(vec<float, 3> parameter49, vec<float, 3> parameter50, unsigned parameter51, float parameter52, texture3d<float, access::sample> global5, sampler global7, const constant __type0_Packed& global0, texture3d<float, access::sample> global4, texture2d_array<float, access::sample> global15, thread bool& global14, thread vec<float, 3>& global12, thread vec<float, 3>& global13, texture3d<float, access::sample> global6)
{
    type3 local63 = type3({
        parameter52,
        9u,
        vec<float, 3>(0., 0., 0.),
        parameter49,
    });
    vec<float, 3> local64 = (__unpack(global0.field11) * global0.field12);
    vec<float, 3> local65 = ((-parameter49) / parameter50);
    vec<float, 3> local66 = ((local64 - parameter49) / parameter50);
    vec<float, 3> local67 = min(local65, local66);
    vec<float, 3> local68 = max(local65, local66);
    float local69 = max(max(local67.x, max(local67.y, local67.z)), 0.);
    float local70 = min(parameter52, min(local68.x, min(local68.y, local68.z)));
    if ((local69 >= local70)) {
        return local63;
    }
    vec<int, 3> local71 = clamp(__wgslFtoi<vec<int, 3>>(floor(((parameter49 + (parameter50 * (local69 + (0.00009999999747378752 * global0.field12)))) / global0.field12))), vec<int, 3>(0, 0, 0), __wgslSubInt(__wgslFtoi<vec<int, 3>>(__unpack(global0.field11)), 1));
    vec<int, 3> local72 = __wgslFtoi<vec<int, 3>>(__wgslSign(parameter50));
    vec<float, 3> local73 = vec<float, 3>(max(local72, vec<int, 3>(0, 0, 0)));
    unsigned local74 = select(select(2u, 1u, (local67.y > local67.z)), 0u, (local67.x > max(local67.y, local67.z)));
    bool local75 = (local69 == 0.);
    float local76 = 1000000000.;
    bool local77 = false;
    unsigned local78 = parameter51;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local79 = 0; ((local79 < 256) && (local69 < local70)); local79 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<float, 3> local80 = ((((vec<float, 3>(local71) + local73) * global0.field12) - parameter49) / parameter50);
        unsigned local81 = select(select(2u, 1u, (local80.y < local80.z)), 0u, (local80.x < min(local80.y, local80.z)));
        float local82 = clamp(local80[__wgslMin(local81, (3u - 1u))], local69, local70);
        vec<float, 4> local83 = global4.read(uint3(local71), 0);
        if ((local83.y > 0.5)) {
            if ((parameter51 != 0u)) {
                local76 = local69;
                local77 = true;
                local78 = 0u;
                break;
            }
        } else if ((((local83.w == 1.) && (parameter51 == 0u)) || ((local83.w == 2.) && (parameter51 == 1u)))) {
            local75 = true;
        } else {
            if (((parameter51 == 0u) && (!local75))) {
                unsigned local84 = function14((parameter49 + (parameter50 * local69)), global5, global7, global0, global4);
                if ((local84 != 0u)) {
                    local76 = local69;
                    local77 = true;
                    local78 = local84;
                    break;
                }
            }
            float local85 = (0.5 * (local82 - local69));
            { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local86 = 0; ((local86 < 2) && (local76 > 100000000.)); local86 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
                float local87 = (local69 + (local85 * float(local86)));
                unsigned local88 = function14((parameter49 + (parameter50 * (local87 + local85))), global5, global7, global0, global4);
                if ((local88 != parameter51)) {
                    float local89 = local87;
                    float local90 = (local87 + local85);
                    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local91 = 0; (local91 < 8); local91 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
                        float local92 = (0.5 * (local89 + local90));
                        if ((function14((parameter49 + (parameter50 * local92)), global5, global7, global0, global4) == parameter51)) {
                            local89 = local92;
                        } else {
                            local90 = local92;
                        }
                    }}}
                    local76 = local90;
                    local78 = function14((parameter49 + (parameter50 * local90)), global5, global7, global0, global4);
                }
            }}}
            local75 = true;
        }
        float local93 = (min(local76, local82) - local69);
        vec<float, 3> local94 = (parameter49 + (parameter50 * (local69 + (0.5 * local93))));
        if (((parameter51 == 0u) && (global0.field10 > 0.))) {
            vec<float, 4> local95 = global6.sample(global7,(local94 / local64), level(0.));
            if ((local95.x > 0.009999999776482582)) {
                function23(local95.x, local93, local94, parameter50, vec<float, 3>(1., 1., 1.), local95.y, false, global0, global15, global14, global12, global13);
            }
        }
        if (((parameter51 == 2u) && (global0.field14 == 0.))) {
            function23(global0.field9, local93, local94, parameter50, global0.field15.rgb, 1., true, global0, global15, global14, global12, global13);
        }
        if ((local76 < 100000000.)) {
            break;
        }
        if ((local83.y > 0.5)) {
            local75 = false;
        }
        local74 = local81;
        local69 = local82;
        local71[__wgslMin(local81, (3u - 1u))] = __wgslAddInt(local71[__wgslMin(local81, (3u - 1u))], local72[__wgslMin(local81, (3u - 1u))]);
        if ((any((local71 < vec<int, 3>(0, 0, 0))) || any((local71 >= __wgslFtoi<vec<int, 3>>(__unpack(global0.field11)))))) {
            if (((parameter51 != 0u) && (local69 < (parameter52 - 0.00009999999747378752)))) {
                local76 = local69;
                local77 = true;
                local78 = 0u;
            }
            break;
        }
    }}}
    if ((local76 > 100000000.)) {
        return local63;
    }
    local63.field46 = local76;
    local63.field47 = local78;
    local63.field49 = (parameter49 + (parameter50 * local76));
    vec<float, 3> local96 = vec<float, 3>(0., 0., 0.);
    if (local77) {
        local96[__wgslMin(unsigned(local74), (3u - 1u))] = (-__wgslSign(parameter50[__wgslMin(unsigned(local74), (3u - 1u))]));
    } else {
        bool local97 = ((parameter51 == 2u) || (local78 >= 2u));
        bool local98 = ((parameter51 == 2u) && (local78 == 3u));
        float local99 = (global0.field12 * select(1., 0.5, local97));
        unsigned local100 = select(0u, 1u, local97);
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local101 = 0u; (local101 < 3u); local101++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            vec<float, 3> local102 = vec<float, 3>(0., 0., 0.);
            local102[__wgslMin(unsigned(local101), (3u - 1u))] = local99;
            if (local98) {
                local96[__wgslMin(unsigned(local101), (3u - 1u))] = (function13((local63.field49 - local102), global5, global0).x - function13((local63.field49 + local102), global5, global0).x);
            } else {
                local96[__wgslMin(unsigned(local101), (3u - 1u))] = (function12((local63.field49 - local102), global5, global7, global0, global4)[__wgslMin(local100, (2u - 1u))] - function12((local63.field49 + local102), global5, global7, global0, global4)[__wgslMin(local100, (2u - 1u))]);
            }
        }}}
        local96 = normalize((local96 + vec<float, 3>(0., 9.999999974752427e-7, 0.)));
    }
    local63.field48 = select(local96, (-local96), (__wgslDot(local96, parameter50) > 0.));
    return local63;
}

float function4(float parameter4, float parameter5, float parameter6)
{
    float local4 = ((parameter5 / parameter6) * __wgslSqrt(max(0., (1. - (parameter4 * parameter4)))));
    if ((local4 >= 1.)) {
        return 1.;
    }
    float local5 = __wgslSqrt((1. - (local4 * local4)));
    float local6 = (((parameter5 * parameter4) - (parameter6 * local5)) / ((parameter5 * parameter4) + (parameter6 * local5)));
    float local7 = (((parameter5 * local5) - (parameter6 * parameter4)) / ((parameter5 * local5) + (parameter6 * parameter4)));
    return (0.5 * ((local6 * local6) + (local7 * local7)));
}

float function5(float parameter7, float parameter8)
{
    float local8 = function4(parameter7, 1., parameter8);
    return ((2. * local8) / (1. + local8));
}

vec<float, 3> function7(vec<float, 3> parameter12, vec<float, 3> parameter13, float parameter14, float parameter15, float parameter16)
{
    float local9 = ((0.75 * (1. + (parameter16 * parameter16))) / 12.566360473632812);
    return (((parameter12 * local9) * (1. - exp(((-parameter13) / max(parameter14, 0.019999999552965164))))) * exp((((-parameter13) * 0.5) / max(parameter15, 0.019999999552965164))));
}

vec<float, 3> function8(vec<float, 3> parameter17, vec<float, 3> parameter18, float parameter19, const constant __type0_Packed& global0)
{
    vec<float, 4> local10 = function2(parameter17, global0);
    vec<float, 3> local11 = vec<float, 3>(0., 0., 0.);
    if ((parameter19 > 100000000.)) {
        local11 = (function7(__unpack(global0.field31), __unpack(global0.field35), parameter18.y, global0.field21.y, __wgslDot(parameter18, __unpack(global0.field21))) + __unpack(global0.field37));
    }
    if (((parameter19 * global0.field22) < local10.w)) {
        return local11;
    }
    float local12 = (global0.field24 / local10.w);
    float local13 = ((2. * global0.field1) / global0.field8.y);
    float local14 = max(local12, local13);
    float local15 = length(cross(parameter18, local10.xyz));
    if ((__wgslDot(parameter18, local10.xyz) <= 0.)) {
        return local11;
    }
    return (local11 + ((__unpack(global0.field25) * pow((local12 / local14), 2.)) * (1. - smoothstep((local14 - (0.5 * local13)), (local14 + (0.5 * local13)), local15))));
}

vec<float, 3> function25(vec<float, 3> parameter53, vec<float, 3> parameter54, const constant __type0_Packed& global0, texture2d_array<float, access::sample> global15)
{
    vec<float, 4> local103 = function2(parameter53, global0);
    vec<float, 3> local104 = function6(__unpack(global0.field25), (global0.field24 / local103.w), __wgslDot(parameter54, local103.xyz));
    float local105 = (0.5 * parameter54.y);
    return (((local104 * function22((parameter53 + (((parameter54 * 4.) * global0.field26) / global0.field30)), global0, global15)) + (__unpack(global0.field33) * (0.5 + local105))) + ((global0.field32 * (function6(__unpack(global0.field25), (global0.field24 / local103.w), local103.y) + __unpack(global0.field33))) * (0.5 - local105)));
}

vec<float, 3> function26(vec<float, 3> parameter55, vec<float, 3> parameter56, const constant __type0_Packed& global0, texture2d_array<float, access::sample> global15)
{
    float local106 = ((((length((parameter55 - __unpack(global0.field0))) * 2.) * global0.field1) / global0.field8.y) / max(abs(normalize((parameter55 - __unpack(global0.field0))).y), 0.05000000074505806));
    vec<float, 2> local107 = (abs((fract(((parameter55.xz / global0.field28) + 0.5)) - 0.5)) * global0.field28);
    float local108 = (0.012000000104308128 * global0.field28);
    float local109 = (max((1. - smoothstep(local108, (local108 + local106), local107.x)), (1. - smoothstep(local108, (local108 + local106), local107.y))) * min(1., (((2. * local108) / local106) + 0.10000000149011612)));
    return (((function25(parameter55, vec<float, 3>(0., 1., 0.), global0, global15) * global0.field32) * (1. - (0.3499999940395355 * local109))) / 3.141590118408203);
}

vec<float, 3> function27(int parameter57, vec<float, 3> parameter58, vec<float, 3> parameter59, vec<float, 3> parameter60, const constant __type0_Packed& global0, texture2d_array<float, access::sample> global15, const device array<type1, 1>& global3, unsigned __global3_ArrayLength)
{
    if ((parameter57 == -1)) {
        return function26(parameter58, parameter59, global0, global15);
    }
    return ((global3[__wgslMin(unsigned(parameter57), (__wgslDiv(__global3_ArrayLength, 64u) - 1u))].field41.rgb * function25(parameter58, parameter60, global0, global15)) / 3.141590118408203);
}

vec<float, 3> function28(vec<float, 3> parameter61, vec<float, 3> parameter62, const constant __type0_Packed& global0, const device array<type1, 1>& global3, unsigned __global3_ArrayLength, texture2d_array<float, access::sample> global15)
{
    type2 local110 = function20(parameter61, parameter62, global0, global3, __global3_ArrayLength);
    if ((local110.field45 == -2)) {
        return function8(parameter61, parameter62, 1000000000., global0);
    }
    return (function27(local110.field45, (parameter61 + (parameter62 * local110.field43)), parameter62, local110.field44, global0, global15, global3, __global3_ArrayLength) + function8(parameter61, parameter62, local110.field43, global0));
}

void function29(vec<float, 3> parameter63, vec<float, 3> parameter64, float parameter65, const constant __type0_Packed& global0, const device array<type1, 1>& global3, unsigned __global3_ArrayLength, texture2d_array<float, access::sample> global15, thread bool& global14, thread vec<float, 3>& global13, thread vec<float, 3>& global12)
{
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local111 = __wgslFtoi<int>(global0.field5); (local111 < __wgslFtoi<int>(global0.field7)); local111 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        type1 local112 = global3[__wgslMin(unsigned(local111), (__wgslDiv(__global3_ArrayLength, 64u) - 1u))];
        vec<float, 2> local113 = function18(local112.field39.xyz, local112.field40.xyz, parameter63, parameter64);
        if ((((local113.x >= local113.y) || (local113.x < 0.)) || (local113.x >= parameter65))) {
            continue;
        }
        vec<float, 3> local114 = (parameter63 + (parameter64 * local113.x));
        vec<float, 3> local115 = function19(local112.field39.xyz, local112.field40.xyz, local114);
        float local116 = function5(max((-__wgslDot(local115, parameter64)), 0.), local112.field39.w);
        if (global14) {
            vec<float, 3> local117 = reflect(parameter64, local115);
            global13 = (global13 + ((global12 * local116) * function28(local114, local117, global0, global3, __global3_ArrayLength, global15)));
        }
        global12 = (global12 * ((1. - local116) * exp(((-local112.field42.rgb) * (min(local113.y, parameter65) - local113.x)))));
    }}}
}

float function15(unsigned parameter28, const constant __type0_Packed& global0)
{
    return select(select(1., global0.field15.w, (parameter28 == 1u)), global0.field17, (parameter28 == 2u));
}

type4 function30(vec<float, 3> parameter66, vec<float, 3> parameter67, bool parameter68, int parameter69, const constant __type0_Packed& global0, const device array<type1, 1>& global3, unsigned __global3_ArrayLength, texture3d<float, access::sample> global5, sampler global7, texture3d<float, access::sample> global4, texture2d_array<float, access::sample> global15, thread bool& global14, thread vec<float, 3>& global12, thread vec<float, 3>& global13, texture3d<float, access::sample> global6)
{
    vec<float, 3> local118 = parameter66;
    vec<float, 3> local119 = parameter67;
    unsigned local120 = 0u;
    float local121 = 0.;
    float local122 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local123 = 0; (local123 < parameter69); local123 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        type2 local124 = function20(local118, local119, global0, global3, __global3_ArrayLength);
        type3 local125 = function24(local118, local119, local120, local124.field43, global5, global7, global0, global4, global15, global14, global12, global13, global6);
        float local126 = min(local125.field46, local124.field43);
        if ((local120 != 0u)) {
            global12 = (global12 * exp(((-__unpack(global0.field13)) * local126)));
        } else {
            function29(local118, local119, local126, global0, global3, __global3_ArrayLength, global15, global14, global13, global12);
        }
        local122 = (local122 + local126);
        if (((local125.field47 == 9u) || ((local124.field43 - local125.field46) < 0.0010000000474974513))) {
            if ((local121 == 0.)) {
                local121 = local122;
            }
            return type4({
                select((local118 + (local119 * local124.field43)), local118, (local124.field45 == -2)),
                local119,
                local124.field44,
                local124.field45,
                local121,
            });
        }
        if ((local121 == 0.)) {
            local121 = local122;
        }
        float local127 = function15(local120, global0);
        float local128 = function15(local125.field47, global0);
        bool local129 = ((local125.field47 != 0u) && ((global0.field14 > 0.) || (local125.field47 == 3u)));
        if (local129) {
            return type4({
                local125.field49,
                local119,
                local125.field48,
                -3,
                local121,
            });
        }
        vec<float, 3> local130 = local119;
        if (parameter68) {
            float local131 = function4(max((-__wgslDot(local125.field48, local119)), 0.), local127, local128);
            vec<float, 3> local132 = reflect(local119, local125.field48);
            if ((local131 > 0.5)) {
                global12 = (global12 * local131);
                local130 = local132;
            } else {
                if ((global14 && (local123 < 2))) {
                    global13 = (global13 + ((global12 * local131) * function28((local125.field49 + (local125.field48 * 0.0010000000474974513)), local132, global0, global3, __global3_ArrayLength, global15)));
                }
                global12 = (global12 * (1. - local131));
                local130 = refract(local119, local125.field48, (local127 / local128));
                local120 = local125.field47;
            }
        } else {
            local120 = local125.field47;
        }
        float local133 = select(-1., 1., (__wgslDot(local130, local125.field48) > 0.));
        local118 = (local125.field49 + (((local125.field48 * local133) * 0.009999999776482582) * global0.field12));
        local119 = normalize(local130);
    }}}
    type2 local134 = function20(local118, local119, global0, global3, __global3_ArrayLength);
    return type4({
        select((local118 + (local119 * local134.field43)), local118, (local134.field45 == -2)),
        local119,
        local134.field44,
        local134.field45,
        local121,
    });
}

void function32(vec<int, 2> parameter73, unsigned parameter74, vec<float, 3> parameter75, const constant __type0_Packed& global0, device array<atomic_uint, 1>& global16, unsigned __global16_ArrayLength)
{
    if ((any((parameter73 < vec<int, 2>(0, 0))) || any((parameter73 >= vec<int, 2>(__wgslFtoi<int>(global0.field30)))))) {
        return;
    }
    unsigned local138 = (((unsigned(parameter73.x) + (__wgslFtoi<unsigned>(global0.field30) * unsigned(parameter73.y))) * 6u) + (parameter74 * 3u));
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local139 = 0u; (local139 < 3u); local139++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        atomic_fetch_add_explicit((&global16[__wgslMin((local138 + local139), (__wgslDiv(__global16_ArrayLength, 4u) - 1u))]), __wgslFtoi<unsigned>(((parameter75[__wgslMin(unsigned(local139), (3u - 1u))] * 1024.) + 0.5)), memory_order_relaxed);
    }}}
}

[[kernel]]  void function33(vec<unsigned, 3> parameter76 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    vec<float, 3> global13 { };
    vec<float, 3> global12 { };
    bool global14 { };
    unsigned __global16_ArrayLength = __ArgumentBuffer_0.__global16_ArrayLength;
    texture3d<float, access::sample> global5 = __ArgumentBuffer_0.global5;
    device array<atomic_uint, 1>& global16 = __ArgumentBuffer_0.global16;
    unsigned __global17_ArrayLength = __ArgumentBuffer_0.__global17_ArrayLength;
    texture3d<float, access::sample> global6 = __ArgumentBuffer_0.global6;
    texture2d_array<float, access::sample> global15 = __ArgumentBuffer_0.global15;
    texture3d<float, access::sample> global4 = __ArgumentBuffer_0.global4;
    device array<float, 1>& global17 = __ArgumentBuffer_0.global17;
    const constant __type0_Packed& global0 = __ArgumentBuffer_0.global0;
    unsigned __global3_ArrayLength = __ArgumentBuffer_0.__global3_ArrayLength;
    const device array<type1, 1>& global3 = __ArgumentBuffer_0.global3;
    sampler global7 = __ArgumentBuffer_0.global7;
    unsigned local140 = __wgslFtoi<unsigned>(global0.field30);
    if (((parameter76.x >= local140) || (parameter76.y >= local140))) {
        return;
    }
    unsigned local141 = (parameter76.x + (local140 * parameter76.y));
    global12 = vec<float, 3>(1., 1., 1.);
    global14 = false;
    if (false) {
        array<vec<float, 3>, 2> local142 = function31(parameter76.xy, vec<float, 2>(0., 0.), vec<float, 2>(0., 0.), global0);
        vec<float, 3> local143 { };
        if ((global0.field34 > 0.)) {
            local143 = function30(local142[0], local142[1], false, 4, global0, global3, __global3_ArrayLength, global5, global7, global4, global15, global14, global12, global13, global6).field50;
        } else {
            local143 = (local142[0] + (local142[1] * function20(local142[0], local142[1], global0, global3, __global3_ArrayLength).field43));
        }
        global17[__wgslMin(local141, (__wgslDiv(__global17_ArrayLength, 4u) - 1u))] = min(function21(local143, global0).field56, 10000.);
        return;
    }
    unsigned local144 = __wgslMod(__wgslFtoi<unsigned>(global0.field38), 4u);
    vec<unsigned, 2> local145 = ((parameter76.xy * 2u) + vec<unsigned, 2>((local144 & 1u), (local144 >> 1u)));
    if (any((local145 >= vec<unsigned, 2>(local140)))) {
        return;
    }
    float local146 = (float((((local145.x & 3u) * 4u) + __wgslMod((((local145.y & 3u) * 7u) + ((local145.x & 3u) * 2u)), 4u))) + 0.5);
    float local147 = ((local146 + (global0.field38 * 16.)) * 2.3999600410461426);
    vec<float, 2> local148 = (fract((global0.field38 * vec<float, 2>(0.7548999786376953, 0.5698000192642212))) - 0.5);
    array<vec<float, 3>, 2> local149 = function31(local145, (__wgslSqrt((local146 / 16.)) * vec<float, 2>(cos(local147), sin(local147))), local148, global0);
    type4 local150 = function30(local149[0], local149[1], true, 5, global0, global3, __global3_ArrayLength, global5, global7, global4, global15, global14, global12, global13, global6);
    if ((local150.field53 == -2)) {
        return;
    }
    type5 local151 = function21(local150.field50, global0);
    if ((any((local151.field55 <= vec<float, 2>(0., 0.))) || any((local151.field55 >= vec<float, 2>(1., 1.))))) {
        return;
    }
    vec<float, 2> local152 = ((local151.field55 * global0.field30) - 0.5);
    vec<float, 2> local153 = floor(local152);
    vec<float, 2> local154 = (local152 - local153);
    vec<unsigned, 2> local155 = __wgslFtoi<vec<unsigned, 2>>((local151.field55 * global0.field30));
    unsigned local156 = (local155.x + (local140 * local155.y));
    float local157 = (((4. * global0.field26) / global0.field30) + 0.0010000000474974513);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local158 = 0; (local158 < 4); local158 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<float, 2> local159 = vec<float, 2>(float((local158 & 1)), float((local158 >> 1u)));
        vec<float, 2> local160 = mix((1. - local154), local154, local159);
        vec<float, 3> local161 = ((global12 * local160.x) * local160.y);
        if ((local151.field56 <= (global17[__wgslMin(local156, (__wgslDiv(__global17_ArrayLength, 4u) - 1u))] + local157))) {
            function32(__wgslFtoi<vec<int, 2>>((local153 + local159)), 0u, local161, global0, global16, __global16_ArrayLength);
        }
        if ((local151.field56 > (global17[__wgslMin((local156 + ((4u * local140) * local140)), (__wgslDiv(__global17_ArrayLength, 4u) - 1u))] + ((48. * global0.field26) / global0.field30)))) {
            function32(__wgslFtoi<vec<int, 2>>((local153 + local159)), 1u, local161, global0, global16, __global16_ArrayLength);
        }
    }}}
}

