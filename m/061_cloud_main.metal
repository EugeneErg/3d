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
    type3 field69;
    type3 field70;
    type3 field71;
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
    device array<atomic_int, 1>& global53 [[id(1)]];
    device array<vec<float, 4>, 1>& global47 [[id(2)]];
    device array<type6, 1>& global72 [[id(3)]];
    device array<float, 1>& global49 [[id(4)]];
    unsigned __global53_ArrayLength [[id(5)]];
    unsigned __global47_ArrayLength [[id(6)]];
    unsigned __global72_ArrayLength [[id(7)]];
    unsigned __global49_ArrayLength [[id(8)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global38) == 1920);

static_assert(sizeof(__ArgumentBufferT_0_0::global53) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global47) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global72) == 144);

static_assert(sizeof(__ArgumentBufferT_0_0::global49) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global53_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global47_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global72_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global49_ArrayLength) == 4);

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
 [[clang::always_inline]] static auto __wgslMulInt(T lhs, U rhs)
 {
 using V = decltype(lhs * rhs); return as_type<V>(make_unsigned_t<V>(lhs) * make_unsigned_t<V>(rhs)); }
template<typename T>
 [[clang::always_inline]] static T __wgslNegateInt(T value)
 {
 return as_type<T>(make_unsigned_t<T>(0) - make_unsigned_t<T>(value)); }
template <typename T> T __wgslLog(T value) { if constexpr(__wgslMetalAppleGPUFamily < 9) { 
 volatile auto result = log(select(value, T(0), value < T(0) || value > T(numeric_limits<T>::infinity()))); return result; } else { 
 return log(select(value, T(0), value < T(0) || value > T(numeric_limits<T>::infinity()))); }
 }unsigned function0(vec<unsigned, 3> parameter0, const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local0 = (__unpack(global38.field20) + 1u);
    return (parameter0.x + (local0.x * (parameter0.y + (local0.y * parameter0.z))));
}

float function28(unsigned parameter46, const constant __type1_Packed& global38)
{
    return global38.field49[__wgslMin(__wgslDiv(parameter46, 4u), (2u - 1u))][__wgslMin(__wgslMod(parameter46, 4u), (4u - 1u))];
}

float function22(unsigned parameter35, float parameter36, const constant __type1_Packed& global38)
{
    type0 local27 = global38.field48[__wgslMin(parameter35, (8u - 1u))];
    return (((local27.field4 + (local27.field7 * (local27.field3 - local27.field2))) + local27.field5) + (local27.field8 * (parameter36 - local27.field3)));
}

type3 function31(float parameter48, const constant __type1_Packed& global38)
{
    type3 local54 { };
    float local55 = ((((((global38.field31 * 101325.) * global38.field24) * global38.field24) * global38.field24) * parameter48) / (8.314000129699707 * global38.field39));
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local56 = 0u; (local56 < global38.field33); local56++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local54.field54[__wgslMin(unsigned(local56), (8u - 1u))] = ((local55 * function28(local56, global38)) * global38.field48[__wgslMin(unsigned(local56), (8u - 1u))].field1);
        local54.field55 = (local54.field55 + (local54.field54[__wgslMin(unsigned(local56), (8u - 1u))] * function22(local56, global38.field39, global38)));
    }}}
    return local54;
}

float function65(const constant __type1_Packed& global38)
{
    return (global38.field32 / 134217728.);
}

float function67(unsigned parameter123, const constant __type1_Packed& global38)
{
    return select(function65(global38), global38.field43, (parameter123 == 8u));
}

float function7(float parameter8, unsigned parameter9)
{
    unsigned local7 = (((as_type<unsigned>(parameter8) ^ (parameter9 * 2654435761u)) * 747796405u) + 2891336453u);
    unsigned local8 = (((local7 >> ((local7 >> 28u) + 4u)) ^ local7) * 277803737u);
    return (float((((local8 >> 22u) ^ local8) >> 16u)) / 65536.);
}

