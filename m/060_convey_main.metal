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
    device array<atomic_int, 1>& global45 [[id(1)]];
    device array<vec<float, 4>, 1>& global65 [[id(2)]];
    device array<vec<float, 4>, 1>& global66 [[id(3)]];
    device array<vec<float, 4>, 1>& global67 [[id(4)]];
    device array<type6, 1>& global64 [[id(5)]];
    device array<vec<float, 4>, 1>& global68 [[id(6)]];
    unsigned __global45_ArrayLength [[id(7)]];
    unsigned __global65_ArrayLength [[id(8)]];
    unsigned __global66_ArrayLength [[id(9)]];
    unsigned __global67_ArrayLength [[id(10)]];
    unsigned __global64_ArrayLength [[id(11)]];
    unsigned __global68_ArrayLength [[id(12)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global38) == 1920);

static_assert(sizeof(__ArgumentBufferT_0_0::global45) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global65) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global66) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global67) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global64) == 144);

static_assert(sizeof(__ArgumentBufferT_0_0::global68) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::__global45_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global65_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global66_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global67_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global64_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global68_ArrayLength) == 4);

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
unsigned function0(vec<unsigned, 3> parameter0, const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local0 = (__unpack(global38.field20) + 1u);
    return (parameter0.x + (local0.x * (parameter0.y + (local0.y * parameter0.z))));
}

vec<unsigned, 3> function1(const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local1 = (__unpack(global38.field20) + 1u);
    return vec<unsigned, 3>(1u, local1.x, (local1.x * local1.y));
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

float function53(const constant __type1_Packed& global38)
{
    return (global38.field32 / 134217728.);
}

float function55(unsigned parameter102, const constant __type1_Packed& global38)
{
    return select(function53(global38), global38.field43, (parameter102 == 8u));
}

float function7(float parameter8, unsigned parameter9)
{
    unsigned local7 = (((as_type<unsigned>(parameter8) ^ (parameter9 * 2654435761u)) * 747796405u) + 2891336453u);
    unsigned local8 = (((local7 >> ((local7 >> 28u) + 4u)) ^ local7) * 277803737u);
    return (float((((local8 >> 22u) ^ local8) >> 16u)) / 65536.);
}

int function56(float parameter103, unsigned parameter104, const constant __type1_Packed& global38)
{
    return __wgslFtoi<int>(floor((clamp(parameter103, -1000000000., 1000000000.) + function7(parameter103, (parameter104 ^ as_type<unsigned>(global38.field37))))));
}

void function57(unsigned parameter105, unsigned parameter106, unsigned parameter107, int parameter108, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength)
{
    atomic_fetch_add_explicit((&global45[__wgslMin((((parameter105 * 72u) + parameter106) + parameter107), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), parameter108, memory_order_relaxed);
    atomic_fetch_or_explicit((&global45[__wgslMin(((parameter105 * 72u) + 51u), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), select(1, 3, (parameter106 == 9u)), memory_order_relaxed);
}

unsigned function54(const constant __type1_Packed& global38)
{
    return function0(__unpack(global38.field20), global38);
}

void function59(unsigned parameter115, int parameter116, const constant __type1_Packed& global38, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength)
{
    unsigned local126 = function54(global38);
    int local127 = (parameter116 >> 10u);
    function57(local126, 0u, parameter115, __wgslSubInt(parameter116, (local127 << 10u)), global45, __global45_ArrayLength);
    function57(local126, 9u, parameter115, local127, global45, __global45_ArrayLength);
}

void function60(unsigned parameter117, unsigned parameter118, unsigned parameter119, float parameter120, const constant __type1_Packed& global38, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength)
{
    int local128 = function56(((parameter120 / function55(parameter119, global38)) / 32.), ((parameter117 * 17u) + parameter119), global38);
    if ((local128 == 0)) {
        return;
    }
    function57(parameter117, parameter118, parameter119, __wgslMulInt(__wgslNegateInt(local128), 32), global45, __global45_ArrayLength);
    function59(parameter119, local128, global38, global45, __global45_ArrayLength);
}

float function24(thread type3* parameter39, const constant __type1_Packed& global38)
{
    float local29 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local30 = 0u; (local30 < global38.field33); local30++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local29 = (local29 + (*parameter39).field54[__wgslMin(unsigned(local30), (8u - 1u))]);
    }}}
    return local29;
}

float function64(unsigned parameter129, const constant __type1_Packed& global38, device array<type6, 1>& global64, unsigned __global64_ArrayLength)
{
    type3 local129 = global64[__wgslMin(parameter129, (__wgslDiv(__global64_ArrayLength, 144u) - 1u))].field71;
    return function24((&local129), global38);
}

array<float, 10> function65(unsigned parameter130, const constant __type1_Packed& global38, device array<type6, 1>& global64, unsigned __global64_ArrayLength, device array<vec<float, 4>, 1>& global68, unsigned __global68_ArrayLength)
{
    array<float, 10> local130 { };
    float local131 = (1. / max(global68[__wgslMin(parameter130, (__wgslDiv(__global68_ArrayLength, 16u) - 1u))].z, 0.25));
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local132 = 0u; (local132 < global38.field33); local132++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local130[__wgslMin(unsigned(local132), (10u - 1u))] = (global64[__wgslMin(parameter130, (__wgslDiv(__global64_ArrayLength, 144u) - 1u))].field69.field54[__wgslMin(unsigned(local132), (8u - 1u))] * local131);
    }}}
    local130[8u] = (global64[__wgslMin(parameter130, (__wgslDiv(__global64_ArrayLength, 144u) - 1u))].field69.field55 * local131);
    local130[9u] = (function64(parameter130, global38, global64, __global64_ArrayLength) * local131);
    return local130;
}

