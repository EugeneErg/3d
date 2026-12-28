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
    device array<vec<float, 4>, 1>& global51 [[id(2)]];
    device array<atomic_int, 1>& global45 [[id(3)]];
    device array<vec<float, 4>, 1>& global47 [[id(4)]];
    device array<type6, 1>& global72 [[id(5)]];
    device array<float, 1>& global49 [[id(6)]];
    device array<vec<float, 4>, 1>& global50 [[id(7)]];
    unsigned __global53_ArrayLength [[id(8)]];
    unsigned __global51_ArrayLength [[id(9)]];
    unsigned __global45_ArrayLength [[id(10)]];
    unsigned __global47_ArrayLength [[id(11)]];
    unsigned __global72_ArrayLength [[id(12)]];
    unsigned __global49_ArrayLength [[id(13)]];
    unsigned __global50_ArrayLength [[id(14)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global38) == 1920);

static_assert(sizeof(__ArgumentBufferT_0_0::global53) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global51) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global45) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global47) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global72) == 144);

static_assert(sizeof(__ArgumentBufferT_0_0::global49) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global50) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::__global53_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global51_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global45_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global47_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global72_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global49_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global50_ArrayLength) == 4);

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

template<typename T>
 [[clang::always_inline]] static T __wgslNegateInt(T value)
 {
 return as_type<T>(make_unsigned_t<T>(0) - make_unsigned_t<T>(value)); }
template <typename T> T __wgslLog(T value) { if constexpr(__wgslMetalAppleGPUFamily < 9) { 
 volatile auto result = log(select(value, T(0), value < T(0) || value > T(numeric_limits<T>::infinity()))); return result; } else { 
 return log(select(value, T(0), value < T(0) || value > T(numeric_limits<T>::infinity()))); }
 }template <typename T> T __wgslSqrt(T value) { return sqrt(select(value, T(0), value < T(0) || value > T(numeric_limits<T>::infinity()))); }template<typename T, typename U>
 [[clang::always_inline]] static auto __wgslSubInt(T lhs, U rhs)
 {
 using V = decltype(lhs - rhs); return as_type<V>(make_unsigned_t<V>(lhs) - make_unsigned_t<V>(rhs)); }
template<typename T, typename U>
 [[clang::always_inline]] static auto __wgslMulInt(T lhs, U rhs)
 {
 using V = decltype(lhs * rhs); return as_type<V>(make_unsigned_t<V>(lhs) * make_unsigned_t<V>(rhs)); }
unsigned function0(vec<unsigned, 3> parameter0, const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local0 = (__unpack(global38.field20) + 1u);
    return (parameter0.x + (local0.x * (parameter0.y + (local0.y * parameter0.z))));
}

float function25(thread type3* parameter40, const constant __type1_Packed& global38)
{
    float local31 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local32 = 0u; (local32 < global38.field33); local32++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local31 = (local31 + (max((*parameter40).field54[__wgslMin(unsigned(local32), (8u - 1u))], 0.) / global38.field48[__wgslMin(unsigned(local32), (8u - 1u))].field1));
    }}}
    return local31;
}

int function56(unsigned parameter110, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength)
{
    return atomic_load_explicit((&global45[__wgslMin(((parameter110 * 24u) + 0u), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), memory_order_relaxed);
}

float function20(const constant __type1_Packed& global38)
{
    return ((global38.field30 * global38.field24) / global38.field23);
}

float function21(float parameter34, const constant __type1_Packed& global38)
{
    return max(((global38.field31 * 101325.) + (parameter34 * function20(global38))), 0.);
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

float function24(thread type3* parameter39, const constant __type1_Packed& global38)
{
    float local29 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local30 = 0u; (local30 < global38.field33); local30++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local29 = (local29 + (*parameter39).field54[__wgslMin(unsigned(local30), (8u - 1u))]);
    }}}
    return local29;
}

array<float, 8> function47(thread type3* parameter86, const constant __type1_Packed& global38)
{
    array<float, 8> local96 { };
    float local97 = max(function25(parameter86, global38), 1.0000000031710769e-30);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local98 = 0u; (local98 < global38.field33); local98++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local96[__wgslMin(unsigned(local98), (8u - 1u))] = ((max((*parameter86).field54[__wgslMin(unsigned(local98), (8u - 1u))], 0.) / global38.field48[__wgslMin(unsigned(local98), (8u - 1u))].field1) / local97);
    }}}
    return local96;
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