int function68(float parameter124, unsigned parameter125, const constant __type1_Packed& global38)
{
    return __wgslFtoi<int>(floor((clamp(parameter124, -1000000000., 1000000000.) + function7(parameter124, (parameter125 ^ as_type<unsigned>(global38.field37))))));
}

void function69(unsigned parameter126, unsigned parameter127, unsigned parameter128, int parameter129, device array<atomic_int, 1>& global53, unsigned __global53_ArrayLength)
{
    atomic_fetch_add_explicit((&global53[__wgslMin((((parameter126 * 72u) + parameter127) + parameter128), (__wgslDiv(__global53_ArrayLength, 4u) - 1u))]), parameter129, memory_order_relaxed);
    atomic_fetch_or_explicit((&global53[__wgslMin(((parameter126 * 72u) + 51u), (__wgslDiv(__global53_ArrayLength, 4u) - 1u))]), select(1, 3, (parameter127 == 9u)), memory_order_relaxed);
}

unsigned function66(const constant __type1_Packed& global38)
{
    return function0(__unpack(global38.field20), global38);
}

void function71(unsigned parameter136, int parameter137, const constant __type1_Packed& global38, device array<atomic_int, 1>& global53, unsigned __global53_ArrayLength)
{
    unsigned local133 = function66(global38);
    int local134 = (parameter137 >> 10u);
    function69(local133, 0u, parameter136, __wgslSubInt(parameter137, (local134 << 10u)), global53, __global53_ArrayLength);
    function69(local133, 9u, parameter136, local134, global53, __global53_ArrayLength);
}

void function72(unsigned parameter138, unsigned parameter139, unsigned parameter140, float parameter141, const constant __type1_Packed& global38, device array<atomic_int, 1>& global53, unsigned __global53_ArrayLength)
{
    int local135 = function68(((parameter141 / function67(parameter140, global38)) / 32.), ((parameter138 * 17u) + parameter140), global38);
    if ((local135 == 0)) {
        return;
    }
    function69(parameter138, parameter139, parameter140, __wgslMulInt(__wgslNegateInt(local135), 32), global53, __global53_ArrayLength);
    function71(parameter140, local135, global38, global53, __global53_ArrayLength);
}

float function20(const constant __type1_Packed& global38)
{
    return ((global38.field30 * global38.field24) / global38.field23);
}

float function21(float parameter34, const constant __type1_Packed& global38)
{
    return max(((global38.field31 * 101325.) + (parameter34 * function20(global38))), 0.);
}

float function25(thread type3* parameter40, const constant __type1_Packed& global38)
{
    float local31 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local32 = 0u; (local32 < global38.field33); local32++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local31 = (local31 + (max((*parameter40).field54[__wgslMin(unsigned(local32), (8u - 1u))], 0.) / global38.field48[__wgslMin(unsigned(local32), (8u - 1u))].field1));
    }}}
    return local31;
}

float function24(thread type3* parameter39, const constant __type1_Packed& global38)
{
    float local29 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local30 = 0u; (local30 < global38.field33); local30++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local29 = (local29 + (*parameter39).field54[__wgslMin(unsigned(local30), (8u - 1u))]);
    }}}
    return local29;
}

float function27(thread type3* parameter44, thread type3* parameter45, const constant __type1_Packed& global38)
{
    float local34 = (*parameter44).field55;
    float local35 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local36 = 0u; (local36 < global38.field33); local36++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        type0 local37 = global38.field48[__wgslMin(unsigned(local36), (8u - 1u))];
        float local38 = max((*parameter44).field54[__wgslMin(unsigned(local36), (8u - 1u))], 0.);
        float local39 = max((*parameter45).field54[__wgslMin(unsigned(local36), (8u - 1u))], 0.);
        local34 = (local34 - ((local38 * function22(local36, 0., global38)) + (local39 * (local37.field4 - (local37.field7 * local37.field2)))));
        local35 = (local35 + ((local38 * local37.field8) + (local39 * local37.field7)));
    }}}
    return select(global38.field39, clamp((local34 / max(local35, 9.999999682655225e-21)), 1., 4000.), (local35 > global38.field43));
}

