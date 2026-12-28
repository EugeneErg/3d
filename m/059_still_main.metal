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
    device array<atomic_int, 1>& global45 [[id(2)]];
    device array<vec<float, 4>, 1>& global46 [[id(3)]];
    device array<vec<float, 4>, 1>& global47 [[id(4)]];
    device array<type6, 1>& global72 [[id(5)]];
    unsigned __global53_ArrayLength [[id(6)]];
    unsigned __global45_ArrayLength [[id(7)]];
    unsigned __global46_ArrayLength [[id(8)]];
    unsigned __global47_ArrayLength [[id(9)]];
    unsigned __global72_ArrayLength [[id(10)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global38) == 1920);

static_assert(sizeof(__ArgumentBufferT_0_0::global53) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global45) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global46) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global47) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global72) == 144);

static_assert(sizeof(__ArgumentBufferT_0_0::__global53_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global45_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global46_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global47_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global72_ArrayLength) == 4);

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

bool function2(float parameter1)
{
    return ((parameter1 == 0.) || (parameter1 == 3.));
}

int function56(unsigned parameter110, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength)
{
    return atomic_load_explicit((&global45[__wgslMin(((parameter110 * 24u) + 0u), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), memory_order_relaxed);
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

int function60(vec<unsigned, 3> parameter116, unsigned parameter117, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength, const constant __type1_Packed& global38, device array<vec<float, 4>, 1>& global47, unsigned __global47_ArrayLength)
{
    if (function2(global47[__wgslMin(parameter117, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w)) {
        return function56(parameter117, global45, __global45_ArrayLength);
    }
    if ((global47[__wgslMin(parameter117, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w == 1.)) {
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local129 = 0u; (local129 < 6u); local129++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            unsigned local130 = function59(parameter116, parameter117, local129, global38);
            if (function2(global47[__wgslMin(local130, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w)) {
                return function56(local130, global45, __global45_ArrayLength);
            }
        }}}
    }
    return -1;
}

float function61(unsigned parameter118, device array<vec<float, 4>, 1>& global46, unsigned __global46_ArrayLength, device array<vec<float, 4>, 1>& global47, unsigned __global47_ArrayLength)
{
    return clamp((1. - global46[__wgslMin(parameter118, (__wgslDiv(__global46_ArrayLength, 16u) - 1u))].w), select(0., 0.5, function2(global47[__wgslMin(parameter118, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w)), 1.);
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

float function53(unsigned parameter103, unsigned parameter104, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength)
{
    return (float(atomic_load_explicit((&global45[__wgslMin(((parameter103 * 24u) + parameter104), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), memory_order_relaxed)) / 8192.);
}

[[kernel]]  void function76(vec<unsigned, 3> parameter150 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    unsigned __global72_ArrayLength = __ArgumentBuffer_0.__global72_ArrayLength;
    device array<atomic_int, 1>& global45 = __ArgumentBuffer_0.global45;
    device array<vec<float, 4>, 1>& global46 = __ArgumentBuffer_0.global46;
    device array<type6, 1>& global72 = __ArgumentBuffer_0.global72;
    unsigned __global45_ArrayLength = __ArgumentBuffer_0.__global45_ArrayLength;
    unsigned __global47_ArrayLength = __ArgumentBuffer_0.__global47_ArrayLength;
    const constant __type1_Packed& global38 = __ArgumentBuffer_0.global38;
    unsigned __global53_ArrayLength = __ArgumentBuffer_0.__global53_ArrayLength;
    unsigned __global46_ArrayLength = __ArgumentBuffer_0.__global46_ArrayLength;
    device array<atomic_int, 1>& global53 = __ArgumentBuffer_0.global53;
    device array<vec<float, 4>, 1>& global47 = __ArgumentBuffer_0.global47;
    if (any((parameter150 >= __unpack(global38.field20)))) {
        return;
    }
    unsigned local136 = function0(parameter150, global38);
    if ((global47[__wgslMin(local136, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w == 2.)) {
        return;
    }
    int local137 = function60(parameter150, local136, global45, __global45_ArrayLength, global38, global47, __global47_ArrayLength);
    float local138 = function61(local136, global46, __global46_ArrayLength, global47, __global47_ArrayLength);
    float local139 = 512.;
    if ((local137 == 0)) {
        type3 local140 = function31(local138, global38);
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local141 = 0u; (local141 < global38.field33); local141++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            float local142 = (global72[__wgslMin(local136, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field69.field54[__wgslMin(unsigned(local141), (8u - 1u))] - local140.field54[__wgslMin(unsigned(local141), (8u - 1u))]);
            if ((local142 != 0.)) {
                function72(local136, 18u, local141, local142, global38, global53, __global53_ArrayLength);
            }
        }}}
        function72(local136, 18u, 8u, (global72[__wgslMin(local136, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field69.field55 - local140.field55), global38, global53, __global53_ArrayLength);
    }
    if ((local137 > 0)) {
        unsigned local143 = unsigned(__wgslSubInt(local137, 1));
        float local144 = (local138 / max(function53(local143, 1u, global45, __global45_ArrayLength), 0.0010000000474974513));
        unsigned local145 = ((local143 * 24u) + 8u);
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local146 = 0u; (local146 < global38.field33); local146++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            global72[__wgslMin(local136, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field69.field54[__wgslMin(unsigned(local146), (8u - 1u))] = (((float(atomic_load_explicit((&global45[__wgslMin((local145 + local146), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), memory_order_relaxed)) * function65(global38)) * local139) * local144);
        }}}
        global72[__wgslMin(local136, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field69.field55 = (((float(atomic_load_explicit((&global45[__wgslMin((local145 + 8u), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), memory_order_relaxed)) * global38.field43) * local139) * local144);
    }
}