bool function76(unsigned parameter150, device array<vec<float, 4>, 1>& global47, unsigned __global47_ArrayLength, device array<vec<float, 4>, 1>& global50, unsigned __global50_ArrayLength)
{
    return ((global47[__wgslMin(parameter150, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w == 2.) && (global50[__wgslMin(parameter150, (__wgslDiv(__global50_ArrayLength, 16u) - 1u))].x == 1.));
}

float function42(float parameter68, float parameter69, float parameter70, float parameter71, float parameter72, float parameter73, const constant __type1_Packed& global38)
{
    float local77 = (parameter72 * pow(((0.5 * (parameter68 + parameter69)) / 300.), 0.8199999928474426));
    float local78 = (local77 / max((parameter70 * parameter71), 0.009999999776482582));
    float local79 = ((parameter73 * abs((parameter68 - parameter69))) / ((((0.5 * (parameter68 + parameter69)) * 0.7099999785423279) * local78) * local78));
    return max(((2. * local77) / global38.field24), ((0.15000000596046448 * local77) * pow(local79, 0.3333300054073334)));
}

vec<float, 2> function81(unsigned parameter159, float parameter160, float parameter161, const constant __type1_Packed& global38, device array<type6, 1>& global72, unsigned __global72_ArrayLength, device array<float, 1>& global49, unsigned __global49_ArrayLength, device array<vec<float, 4>, 1>& global51, unsigned __global51_ArrayLength)
{
    type3 local143 = global72[__wgslMin(parameter159, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field69;
    float local144 = max(function24((&local143), global38), 9.999999682655225e-21);
    float local145 = 0.;
    float local146 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local147 = 0u; (local147 < global38.field33); local147++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        float local148 = (max(local143.field54[__wgslMin(unsigned(local147), (8u - 1u))], 0.) / local144);
        local145 = (local145 + (local148 * global38.field48[__wgslMin(unsigned(local147), (8u - 1u))].field8));
        local146 = (local146 + (local148 * global38.field48[__wgslMin(unsigned(local147), (8u - 1u))].field11));
    }}}
    float local149 = (((local144 * function21(global49[__wgslMin(parameter159, (__wgslDiv(__global49_ArrayLength, 4u) - 1u))], global38)) / 101325.) / max((((global51[__wgslMin(parameter159, (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].y * global38.field24) * global38.field24) * global38.field24), 9.999999682655225e-21));
    if (((global51[__wgslMin(parameter159, (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].y < 0.0010000000474974513) || (local145 <= 0.))) {
        return vec<float, 2>(0., 0.);
    }
    float local150 = function42(parameter160, global51[__wgslMin(parameter159, (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].x, local149, local145, local146, parameter161, global38);
    float local151 = (((0.15000000596046448 * local144) * local145) / (global38.field24 * global38.field24));
    return vec<float, 2>(min(local150, (local151 / global38.field46)), (min(local150, (local151 / global38.field40)) / max((local149 * local145), 0.00009999999747378752)));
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

void function79(unsigned parameter153, unsigned parameter154, unsigned parameter155, unsigned parameter156, float parameter157, const constant __type1_Packed& global38, device array<atomic_int, 1>& global53, unsigned __global53_ArrayLength)
{
    function70(parameter153, parameter154, parameter155, parameter156, 8u, parameter157, global38, global53, __global53_ArrayLength);
}

float function40(unsigned parameter64, float parameter65, const constant __type1_Packed& global38)
{
    type0 local70 = global38.field48[__wgslMin(parameter64, (8u - 1u))];
    float local71 = (local70.field8 - local70.field7);
    float local72 = (((local70.field5 - (local71 * local70.field3)) * ((1. / local70.field3) - (1. / parameter65))) + (local71 * __wgslLog((parameter65 / local70.field3))));
    return ((local70.field16 * 101325.) * exp(clamp(((local70.field1 / 8.314000129699707) * local72), -60., 12.)));
}

float function44(unsigned parameter76, float parameter77, float parameter78, float parameter79, float parameter80, float parameter81, const constant __type1_Packed& global38)
{
    float local84 = (parameter80 * function40(parameter76, parameter77, global38));
    float local85 = (parameter78 * parameter79);
    float local86 = global38.field48[__wgslMin(parameter76, (8u - 1u))].field1;
    float local87 = 0.;
    if ((parameter78 > 1.)) {
        local87 = ((((parameter81 * parameter78) * local86) / (8.314000129699707 * parameter77)) * __wgslLog((max((parameter78 - local85), (0.019999999552965164 * parameter78)) / max((parameter78 - local84), (0.019999999552965164 * parameter78)))));
    }
    if ((local84 > parameter78)) {
        local87 = (local87 + ((0.03999999910593033 * (local84 - parameter78)) * __wgslSqrt((local86 / (52.23686218261719 * parameter77)))));
    }
    return local87;
}

float function22(unsigned parameter35, float parameter36, const constant __type1_Packed& global38)
{
    type0 local27 = global38.field48[__wgslMin(parameter35, (8u - 1u))];
    return (((local27.field4 + (local27.field7 * (local27.field3 - local27.field2))) + local27.field5) + (local27.field8 * (parameter36 - local27.field3)));
}

float function23(unsigned parameter37, float parameter38, const constant __type1_Packed& global38)
{
    type0 local28 = global38.field48[__wgslMin(parameter37, (8u - 1u))];
    return select((local28.field4 + (local28.field7 * (parameter38 - local28.field2))), (local28.field6 * (parameter38 - local28.field2)), (parameter38 < local28.field2));
}

void function82(vec<unsigned, 3> parameter162, unsigned parameter163, const constant __type1_Packed& global38, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength, device array<vec<float, 4>, 1>& global47, unsigned __global47_ArrayLength, device array<vec<float, 4>, 1>& global50, unsigned __global50_ArrayLength, device array<type6, 1>& global72, unsigned __global72_ArrayLength, device array<float, 1>& global49, unsigned __global49_ArrayLength, device array<vec<float, 4>, 1>& global51, unsigned __global51_ArrayLength, device array<atomic_int, 1>& global53, unsigned __global53_ArrayLength)
{
    type3 local152 = global72[__wgslMin(parameter163, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field69;
    float local153 = function25((&local152), global38);
    float local154 = (global38.field24 * global38.field24);
    if (((local153 <= 0.) || (function56(parameter163, global45, __global45_ArrayLength) < 0))) {
        return;
    }
    float local155 = function21(global49[__wgslMin(parameter163, (__wgslDiv(__global49_ArrayLength, 4u) - 1u))], global38);
    float local156 = length(function8(((vec<float, 3>(parameter162) + 0.5) * global38.field24), global38));
    type3 local157 = global72[__wgslMin(parameter163, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field70;
    bool local158 = (function24((&local157), global38) > 0.);
    array<float, 8> local159 = function47((&local157), global38);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local160 = 0u; (local160 < 6u); local160++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        unsigned local161 = function59(parameter162, parameter163, local160, global38);
        if (((local161 == parameter163) || (!function76(local161, global47, __global47_ArrayLength, global50, __global50_ArrayLength)))) {
            continue;
        }
        float local162 = global51[__wgslMin(local161, (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].x;
        vec<float, 2> local163 = function81(parameter163, local162, local156, global38, global72, __global72_ArrayLength, global49, __global49_ArrayLength, global51, __global51_ArrayLength);
        function79(local161, 18u, parameter163, 18u, (((local163.x * (local162 - global51[__wgslMin(parameter163, (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].x)) * local154) * global38.field46), global38, global53, __global53_ArrayLength);
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local164 = 0u; (local164 < global38.field33); local164++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            float local165 = max(local152.field54[__wgslMin(unsigned(local164), (8u - 1u))], 0.);
            float local166 = max(local157.field54[__wgslMin(unsigned(local164), (8u - 1u))], 0.);
            if (((local165 + local166) <= 0.)) {
                continue;
            }
            float local167 = ((local165 / global38.field48[__wgslMin(unsigned(local164), (8u - 1u))].field1) / local153);
            float local168 = select(1., local159[__wgslMin(unsigned(local164), (8u - 1u))], (local158 && (local159[__wgslMin(unsigned(local164), (8u - 1u))] > 0.)));
            float local169 = clamp(((function44(local164, local162, local155, local167, local168, local163.y, global38) * local154) * global38.field40), (-0.029999999329447746 * local165), (local166 / 6.));
            float local170 = function70(parameter163, 27u, parameter163, 18u, local164, local169, global38, global53, __global53_ArrayLength);
            if ((local170 == 0.)) {
                continue;
            }
            float local171 = (local170 * function22(local164, select(global51[__wgslMin(parameter163, (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].x, local162, (local170 > 0.)), global38));
            float local172 = (local170 * function23(local164, max(local162, global38.field48[__wgslMin(unsigned(local164), (8u - 1u))].field2), global38));
            function79(parameter163, 27u, parameter163, 18u, local172, global38, global53, __global53_ArrayLength);
            function79(local161, 18u, parameter163, 18u, (local171 - local172), global38, global53, __global53_ArrayLength);
        }}}
    }}}
}

float function73(unsigned parameter142, unsigned parameter143, const constant __type1_Packed& global38, device array<atomic_int, 1>& global53, unsigned __global53_ArrayLength)
{
    return ((float(atomic_load_explicit((&global53[__wgslMin((((parameter142 * 72u) + 0u) + parameter143), (__wgslDiv(__global53_ArrayLength, 4u) - 1u))]), memory_order_relaxed)) * function67(parameter143, global38)) * 32.);
}

type3 function77(unsigned parameter151, const constant __type1_Packed& global38, device array<atomic_int, 1>& global53, unsigned __global53_ArrayLength)
{
    type3 local136 { };
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local137 = 0u; (local137 < global38.field33); local137++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local136.field54[__wgslMin(unsigned(local137), (8u - 1u))] = function73(parameter151, local137, global38, global53, __global53_ArrayLength);
    }}}
    local136.field55 = function73(parameter151, 8u, global38, global53, __global53_ArrayLength);
    return local136;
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

bool function84(unsigned parameter166, const constant __type1_Packed& global38, device array<atomic_int, 1>& global53, unsigned __global53_ArrayLength, device array<vec<float, 4>, 1>& global47, unsigned __global47_ArrayLength)
{
    if ((global47[__wgslMin(parameter166, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w != 0.)) {
        return false;
    }
    type3 local180 = function77(parameter166, global38, global53, __global53_ArrayLength);
    return ((function24((&local180), global38) > ((0.009999999776482582 * global38.field32) / global38.field25)) && (function34((&local180), function30((&local180), global38), global38) > 0.));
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

float function80(unsigned parameter158, const constant __type1_Packed& global38, device array<type6, 1>& global72, unsigned __global72_ArrayLength)
{
    float local139 = 0.;
    float local140 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local141 = 0u; (local141 < global38.field33); local141++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        float local142 = global72[__wgslMin(parameter158, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field69.field54[__wgslMin(unsigned(local141), (8u - 1u))];
        local139 = (local139 + (local142 * global38.field48[__wgslMin(unsigned(local141), (8u - 1u))].field9));
        local140 = (local140 + local142);
    }}}
    return max((local139 / max(local140, 9.999999682655225e-21)), 0.00009999999747378752);
}

float function51(float parameter97, float parameter98, float parameter99)
{
    return (1. / ((1. / parameter97) + ((0.5 * parameter99) / parameter98)));
}

bool function78(unsigned parameter152, const constant __type1_Packed& global38, device array<atomic_int, 1>& global53, unsigned __global53_ArrayLength, device array<vec<float, 4>, 1>& global47, unsigned __global47_ArrayLength)
{
    if ((global47[__wgslMin(parameter152, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w != 1.)) {
        return false;
    }
    type3 local138 = function77(parameter152, global38, global53, __global53_ArrayLength);
    return (function24((&local138), global38) > ((0.009999999776482582 * global38.field32) / global38.field25));
}

void function75(unsigned parameter146, unsigned parameter147, bool parameter148, int parameter149, device array<atomic_int, 1>& global53, unsigned __global53_ArrayLength)
{
    atomic_fetch_add_explicit((&global53[__wgslMin(((parameter146 * 72u) + select(17u, (45u + parameter147), parameter148)), (__wgslDiv(__global53_ArrayLength, 4u) - 1u))]), parameter149, memory_order_relaxed);
    atomic_fetch_or_explicit((&global53[__wgslMin(((parameter146 * 72u) + 51u), (__wgslDiv(__global53_ArrayLength, 4u) - 1u))]), 3, memory_order_relaxed);
}

void function85(vec<unsigned, 3> parameter167, unsigned parameter168, const constant __type1_Packed& global38, device array<atomic_int, 1>& global53, unsigned __global53_ArrayLength, device array<vec<float, 4>, 1>& global47, unsigned __global47_ArrayLength, device array<vec<float, 4>, 1>& global50, unsigned __global50_ArrayLength, device array<type6, 1>& global72, unsigned __global72_ArrayLength, device array<vec<float, 4>, 1>& global51, unsigned __global51_ArrayLength)
{
    if (((global38.field38 == 0.) || (!function84(parameter168, global38, global53, __global53_ArrayLength, global47, __global47_ArrayLength)))) {
        return;
    }
    float local181 = global38.field24;
    type3 local182 = function77(parameter168, global38, global53, __global53_ArrayLength);
    float local183 = function30((&local182), global38);
    type4 local184 = function46((&local182), local183, global38);
    float local185 = min((function33((&local182), local183, global38) / ((local181 * local181) * local181)), 1.);
    float local186 = ((function24((&local182), global38) * local184.field61) / (8. * global38.field46));
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local187 = 0u; (local187 < 6u); local187++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        unsigned local188 = function59(parameter167, parameter168, local187, global38);
        if ((local188 == parameter168)) {
            continue;
        }
        float local189 = 0.;
        float local190 = 0.;
        bool local191 = function76(local188, global47, __global47_ArrayLength, global50, __global50_ArrayLength);
        if (local191) {
            local190 = global51[__wgslMin(local188, (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].x;
            local189 = function51(((2. * local184.field60) / local181), function80(local188, global38, global72, __global72_ArrayLength), global50[__wgslMin(local188, (__wgslDiv(__global50_ArrayLength, 16u) - 1u))].w);
        } else if ((function78(local188, global38, global53, __global53_ArrayLength, global47, __global47_ArrayLength) || ((local187 > 2u) && function84(local188, global38, global53, __global53_ArrayLength, global47, __global47_ArrayLength)))) {
            type3 local192 = function77(local188, global38, global53, __global53_ArrayLength);
            local190 = function30((&local192), global38);
            local189 = ((2. / local181) / ((1. / local184.field60) + (1. / function46((&local192), local190, global38).field60)));
        }
        if ((local189 == 0.)) {
            continue;
        }
        int local193 = function68((((min((((local189 * local181) * local181) * local185), local186) * (local190 - local183)) * global38.field46) / global38.field43), (parameter168 + local188), global38);
        function75(parameter168, local187, true, local193, global53, __global53_ArrayLength);
        if (local191) {
            function69(local188, 18u, 8u, __wgslNegateInt(local193), global53, __global53_ArrayLength);
        } else {
            function75(local188, __wgslMod((local187 + 3u), 6u), true, __wgslNegateInt(local193), global53, __global53_ArrayLength);
        }
    }}}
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

void function83(vec<unsigned, 3> parameter164, unsigned parameter165, const constant __type1_Packed& global38, device array<type6, 1>& global72, unsigned __global72_ArrayLength, device array<atomic_int, 1>& global53, unsigned __global53_ArrayLength, device array<vec<float, 4>, 1>& global47, unsigned __global47_ArrayLength, device array<vec<float, 4>, 1>& global50, unsigned __global50_ArrayLength, device array<vec<float, 4>, 1>& global51, unsigned __global51_ArrayLength)
{
    float local173 = global38.field24;
    float local174 = function80(parameter165, global38, global72, __global72_ArrayLength);
    float local175 = global50[__wgslMin(parameter165, (__wgslDiv(__global50_ArrayLength, 16u) - 1u))].w;
    if ((global50[__wgslMin(parameter165, (__wgslDiv(__global50_ArrayLength, 16u) - 1u))].y > 0.)) {
        function72(parameter165, 18u, 8u, ((((-global50[__wgslMin(parameter165, (__wgslDiv(__global50_ArrayLength, 16u) - 1u))].y) * local173) * local173) * global38.field46), global38, global53, __global53_ArrayLength);
    }
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local176 = 0u; (local176 < 6u); local176++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        unsigned local177 = function59(parameter164, parameter165, local176, global38);
        bool local178 = ((local177 == parameter165) || ((local176 > 2u) && ((parameter164[__wgslMin((local176 - 3u), (3u - 1u))] + 1u) >= global38.field20[__wgslMin((local176 - 3u), (3u - 1u))])));
        if (local178) {
            function72(parameter165, 18u, 8u, ((((select(0., 10., (global38.field31 > 0.)) * (global51[__wgslMin(parameter165, (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].x - global38.field39)) * local173) * local173) * global38.field46), global38, global53, __global53_ArrayLength);
        } else if (((local176 > 2u) && function76(local177, global47, __global47_ArrayLength, global50, __global50_ArrayLength))) {
            float local179 = (2. / ((1. / (local174 * local175)) + (1. / (function80(local177, global38, global72, __global72_ArrayLength) * global50[__wgslMin(local177, (__wgslDiv(__global50_ArrayLength, 16u) - 1u))].w))));
            function79(parameter165, 18u, local177, 18u, ((local179 * (global51[__wgslMin(parameter165, (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].x - global51[__wgslMin(local177, (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].x)) * global38.field46), global38, global53, __global53_ArrayLength);
        }
    }}}
}

array<float, 8> function48(thread type3* parameter87, float parameter88, const constant __type1_Packed& global38)
{
    type3 local99 = (*parameter87);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local100 = 0u; (local100 < global38.field33); local100++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local99.field54[__wgslMin(unsigned(local100), (8u - 1u))] = (local99.field54[__wgslMin(unsigned(local100), (8u - 1u))] * (1. - function32(parameter87, local100, parameter88, global38)));
    }}}
    return function47((&local99), global38);
}

float function39(unsigned parameter62, float parameter63, const constant __type1_Packed& global38)
{
    return max((function22(parameter62, parameter63, global38) - function23(parameter62, max(parameter63, global38.field48[__wgslMin(parameter62, (8u - 1u))].field2), global38)), 0.);
}

float function41(unsigned parameter66, float parameter67, const constant __type1_Packed& global38)
{
    type0 local73 = global38.field48[__wgslMin(parameter66, (8u - 1u))];
    if ((local73.field16 <= 0.)) {
        return 5000.;
    }
    float local74 = __wgslLog((max(parameter67, 50.) / (local73.field16 * 101325.)));
    float local75 = (1. / max(((1. / local73.field3) - ((8.314000129699707 * local74) / (local73.field1 * local73.field5))), 0.00019999999494757503));
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local76 = 0; (local76 < 3); local76 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local75 = (local75 - (((((__wgslLog((function40(parameter66, local75, global38) / (local73.field16 * 101325.))) - local74) * 8.314000129699707) * local75) * local75) / (local73.field1 * max(function39(parameter66, local75, global38), 1.))));
    }}}
    return local75;
}

type5 function49(thread array<float, 8>* parameter89, float parameter90, const constant __type1_Packed& global38)
{
    type5 local101 { };
    float local102 = 0.;
    float local103 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local104 = 0u; (local104 < global38.field33); local104++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        if (((*parameter89)[__wgslMin(unsigned(local104), (8u - 1u))] > 9.999999974752427e-7)) {
            local102 = (local102 + ((*parameter89)[__wgslMin(unsigned(local104), (8u - 1u))] * function41(local104, parameter90, global38)));
            local103 = (local103 + (*parameter89)[__wgslMin(unsigned(local104), (8u - 1u))]);
        }
    }}}
    local102 = (local102 / max(local103, 9.999999974752427e-7));
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local105 = 0; (local105 < 5); local105 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        float local106 = 0.;
        float local107 = 0.;
        local101.field66 = 0.;
        local101.field67 = 0.;
        float local108 = 0.;
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local109 = 0u; (local109 < global38.field33); local109++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            if (((*parameter89)[__wgslMin(unsigned(local109), (8u - 1u))] <= 9.999999974752427e-7)) {
                local101.field68[__wgslMin(unsigned(local109), (8u - 1u))] = 0.;
                continue;
            }
            float local110 = ((*parameter89)[__wgslMin(unsigned(local109), (8u - 1u))] * function40(local109, local102, global38));
            float local111 = function39(local109, local102, global38);
            float local112 = global38.field48[__wgslMin(unsigned(local109), (8u - 1u))].field1;
            local106 = (local106 + local110);
            local107 = (local107 + (((local110 * local111) * local112) / ((8.314000129699707 * local102) * local102)));
            local101.field68[__wgslMin(unsigned(local109), (8u - 1u))] = (local110 * local112);
            local101.field67 = (local101.field67 + ((local110 * local112) * local111));
            local108 = (local108 + (local110 * local112));
        }}}
        if ((local108 <= 0.)) {
            local101.field65 = 5000.;
            local101.field66 = 1.;
            local101.field67 = 1000000000.;
            return local101;
        }
        local101.field66 = (local108 / local106);
        local101.field67 = (local101.field67 / local108);
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local113 = 0u; (local113 < global38.field33); local113++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            local101.field68[__wgslMin(unsigned(local113), (8u - 1u))] = (local101.field68[__wgslMin(unsigned(local113), (8u - 1u))] / local108);
        }}}
        if ((((local103 - 9.999999974752427e-7) <= 0.) || (abs((local106 - max(parameter90, 50.))) < (0.00009999999747378752 * local106)))) {
            break;
        }
        local102 = clamp((local102 - ((__wgslLog((local106 / max(parameter90, 50.))) * local106) / local107)), (0.5 * local102), (2. * local102));
    }}}
    local101.field65 = local102;
    return local101;
}