float function40(unsigned parameter64, float parameter65, const constant __type1_Packed& global38)
{
    type0 local70 = global38.field48[__wgslMin(parameter64, (8u - 1u))];
    float local71 = (local70.field8 - local70.field7);
    float local72 = (((local70.field5 - (local71 * local70.field3)) * ((1. / local70.field3) - (1. / parameter65))) + (local71 * __wgslLog((parameter65 / local70.field3))));
    return ((local70.field16 * 101325.) * exp(clamp(((local70.field1 / 8.314000129699707) * local72), -60., 12.)));
}

float function76(unsigned parameter150, float parameter151, float parameter152, float parameter153, const constant __type1_Packed& global38)
{
    float local136 = (function40(parameter150, parameter151, global38) / max(parameter153, 1.));
    return select((((local136 / (1. - local136)) * parameter152) * global38.field48[__wgslMin(parameter150, (8u - 1u))].field1), 1000000000., (local136 >= 0.9990000128746033));
}

float function70(unsigned parameter130, unsigned parameter131, unsigned parameter132, unsigned parameter133, unsigned parameter134, float parameter135, const constant __type1_Packed& global38, device array<atomic_int, 1>& global53, unsigned __global53_ArrayLength)
{
    float local131 = function67(parameter134, global38);
    int local132 = function68((parameter135 / local131), (((parameter130 * 31u) + parameter134) + parameter132), global38);
    if ((local132 == 0)) {
        return 0.;
    }
    function69(parameter130, parameter131, parameter134, __wgslNegateInt(local132), global53, __global53_ArrayLength);
    function69(parameter132, parameter133, parameter134, local132, global53, __global53_ArrayLength);
    return (float(local132) * local131);
}

vec<float, 3> function8(vec<float, 3> parameter10, const constant __type1_Packed& global38)
{
    vec<float, 3> local9 = __unpack(global38.field22);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local10 = 0; (local10 < 4); local10 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<float, 3> local11 = (global38.field34[__wgslMin(unsigned(local10), (4u - 1u))].xyz - parameter10);
        local9 = (local9 + ((global38.field34[__wgslMin(unsigned(local10), (4u - 1u))].w * local11) / pow((__wgslDot(local11, local11) + 0.0024999999441206455), 1.5)));
    }}}
    return local9;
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

float function43(thread type3* parameter74, float parameter75, const constant __type1_Packed& global38)
{
    float local80 = 0.;
    float local81 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local82 = 0u; (local82 < global38.field33); local82++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        float local83 = max((*parameter74).field54[__wgslMin(unsigned(local82), (8u - 1u))], 0.);
        local80 = (local80 + (local83 * global38.field48[__wgslMin(unsigned(local82), (8u - 1u))].field8));
        local81 = (local81 + (local83 * global38.field48[__wgslMin(unsigned(local82), (8u - 1u))].field11));
    }}}
    return (((0.7099999785423279 * local81) * pow((parameter75 / 300.), 0.8199999928474426)) / max(local80, 1.0000000031710769e-30));
}

vec<unsigned, 3> function1(const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local1 = (__unpack(global38.field20) + 1u);
    return vec<unsigned, 3>(1u, local1.x, (local1.x * local1.y));
}

unsigned function59(vec<unsigned, 3> parameter113, unsigned parameter114, unsigned parameter115, const constant __type1_Packed& global38)
{
    unsigned local127 = __wgslMod(parameter115, 3u);
    unsigned local128 = function1(global38)[__wgslMin(local127, (3u - 1u))];
    if ((parameter115 < 3u)) {
        return select(parameter114, (parameter114 - local128), (parameter113[__wgslMin(local127, (3u - 1u))] > 0u));
    }
    return (parameter114 + local128);
}