bool function2(float parameter1)
{
    return ((parameter1 == 0.) || (parameter1 == 3.));
}

float function58(unsigned parameter109, unsigned parameter110, unsigned parameter111, unsigned parameter112, unsigned parameter113, float parameter114, const constant __type1_Packed& global38, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength)
{
    float local124 = function55(parameter113, global38);
    int local125 = function56((parameter114 / local124), (((parameter109 * 31u) + parameter113) + parameter111), global38);
    if ((local125 == 0)) {
        return 0.;
    }
    function57(parameter109, parameter110, parameter113, __wgslNegateInt(local125), global45, __global45_ArrayLength);
    function57(parameter111, parameter112, parameter113, local125, global45, __global45_ArrayLength);
    return (float(local125) * local124);
}

[[kernel]]  void function66(vec<unsigned, 3> parameter131 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    device array<vec<float, 4>, 1>& global65 = __ArgumentBuffer_0.global65;
    device array<vec<float, 4>, 1>& global68 = __ArgumentBuffer_0.global68;
    unsigned __global66_ArrayLength = __ArgumentBuffer_0.__global66_ArrayLength;
    device array<vec<float, 4>, 1>& global66 = __ArgumentBuffer_0.global66;
    unsigned __global65_ArrayLength = __ArgumentBuffer_0.__global65_ArrayLength;
    unsigned __global67_ArrayLength = __ArgumentBuffer_0.__global67_ArrayLength;
    unsigned __global68_ArrayLength = __ArgumentBuffer_0.__global68_ArrayLength;
    device array<type6, 1>& global64 = __ArgumentBuffer_0.global64;
    const constant __type1_Packed& global38 = __ArgumentBuffer_0.global38;
    unsigned __global45_ArrayLength = __ArgumentBuffer_0.__global45_ArrayLength;
    unsigned __global64_ArrayLength = __ArgumentBuffer_0.__global64_ArrayLength;
    device array<atomic_int, 1>& global45 = __ArgumentBuffer_0.global45;
    device array<vec<float, 4>, 1>& global67 = __ArgumentBuffer_0.global67;
    if (any((parameter131 >= __unpack(global38.field20)))) {
        return;
    }
    unsigned local133 = function0(parameter131, global38);
    vec<unsigned, 3> local134 = function1(global38);
    float local135 = ((global38.field23 / 4.) / global38.field24);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local136 = 0u; (local136 < 3u); local136++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        if (((parameter131[__wgslMin(unsigned(local136), (3u - 1u))] == 0u) || (global65[__wgslMin(local133, (__wgslDiv(__global65_ArrayLength, 16u) - 1u))][__wgslMin(unsigned(local136), (4u - 1u))] <= 0.))) {
            continue;
        }
        unsigned local137 = (local133 - local134[__wgslMin(unsigned(local136), (3u - 1u))]);
        float local138 = (global66[__wgslMin(local133, (__wgslDiv(__global66_ArrayLength, 16u) - 1u))][__wgslMin(unsigned(local136), (4u - 1u))] * local135);
        if ((global67[__wgslMin(local133, (__wgslDiv(__global67_ArrayLength, 16u) - 1u))].w == 2.)) {
            type3 local139 = global64[__wgslMin(local137, (__wgslDiv(__global64_ArrayLength, 144u) - 1u))].field69;
            float local140 = (local138 * global68[__wgslMin(local137, (__wgslDiv(__global68_ArrayLength, 16u) - 1u))].w);
            if ((local138 < 0.)) {
                local139 = function31(1., global38);
                local140 = local138;
            }
            { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local141 = 0u; (local141 < global38.field33); local141++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
                if ((local139.field54[__wgslMin(unsigned(local141), (8u - 1u))] != 0.)) {
                    function60(local137, 18u, local141, (local139.field54[__wgslMin(unsigned(local141), (8u - 1u))] * local140), global38, global45, __global45_ArrayLength);
                }
            }}}
            function60(local137, 18u, 8u, (local139.field55 * local140), global38, global45, __global45_ArrayLength);
            if ((local138 > 0.)) {
                { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local142 = 0u; (local142 < global38.field33); local142++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
                    if ((global64[__wgslMin(local137, (__wgslDiv(__global64_ArrayLength, 144u) - 1u))].field71.field54[__wgslMin(unsigned(local142), (8u - 1u))] > 0.)) {
                        function60(local137, 36u, local142, (global64[__wgslMin(local137, (__wgslDiv(__global64_ArrayLength, 144u) - 1u))].field71.field54[__wgslMin(unsigned(local142), (8u - 1u))] * local140), global38, global45, __global45_ArrayLength);
                    }
                }}}
            }
            continue;
        }
        bool local143 = (local138 > 0.);
        unsigned local144 = select(local133, local137, local143);
        unsigned local145 = select(local137, local133, local143);
        float local146 = ((abs(local138) * global68[__wgslMin(local144, (__wgslDiv(__global68_ArrayLength, 16u) - 1u))].w) * max(global68[__wgslMin(local144, (__wgslDiv(__global68_ArrayLength, 16u) - 1u))].z, 0.25));
        if ((local146 == 0.)) {
            continue;
        }
        array<float, 10> local147 = function65(local144, global38, global64, __global64_ArrayLength, global68, __global68_ArrayLength);
        array<float, 10> local148 = function65(local145, global38, global64, __global64_ArrayLength, global68, __global68_ArrayLength);
        float local149 = 0.;
        unsigned local150 = select((local133 + local134[__wgslMin(unsigned(local136), (3u - 1u))]), (local137 - min(local134[__wgslMin(unsigned(local136), (3u - 1u))], local137)), local143);
        bool local151 = select(((parameter131[__wgslMin(unsigned(local136), (3u - 1u))] + 1u) < global38.field20[__wgslMin(unsigned(local136), (3u - 1u))]), (parameter131[__wgslMin(unsigned(local136), (3u - 1u))] > 1u), local143);
        if ((local151 && function2(global67[__wgslMin(local150, (__wgslDiv(__global67_ArrayLength, 16u) - 1u))].w))) {
            local149 = 2.;
            bool local152 = true;
            array<float, 10> local153 = function65(local150, global38, global64, __global64_ArrayLength, global68, __global68_ArrayLength);
            { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local154 = 0u; (local154 <= 9u); local154++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
                if (((local154 < 8u) && (local154 >= global38.field33))) {
                    continue;
                }
                float local155 = local147[__wgslMin(unsigned(local154), (10u - 1u))];
                float local156 = (local148[__wgslMin(unsigned(local154), (10u - 1u))] - local155);
                float local157 = (local155 - local153[__wgslMin(unsigned(local154), (10u - 1u))]);
                if (((abs(local156) <= (0.00009999999747378752 * abs(local155))) || (local155 == 0.))) {
                    continue;
                }
                local152 = false;
                if (((local157 * local156) <= 0.)) {
                    local149 = 0.;
                    break;
                }
                local149 = min(local149, ((2. * local157) / (local156 + local157)));
            }}}
            float local158 = 1.;
            { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local159 = 0u; (local159 <= 9u); local159++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
                if (((local159 < 8u) && (local159 >= global38.field33))) {
                    continue;
                }
                float local160 = max(local147[__wgslMin(unsigned(local159), (10u - 1u))], 0.);
                float local161 = (local148[__wgslMin(unsigned(local159), (10u - 1u))] - local160);
                if ((local161 > 0.)) {
                    local158 = min(local158, ((0.6000000238418579 * local160) / local161));
                }
            }}}
            local149 = select(((local149 * 0.5) * (1. - min((local146 / max(global68[__wgslMin(local144, (__wgslDiv(__global68_ArrayLength, 16u) - 1u))].z, 0.25)), 1.))), 0., local152);
            local149 = min(local149, local158);
        }
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local162 = 0u; (local162 <= 9u); local162++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            if (((local162 < 8u) && (local162 >= global38.field33))) {
                continue;
            }
            float local163 = local147[__wgslMin(unsigned(local162), (10u - 1u))];
            float local164 = ((local163 + (local149 * (local148[__wgslMin(unsigned(local162), (10u - 1u))] - local163))) * local146);
            if ((local164 <= 0.)) {
                continue;
            }
            if ((local162 == 9u)) {
                float local165 = function64(local144, global38, global64, __global64_ArrayLength);
                { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local166 = 0u; (local166 < global38.field33); local166++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
                    float local167 = global64[__wgslMin(local144, (__wgslDiv(__global64_ArrayLength, 144u) - 1u))].field71.field54[__wgslMin(unsigned(local166), (8u - 1u))];
                    if ((local167 > 0.)) {
                        function58(local144, 36u, local145, 36u, local166, ((local164 * local167) / local165), global38, global45, __global45_ArrayLength);
                    }
                }}}
            } else {
                function58(local144, 18u, local145, 18u, local162, local164, global38, global45, __global45_ArrayLength);
            }
        }}}
    }}}
}