float function50(float parameter91, float parameter92, float parameter93, float parameter94, type4 parameter95, type5 parameter96, const constant __type1_Packed& global38)
{
    if ((parameter95.field64 > 0.6000000238418579)) {
        return ((2. * parameter95.field60) / global38.field24);
    }
    float local114 = abs((parameter91 - parameter92));
    float local115 = parameter95.field63;
    float local116 = parameter95.field61;
    float local117 = ((0.15000000596046448 * parameter95.field60) * pow(((((((parameter94 * parameter95.field62) * local114) * parameter95.field59) * parameter95.field59) * local116) / (local115 * parameter95.field60)), 0.3333300054073334));
    float local118 = max(((2. * parameter95.field60) / global38.field24), local117);
    float local119 = parameter96.field65;
    if (((parameter91 <= local119) || (parameter92 >= parameter91))) {
        return local118;
    }
    float local120 = parameter96.field67;
    float local121 = ((parameter93 * parameter96.field66) / (8.314000129699707 * local119));
    float local122 = ((local116 * (parameter91 - local119)) / ((0.013000000268220901 * local120) * ((local116 * local115) / parameter95.field60)));
    float local123 = (((0.13099999725818634 * local120) * __wgslSqrt(local121)) * pow(((global38.field35 * parameter94) * parameter95.field59), 0.25));
    return max(local118, (min((((((local115 * local120) * __wgslSqrt(((parameter94 * parameter95.field59) / global38.field35))) * local122) * local122) * local122), local123) / max(local114, 0.009999999776482582)));
}