bool function2(float parameter1)
{
    return ((parameter1 == 0.) || (parameter1 == 3.));
}

float function73(unsigned parameter142, unsigned parameter143, const constant __type1_Packed& global38, device array<atomic_int, 1>& global53, unsigned __global53_ArrayLength)
{
    return ((float(atomic_load_explicit((&global53[__wgslMin((((parameter142 * 72u) + 0u) + parameter143), (__wgslDiv(__global53_ArrayLength, 4u) - 1u))]), memory_order_relaxed)) * function67(parameter143, global38)) * 32.);
}

[[kernel]]  void function77(vec<unsigned, 3> parameter154 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    unsigned __global49_ArrayLength = __ArgumentBuffer_0.__global49_ArrayLength;
    unsigned __global72_ArrayLength = __ArgumentBuffer_0.__global72_ArrayLength;
    device array<type6, 1>& global72 = __ArgumentBuffer_0.global72;
    unsigned __global47_ArrayLength = __ArgumentBuffer_0.__global47_ArrayLength;
    const constant __type1_Packed& global38 = __ArgumentBuffer_0.global38;
    device array<float, 1>& global49 = __ArgumentBuffer_0.global49;
    unsigned __global53_ArrayLength = __ArgumentBuffer_0.__global53_ArrayLength;
    device array<atomic_int, 1>& global53 = __ArgumentBuffer_0.global53;
    device array<vec<float, 4>, 1>& global47 = __ArgumentBuffer_0.global47;
    if (any((parameter154 >= __unpack(global38.field20)))) {
        return;
    }
    unsigned local137 = function0(parameter154, global38);
    float local138 = global47[__wgslMin(local137, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w;
    if ((local138 == 3.)) {
        type3 local139 = function31(1., global38);
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local140 = 0u; (local140 < global38.field33); local140++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            float local141 = (global72[__wgslMin(local137, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field69.field54[__wgslMin(unsigned(local140), (8u - 1u))] - local139.field54[__wgslMin(unsigned(local140), (8u - 1u))]);
            if ((local141 != 0.)) {
                function72(local137, 18u, local140, local141, global38, global53, __global53_ArrayLength);
            }
        }}}
        function72(local137, 18u, 8u, (global72[__wgslMin(local137, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field69.field55 - local139.field55), global38, global53, __global53_ArrayLength);
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local142 = 0u; (local142 < global38.field33); local142++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            if ((global72[__wgslMin(local137, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field71.field54[__wgslMin(unsigned(local142), (8u - 1u))] != 0.)) {
                function72(local137, 36u, local142, global72[__wgslMin(local137, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field71.field54[__wgslMin(unsigned(local142), (8u - 1u))], global38, global53, __global53_ArrayLength);
            }
        }}}
        return;
    }
    if ((local138 != 0.)) {
        return;
    }
    type3 local143 = global72[__wgslMin(local137, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field69;
    type3 local144 = global72[__wgslMin(local137, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field71;
    float local145 = function21(global49[__wgslMin(local137, (__wgslDiv(__global49_ArrayLength, 4u) - 1u))], global38);
    float local146 = function25((&local143), global38);
    if (((local146 <= 0.) && (function24((&local144), global38) <= 0.))) {
        return;
    }
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local147 = 0u; (local147 < global38.field33); local147++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        float local148 = max(local143.field54[__wgslMin(unsigned(local147), (8u - 1u))], 0.);
        float local149 = max(local144.field54[__wgslMin(unsigned(local147), (8u - 1u))], 0.);
        if (((local148 + local149) <= 0.)) {
            continue;
        }
        float local150 = max((function25((&local143), global38) - (local148 / global38.field48[__wgslMin(unsigned(local147), (8u - 1u))].field1)), 0.);
        float local151 = (local148 - function76(local147, function27((&local143), (&local144), global38), local150, local145, global38));
        if (((local151 <= 0.) && (local149 <= 0.))) {
            continue;
        }
        float local152 = select((-local149), 0., (local151 > 0.));
        float local153 = select(0., local148, (local151 > 0.));
        type3 local154 = local143;
        type3 local155 = local144;
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local156 = 0; (local156 < 16); local156 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            float local157 = (0.5 * (local152 + local153));
            local154.field54[__wgslMin(unsigned(local147), (8u - 1u))] = (local148 - local157);
            local155.field54[__wgslMin(unsigned(local147), (8u - 1u))] = (local149 + local157);
            if (((local148 - local157) > function76(local147, function27((&local154), (&local155), global38), local150, local145, global38))) {
                local152 = local157;
            } else {
                local153 = local157;
            }
        }}}
        float local158 = function70(local137, 18u, local137, 36u, local147, (0.5 * (local152 + local153)), global38, global53, __global53_ArrayLength);
        local143.field54[__wgslMin(unsigned(local147), (8u - 1u))] = (local143.field54[__wgslMin(unsigned(local147), (8u - 1u))] - local158);
        local144.field54[__wgslMin(unsigned(local147), (8u - 1u))] = (local144.field54[__wgslMin(unsigned(local147), (8u - 1u))] + local158);
    }}}
    local144 = global72[__wgslMin(local137, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field71;
    float local159 = function24((&local144), global38);
    if ((local159 <= 0.)) {
        return;
    }
    local143 = global72[__wgslMin(local137, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field69;
    float local160 = function27((&local143), (&local144), global38);
    float local161 = global38.field24;
    vec<float, 3> local162 = function8(((vec<float, 3>(parameter154) + 0.5) * local161), global38);
    float local163 = (local159 / function33((&local144), local160, global38));
    float local164 = pow((local159 / (((((local161 * local161) * local161) * global38.field41) * 4.190000057220459) * local163)), 0.3333300054073334);
    float local165 = ((((0.22220000624656677 * local163) * local164) * local164) / max(function43((&local143), local160, global38), 9.999999974752427e-7));
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local166 = 0u; (local166 < 3u); local166++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        unsigned local167 = function59(parameter154, local137, select(local166, (local166 + 3u), (local162[__wgslMin(unsigned(local166), (3u - 1u))] > 0.)), global38);
        float local168 = min((((abs(local162[__wgslMin(unsigned(local166), (3u - 1u))]) * local165) * global38.field23) / local161), 0.30000001192092896);
        if (((local167 == local137) || (local168 <= 0.))) {
            continue;
        }
        bool local169 = function2(global47[__wgslMin(local167, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w);
        bool local170 = false;
        if (((!local169) && (global47[__wgslMin(local167, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w == 1.))) {
            { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local171 = 0u; (local171 < global38.field33); local171++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
                local170 = (local170 || (function73(local167, local171, global38, global53, __global53_ArrayLength) > 0.));
            }}}
        }
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local172 = 0u; (local172 < global38.field33); local172++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            float local173 = (max(local144.field54[__wgslMin(unsigned(local172), (8u - 1u))], 0.) * local168);
            if ((local173 <= 0.)) {
                continue;
            }
            if (local169) {
                float local174 = function70(local137, 36u, local167, 36u, local172, local173, global38, global53, __global53_ArrayLength);
                function70(local137, 18u, local167, 18u, 8u, (local174 * function23(local172, local160, global38)), global38, global53, __global53_ArrayLength);
            } else {
                unsigned local175 = select(local137, local167, local170);
                unsigned local176 = select(27u, 9u, local170);
                float local177 = function70(local137, 36u, local175, local176, local172, local173, global38, global53, __global53_ArrayLength);
                function70(local137, 18u, local175, local176, 8u, (local177 * function23(local172, local160, global38)), global38, global53, __global53_ArrayLength);
            }
        }}}
    }}}
}