bool function2(float parameter1)
{
    return ((parameter1 == 0.) || (parameter1 == 3.));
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

[[kernel]]  void function86(vec<unsigned, 3> parameter169 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    unsigned __global72_ArrayLength = __ArgumentBuffer_0.__global72_ArrayLength;
    unsigned __global50_ArrayLength = __ArgumentBuffer_0.__global50_ArrayLength;
    device array<atomic_int, 1>& global45 = __ArgumentBuffer_0.global45;
    device array<float, 1>& global49 = __ArgumentBuffer_0.global49;
    unsigned __global51_ArrayLength = __ArgumentBuffer_0.__global51_ArrayLength;
    device array<vec<float, 4>, 1>& global50 = __ArgumentBuffer_0.global50;
    unsigned __global49_ArrayLength = __ArgumentBuffer_0.__global49_ArrayLength;
    unsigned __global47_ArrayLength = __ArgumentBuffer_0.__global47_ArrayLength;
    unsigned __global45_ArrayLength = __ArgumentBuffer_0.__global45_ArrayLength;
    device array<vec<float, 4>, 1>& global51 = __ArgumentBuffer_0.global51;
    const constant __type1_Packed& global38 = __ArgumentBuffer_0.global38;
    device array<type6, 1>& global72 = __ArgumentBuffer_0.global72;
    unsigned __global53_ArrayLength = __ArgumentBuffer_0.__global53_ArrayLength;
    device array<atomic_int, 1>& global53 = __ArgumentBuffer_0.global53;
    device array<vec<float, 4>, 1>& global47 = __ArgumentBuffer_0.global47;
    if (any((parameter169 >= __unpack(global38.field20)))) {
        return;
    }
    unsigned local194 = function0(parameter169, global38);
    float local195 = global47[__wgslMin(local194, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w;
    float local196 = global38.field24;
    float local197 = global38.field40;
    if ((local195 == 0.)) {
        function82(parameter169, local194, global38, global45, __global45_ArrayLength, global47, __global47_ArrayLength, global50, __global50_ArrayLength, global72, __global72_ArrayLength, global49, __global49_ArrayLength, global51, __global51_ArrayLength, global53, __global53_ArrayLength);
        function85(parameter169, local194, global38, global53, __global53_ArrayLength, global47, __global47_ArrayLength, global50, __global50_ArrayLength, global72, __global72_ArrayLength, global51, __global51_ArrayLength);
        return;
    }
    if (function76(local194, global47, __global47_ArrayLength, global50, __global50_ArrayLength)) {
        function83(parameter169, local194, global38, global72, __global72_ArrayLength, global53, __global53_ArrayLength, global47, __global47_ArrayLength, global50, __global50_ArrayLength, global51, __global51_ArrayLength);
        return;
    }
    if ((!function78(local194, global38, global53, __global53_ArrayLength, global47, __global47_ArrayLength))) {
        return;
    }
    float local198 = global51[__wgslMin(local194, (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].x;
    float local199 = function21(global49[__wgslMin(local194, (__wgslDiv(__global49_ArrayLength, 4u) - 1u))], global38);
    type3 local200 = function77(local194, global38, global53, __global53_ArrayLength);
    float local201 = function24((&local200), global38);
    array<float, 8> local202 = function48((&local200), local198, global38);
    type4 local203 = function46((&local200), local198, global38);
    type3 local204 = global72[__wgslMin(local194, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field70;
    if ((function24((&local204), global38) > 0.)) {
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local205 = 0u; (local205 < global38.field33); local205++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            if ((global72[__wgslMin(local194, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field70.field54[__wgslMin(unsigned(local205), (8u - 1u))] != 0.)) {
                function70(local194, 27u, local194, 9u, local205, global72[__wgslMin(local194, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field70.field54[__wgslMin(unsigned(local205), (8u - 1u))], global38, global53, __global53_ArrayLength);
            }
        }}}
        function79(local194, 27u, local194, 9u, global72[__wgslMin(local194, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field70.field55, global38, global53, __global53_ArrayLength);
    }
    float local206 = ((local201 * local203.field61) / (8. * global38.field46));
    unsigned local207 = local194;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local208 = 0u; (local208 < 6u); local208++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        unsigned local209 = function59(parameter169, local194, local208, global38);
        if ((local209 == local194)) {
            continue;
        }
        if (((local208 > 2u) && function78(local209, global38, global53, __global53_ArrayLength, global47, __global47_ArrayLength))) {
            type3 local210 = function77(local209, global38, global53, __global53_ArrayLength);
            float local211 = global51[__wgslMin(local209, (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].x;
            type4 local212 = function46((&local210), local211, global38);
            float local213 = ((((2. * local203.field60) * local212.field60) / (local203.field60 + local212.field60)) / local196);
            if (((local203.field64 <= 0.6000000238418579) && (local212.field64 > 0.6000000238418579))) {
                local213 = function51(function50(local211, local198, local199, length(function8(((vec<float, 3>(parameter169) + 0.5) * local196), global38)), local203, function49((&local202), local199, global38), global38), local212.field60, local196);
            }
            if (((local203.field64 > 0.6000000238418579) && (local212.field64 <= 0.6000000238418579))) {
                array<float, 8> local214 = function48((&local210), local211, global38);
                local213 = function51(function50(local198, local211, local199, length(function8(((vec<float, 3>(parameter169) + 0.5) * local196), global38)), local212, function49((&local214), local199, global38), global38), local203.field60, local196);
            }
            int local215 = function68((((min(((local213 * local196) * local196), min(local206, ((function24((&local210), global38) * local212.field61) / (8. * global38.field46)))) * (local198 - local211)) * global38.field46) / global38.field43), (local194 + local209), global38);
            function75(local194, local208, (local203.field64 > 0.), __wgslNegateInt(local215), global53, __global53_ArrayLength);
            function75(local209, (local208 - 3u), (local212.field64 > 0.), local215, global53, __global53_ArrayLength);
        }
        if (function76(local209, global47, __global47_ArrayLength, global50, __global50_ArrayLength)) {
            float local216 = length(function8(((vec<float, 3>(parameter169) + 0.5) * local196), global38));
            int local217 = function68((((min(((function51(function50(global51[__wgslMin(local209, (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].x, local198, local199, local216, local203, function49((&local202), local199, global38), global38), function80(local209, global38, global72, __global72_ArrayLength), global50[__wgslMin(local209, (__wgslDiv(__global50_ArrayLength, 16u) - 1u))].w) * local196) * local196), local206) * (global51[__wgslMin(local209, (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].x - local198)) * global38.field46) / global38.field43), (local194 + local209), global38);
            function69(local209, 18u, 8u, __wgslNegateInt(local217), global53, __global53_ArrayLength);
            function75(local194, local208, (local203.field64 > 0.), local217, global53, __global53_ArrayLength);
        }
        if ((function2(global47[__wgslMin(local209, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w) && (local207 == local194))) {
            local207 = local209;
        }
    }}}
    float local218 = global50[__wgslMin(local194, (__wgslDiv(__global50_ArrayLength, 16u) - 1u))].y;
    type5 local219 = function49((&local202), local218, global38);
    float local220 = local219.field65;
    float local221 = (((((local198 - local220) * local201) * local203.field61) / local219.field67) * min((local197 / 0.05000000074505806), 1.));
    type3 local222 = global72[__wgslMin(local194, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field69;
    type3 local223 = global72[__wgslMin(local194, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field71;
    if (((local221 > 0.) && (local203.field64 > 0.6000000238418579))) {
    } else if ((local221 > 0.)) {
        float local224 = 0.;
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local225 = 0u; (local225 < global38.field33); local225++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            if ((local202[__wgslMin(unsigned(local225), (8u - 1u))] > 0.)) {
                local224 = (local224 + (local202[__wgslMin(unsigned(local225), (8u - 1u))] * function40(local225, local198, global38)));
            }
        }}}
        float local226 = __wgslSqrt(((0.6669999957084656 * max((local224 - local218), 0.)) / local203.field59));
        float local227 = min(local221, ((((((local196 * local196) * local226) * local197) * local224) * local219.field66) / (8.314000129699707 * local198)));
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local228 = 0u; (local228 < global38.field33); local228++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            float local229 = function70(local194, 9u, local194, 18u, local228, min((local227 * local219.field68[__wgslMin(unsigned(local228), (8u - 1u))]), (0.30000001192092896 * local200.field54[__wgslMin(unsigned(local228), (8u - 1u))])), global38, global53, __global53_ArrayLength);
            if ((local229 != 0.)) {
                function79(local194, 9u, local194, 18u, (local229 * function22(local228, local220, global38)), global38, global53, __global53_ArrayLength);
            }
        }}}
    } else if ((function24((&local222), global38) > 0.)) {
        float local230 = function27((&local222), (&local223), global38);
        float local231 = function25((&local222), global38);
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local232 = 0u; (local232 < global38.field33); local232++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            float local233 = max(local222.field54[__wgslMin(unsigned(local232), (8u - 1u))], 0.);
            float local234 = global38.field48[__wgslMin(unsigned(local232), (8u - 1u))].field1;
            float local235 = ((select(1., local202[__wgslMin(unsigned(local232), (8u - 1u))], (local202[__wgslMin(unsigned(local232), (8u - 1u))] > 0.)) * function40(local232, local198, global38)) / max(local218, 1.));
            if (((local235 >= 1.) || ((local233 <= 0.) && (local202[__wgslMin(unsigned(local232), (8u - 1u))] <= 0.)))) {
                continue;
            }
            float local236 = ((((local231 - (local233 / local234)) * local234) * local235) / (1. - local235));
            float local237 = clamp(((local236 - local233) * min((local197 / 0.05000000074505806), 1.)), local221, (-local221));
            local237 = clamp(local237, (-0.8999999761581421 * local233), (0.30000001192092896 * max(local200.field54[__wgslMin(unsigned(local232), (8u - 1u))], 0.)));
            float local238 = function70(local194, 9u, local194, 18u, local232, local237, global38, global53, __global53_ArrayLength);
            if ((local238 != 0.)) {
                function79(local194, 9u, local194, 18u, (local238 * function22(local232, select(local230, local220, (local238 > 0.)), global38)), global38, global53, __global53_ArrayLength);
            }
        }}}
    }
    if ((local207 == local194)) {
        return;
    }
    type3 local239 = global72[__wgslMin(unsigned(local207), (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field69;
    float local240 = max(function25((&local239), global38), 1.0000000031710769e-30);
    float local241 = function21(global49[__wgslMin(unsigned(local207), (__wgslDiv(__global49_ArrayLength, 4u) - 1u))], global38);
    vec<float, 2> local242 = function81(local207, local198, length(function8(((vec<float, 3>(parameter169) + 0.5) * local196), global38)), global38, global72, __global72_ArrayLength, global49, __global49_ArrayLength, global51, __global51_ArrayLength);
    function79(local194, 9u, local207, 18u, ((((local242.x * (local198 - global51[__wgslMin(unsigned(local207), (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].x)) * local196) * local196) * global38.field46), global38, global53, __global53_ArrayLength);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local243 = 0u; (local243 < global38.field33); local243++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        float local244 = function73(local194, local243, global38, global53, __global53_ArrayLength);
        if ((local244 <= 0.)) {
            continue;
        }
        float local245 = (((function44(local243, local198, local241, ((max(local239.field54[__wgslMin(unsigned(local243), (8u - 1u))], 0.) / global38.field48[__wgslMin(unsigned(local243), (8u - 1u))].field1) / local240), select(local202[__wgslMin(unsigned(local243), (8u - 1u))], 1., (local202[__wgslMin(unsigned(local243), (8u - 1u))] <= 0.)), local242.y, global38) * local196) * local196) * local197);
        if ((local245 > 0.)) {
            local245 = min(local245, (0.30000001192092896 * local244));
        }
        local245 = max(local245, (-0.11999999731779099 * max(local239.field54[__wgslMin(unsigned(local243), (8u - 1u))], 0.)));
        float local246 = function70(local194, 9u, local207, 18u, local243, local245, global38, global53, __global53_ArrayLength);
        if ((local246 != 0.)) {
            function79(local194, 9u, local207, 18u, (local246 * function22(local243, select(global51[__wgslMin(unsigned(local207), (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].x, local198, (local246 > 0.)), global38)), global38, global53, __global53_ArrayLength);
        }
    }}}
}

