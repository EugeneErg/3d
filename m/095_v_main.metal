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
    vec<unsigned, 3> field0;
    float field1;
    float field2;
    float field3;
    unsigned field4;
    unsigned field5;
};

struct type1 {
    matrix<float, 3, 3> field6;
    vec<float, 3> field7;
};

struct __type0_Packed {
    packed_uint3 field0;
    float field1;
    float field2;
    float field3;
    unsigned field4;
    unsigned field5;
};

template<> struct __PackedTypeImpl<type0> { using Type = __type0_Packed; };
template<> struct __UnpackedTypeImpl<__type0_Packed> { using Type = type0; };

struct __ArgumentBufferT_0_0 {
    const constant __type0_Packed& global31 [[id(0)]];
    device array<atomic_int, 1>& global32 [[id(1)]];
    device array<atomic_int, 1>& global33 [[id(2)]];
    const device array<vec<float, 4>, 1>& global40 [[id(3)]];
    const device array<float, 1>& global41 [[id(4)]];
    const device array<vec<float, 4>, 1>& global42 [[id(5)]];
    const device array<vec<float, 4>, 1>& global43 [[id(6)]];
    const device array<vec<float, 4>, 1>& global44 [[id(7)]];
    unsigned __global32_ArrayLength [[id(8)]];
    unsigned __global33_ArrayLength [[id(9)]];
    unsigned __global40_ArrayLength [[id(10)]];
    unsigned __global41_ArrayLength [[id(11)]];
    unsigned __global42_ArrayLength [[id(12)]];
    unsigned __global43_ArrayLength [[id(13)]];
    unsigned __global44_ArrayLength [[id(14)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global31) == 32);

static_assert(sizeof(__ArgumentBufferT_0_0::global32) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global33) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global40) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global41) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global42) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global43) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global44) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::__global32_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global33_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global40_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global41_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global42_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global43_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global44_ArrayLength) == 4);

static __attribute__((always_inline)) __type0_Packed __pack(type0 unpacked)
{
    __type0_Packed packed;
    packed.field0 = unpacked.field0;
    packed.field1 = unpacked.field1;
    packed.field2 = unpacked.field2;
    packed.field3 = unpacked.field3;
    packed.field4 = unpacked.field4;
    packed.field5 = unpacked.field5;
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
    return unpacked;
}

template<typename T, typename U>
 [[clang::always_inline]] static auto __wgslAddInt(T lhs, U rhs)
 {
 using V = decltype(lhs + rhs); return as_type<V>(make_unsigned_t<V>(lhs) + make_unsigned_t<V>(rhs)); }
template <typename T> T __wgslSqrt(T value) { return sqrt(select(value, T(0), value < T(0) || value > T(numeric_limits<T>::infinity()))); }template<typename T, typename U>
 [[clang::always_inline]] static auto __wgslSubInt(T lhs, U rhs)
 {
 using V = decltype(lhs - rhs); return as_type<V>(make_unsigned_t<V>(lhs) - make_unsigned_t<V>(rhs)); }
template<typename T, typename U>
 [[clang::always_inline]] static auto __wgslMulInt(T lhs, U rhs)
 {
 using V = decltype(lhs * rhs); return as_type<V>(make_unsigned_t<V>(lhs) * make_unsigned_t<V>(rhs)); }
float function4(vec<float, 3> parameter4, const constant __type0_Packed& global31, const device array<vec<float, 4>, 1>& global42, unsigned __global42_ArrayLength)
{
    vec<float, 3> local1 = clamp(((parameter4 / global31.field1) - 0.5), vec<float, 3>(0., 0., 0.), (vec<float, 3>(__unpack(global31.field0)) - 1.0010000467300415));
    vec<unsigned, 3> local2 = __wgslFtoi<vec<unsigned, 3>>(local1);
    vec<float, 3> local3 = (local1 - vec<float, 3>(local2));
    vec<unsigned, 3> local4 = (__unpack(global31.field0) + 1u);
    float local5 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local6 = 0u; (local6 < 8u); local6++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<unsigned, 3> local7 = vec<unsigned, 3>((local6 & 1u), ((local6 >> 1u) & 1u), (local6 >> 2u));
        vec<float, 3> local8 = mix((1. - local3), local3, vec<float, 3>(local7));
        vec<unsigned, 3> local9 = min((local2 + local7), (__unpack(global31.field0) - 1u));
        local5 = (local5 + (((local8.x * local8.y) * local8.z) * global42[__wgslMin((local9.x + (local4.x * (local9.y + (local4.y * local9.z)))), (__wgslDiv(__global42_ArrayLength, 16u) - 1u))].w));
    }}}
    return local5;
}

float function5(vec<float, 3> parameter5, const constant __type0_Packed& global31, const device array<vec<float, 4>, 1>& global42, unsigned __global42_ArrayLength)
{
    float local10 = function4(parameter5, global31, global42, __global42_ArrayLength);
    if ((local10 > 0.5)) {
        return 0.;
    }
    float local11 = global31.field1;
    vec<float, 3> local12 = vec<float, 3>(0., 0., 0.);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local13 = 0u; (local13 < 3u); local13++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<float, 3> local14 = vec<float, 3>(0., 0., 0.);
        local14[__wgslMin(unsigned(local13), (3u - 1u))] = local11;
        local12[__wgslMin(unsigned(local13), (3u - 1u))] = (0.5 * (function4((parameter5 + local14), global31, global42, __global42_ArrayLength) - function4((parameter5 - local14), global31, global42, __global42_ArrayLength)));
    }}}
    float local15 = smoothstep(0.5, 1., ((0.5 - local10) / max(length(local12), 0.0010000000474974513)));
    return select(0., local15, (local15 > 0.5));
}

unsigned function2(vec<unsigned, 3> parameter1, const constant __type0_Packed& global31)
{
    return ((parameter1.x + (global31.field0.x * (parameter1.y + (global31.field0.y * parameter1.z)))) * 11u);
}

void function6(vec<float, 3> parameter6, vec<float, 3> parameter7, const constant __type0_Packed& global31, device array<atomic_int, 1>& global33, unsigned __global33_ArrayLength)
{
    float local16 = float(global31.field5);
    vec<int, 3> local17 = __wgslFtoi<vec<int, 3>>(max(floor((((parameter6 - parameter7) - 1.) / local16)), vec<float, 3>(0., 0., 0.)));
    vec<int, 3> local18 = __wgslFtoi<vec<int, 3>>(min(floor((((parameter6 + parameter7) + 1.) / local16)), (vec<float, 3>(__unpack(global31.field0)) - 1.)));
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local19 = local17.z; (local19 <= local18.z); local19 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local20 = local17.y; (local20 <= local18.y); local20 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local21 = local17.x; (local21 <= local18.x); local21 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
                atomic_fetch_or_explicit((&global33[__wgslMin(function2(vec<unsigned, 3>(vec<int, 3>(local21, local20, local19)), global31), (__wgslDiv(__global33_ArrayLength, 4u) - 1u))]), 1, memory_order_relaxed);
            }}}
        }}}
    }}}
}

void function12(vec<float, 3> parameter20, const constant __type0_Packed& global31, device array<atomic_int, 1>& global33, unsigned __global33_ArrayLength)
{
    vec<float, 3> local46 = (parameter20 / global31.field1);
    vec<unsigned, 3> local47 = min(__wgslFtoi<vec<unsigned, 3>>(local46), (__unpack(global31.field0) - 1u));
    unsigned local48 = function2(local47, global31);
    vec<float, 3> local49 = ((local46 - vec<float, 3>(local47)) - 0.5);
    function6(((parameter20 / global31.field1) * float(global31.field5)), vec<float, 3>(0., 0., 0.), global31, global33, __global33_ArrayLength);
    atomic_fetch_add_explicit((&global33[__wgslMin((local48 + 1u), (__wgslDiv(__global33_ArrayLength, 4u) - 1u))]), 1, memory_order_relaxed);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local50 = 0u; (local50 < 3u); local50++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        atomic_fetch_add_explicit((&global33[__wgslMin(((local48 + 2u) + local50), (__wgslDiv(__global33_ArrayLength, 4u) - 1u))]), __wgslFtoi<int>((local49[__wgslMin(unsigned(local50), (3u - 1u))] * 4096.)), memory_order_relaxed);
        atomic_fetch_add_explicit((&global33[__wgslMin(((local48 + 5u) + local50), (__wgslDiv(__global33_ArrayLength, 4u) - 1u))]), __wgslFtoi<int>(((local49[__wgslMin(unsigned(local50), (3u - 1u))] * local49[__wgslMin(unsigned(local50), (3u - 1u))]) * 4096.)), memory_order_relaxed);
        atomic_fetch_add_explicit((&global33[__wgslMin(((local48 + 8u) + local50), (__wgslDiv(__global33_ArrayLength, 4u) - 1u))]), __wgslFtoi<int>(((local49[__wgslMin(unsigned(local50), (3u - 1u))] * local49[__wgslMin(__wgslMod((local50 + 1u), 3u), (3u - 1u))]) * 4096.)), memory_order_relaxed);
    }}}
}

float function13(unsigned parameter21, device array<atomic_int, 1>& global33, unsigned __global33_ArrayLength)
{
    return (float(atomic_load_explicit((&global33[__wgslMin(parameter21, (__wgslDiv(__global33_ArrayLength, 4u) - 1u))]), memory_order_relaxed)) / 4096.);
}

type1 function14(vec<float, 3> parameter22, vec<float, 3> parameter23)
{
    matrix<float, 3, 3> local51 = matrix<float, 3, 3>(vec<float, 3>(parameter22.x, parameter23.x, parameter23.z), vec<float, 3>(parameter23.x, parameter22.y, parameter23.y), vec<float, 3>(parameter23.z, parameter23.y, parameter22.z));
    matrix<float, 3, 3> local52 = matrix<float, 3, 3>(1., 0., 0., 0., 1., 0., 0., 0., 1.);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local53 = 0; (local53 < 12); local53 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        unsigned local54 = unsigned(__wgslMod(local53, 3));
        unsigned local55 = __wgslMod((local54 + 1u), 3u);
        float local56 = local51[__wgslMin(local55, (3u - 1u))][__wgslMin(local54, (3u - 1u))];
        if ((abs(local56) < 1.0000000116860974e-7)) {
            continue;
        }
        float local57 = (0.5 * atan2((2. * local56), (local51[__wgslMin(local54, (3u - 1u))][__wgslMin(local54, (3u - 1u))] - local51[__wgslMin(local55, (3u - 1u))][__wgslMin(local55, (3u - 1u))])));
        float local58 = cos(local57);
        float local59 = sin(local57);
        matrix<float, 3, 3> local60 = matrix<float, 3, 3>(1., 0., 0., 0., 1., 0., 0., 0., 1.);
        local60[__wgslMin(local54, (3u - 1u))][__wgslMin(local54, (3u - 1u))] = local58;
        local60[__wgslMin(local54, (3u - 1u))][__wgslMin(local55, (3u - 1u))] = local59;
        local60[__wgslMin(local55, (3u - 1u))][__wgslMin(local54, (3u - 1u))] = (-local59);
        local60[__wgslMin(local55, (3u - 1u))][__wgslMin(local55, (3u - 1u))] = local58;
        local51 = ((transpose(local60) * local51) * local60);
        local52 = (local52 * local60);
    }}}
    return type1({
        local52,
        vec<float, 3>(local51[__wgslMin(unsigned(0), (3u - 1u))][__wgslMin(unsigned(0), (3u - 1u))], local51[__wgslMin(unsigned(1), (3u - 1u))][__wgslMin(unsigned(1), (3u - 1u))], local51[__wgslMin(unsigned(2), (3u - 1u))][__wgslMin(unsigned(2), (3u - 1u))]),
    });
}

vec<unsigned, 3> function0(const constant __type0_Packed& global31)
{
    return (__unpack(global31.field0) * global31.field5);
}

unsigned function1(vec<unsigned, 3> parameter0, const constant __type0_Packed& global31, unsigned global35)
{
    vec<unsigned, 3> local0 = function0(global31);
    return ((parameter0.x + (local0.x * (parameter0.y + (local0.y * parameter0.z)))) * 10u);
}

void function15(vec<float, 3> parameter24, const constant __type0_Packed& global31, device array<atomic_int, 1>& global33, unsigned __global33_ArrayLength, unsigned global35, device array<atomic_int, 1>& global32, unsigned __global32_ArrayLength)
{
    vec<float, 3> local61 = ((parameter24 / global31.field1) - 0.5);
    vec<int, 3> local62 = __wgslFtoi<vec<int, 3>>(floor(local61));
    vec<float, 3> local63 = (local61 - vec<float, 3>(local62));
    float local64 = 0.;
    vec<float, 3> local65 = vec<float, 3>(0., 0., 0.);
    vec<float, 3> local66 = vec<float, 3>(0., 0., 0.);
    vec<float, 3> local67 = vec<float, 3>(0., 0., 0.);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local68 = 0; (local68 < 8); local68 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<int, 3> local69 = vec<int, 3>((local68 & 1), ((local68 >> 1u) & 1), (local68 >> 2u));
        vec<int, 3> local70 = __wgslAddInt(local62, local69);
        if ((any((local70 < vec<int, 3>(0, 0, 0))) || any((local70 >= vec<int, 3>(__unpack(global31.field0)))))) {
            continue;
        }
        vec<float, 3> local71 = mix((1. - local63), local63, vec<float, 3>(local69));
        float local72 = ((local71.x * local71.y) * local71.z);
        unsigned local73 = function2(vec<unsigned, 3>(local70), global31);
        float local74 = float(atomic_load_explicit((&global33[__wgslMin((local73 + 1u), (__wgslDiv(__global33_ArrayLength, 4u) - 1u))]), memory_order_relaxed));
        if ((local74 == 0.)) {
            continue;
        }
        vec<float, 3> local75 = vec<float, 3>(function13((local73 + 2u), global33, __global33_ArrayLength), function13((local73 + 3u), global33, __global33_ArrayLength), function13((local73 + 4u), global33, __global33_ArrayLength));
        vec<float, 3> local76 = (vec<float, 3>(local69) - local63);
        local64 = (local64 + (local72 * local74));
        local65 = (local65 + (local72 * (local75 + (local74 * local76))));
        local66 = (local66 + (local72 * ((vec<float, 3>(function13((local73 + 5u), global33, __global33_ArrayLength), function13((local73 + 6u), global33, __global33_ArrayLength), function13((local73 + 7u), global33, __global33_ArrayLength)) + ((2. * local75) * local76)) + ((local74 * local76) * local76))));
        local67 = (local67 + (local72 * (((vec<float, 3>(function13((local73 + 8u), global33, __global33_ArrayLength), function13((local73 + 9u), global33, __global33_ArrayLength), function13((local73 + 10u), global33, __global33_ArrayLength)) + (local75 * local76.yzx)) + (local75.yzx * local76)) + ((local74 * local76) * local76.yzx))));
    }}}
    if ((local64 <= 0.)) {
        return;
    }
    local65 = (local65 / local64);
    local66 = ((local66 / local64) - (local65 * local65));
    local67 = ((local67 / local64) - (local65 * local65.yzx));
    type1 local77 = function14(local66, local67);
    vec<float, 3> local78 = __wgslSqrt(max(local77.field7, vec<float, 3>(0., 0., 0.)));
    vec<float, 3> local79 = min(vec<float, 3>(1., 1., 1.), (3.4639999866485596 * local78));
    float local80 = clamp(((local64 / 8.) / max(((local79.x * local79.y) * local79.z), 9.999999974752427e-7)), 0., 1.);
    vec<float, 3> local81 = max((1.899999976158142 * local78), vec<float, 3>(0.05000000074505806, 0.05000000074505806, 0.05000000074505806));
    vec<float, 3> local82 = (1. / (local81 * local81));
    local81 = (local81 * pow(vec<float, 3>(local80), (local82 / ((local82.x + local82.y) + local82.z))));
    float local83 = __wgslDot(vec<float, 3>(1., 1., 1.), select(vec<float, 3>(0., 0., 0.), vec<float, 3>(1., 1., 1.), (local81 > vec<float, 3>(0.6000000238418579, 0.6000000238418579, 0.6000000238418579))));
    local81 = max(local81, vec<float, 3>(select(select(0.435, 0.355, (local83 > 0.5)), 0.25, (local83 > 1.5))));
    float local84 = float(global31.field5);
    vec<float, 3> local85 = (((parameter24 / global31.field1) + (local77.field6 * ((transpose(local77.field6) * local65) * (1. - local79)))) * local84);
    local81 = (local81 * local84);
    float local86 = min(local81.x, min(local81.y, local81.z));
    vec<float, 3> local87 = min((__wgslSqrt((((((local77.field6[__wgslMin(unsigned(0), (3u - 1u))] * local77.field6[__wgslMin(unsigned(0), (3u - 1u))]) * local81.x) * local81.x) + (((local77.field6[__wgslMin(unsigned(1), (3u - 1u))] * local77.field6[__wgslMin(unsigned(1), (3u - 1u))]) * local81.y) * local81.y)) + (((local77.field6[__wgslMin(unsigned(2), (3u - 1u))] * local77.field6[__wgslMin(unsigned(2), (3u - 1u))]) * local81.z) * local81.z))) + 1.), vec<float, 3>(3., 3., 3.));
    function6(local85, local87, global31, global33, __global33_ArrayLength);
    vec<int, 3> local88 = __wgslFtoi<vec<int, 3>>(max(floor((local85 - local87)), vec<float, 3>(0., 0., 0.)));
    vec<int, 3> local89 = __wgslFtoi<vec<int, 3>>(min(floor((local85 + local87)), (vec<float, 3>(function0(global31)) - 1.)));
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local90 = local88.z; (local90 <= local89.z); local90 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local91 = local88.y; (local91 <= local89.y); local91 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local92 = local88.x; (local92 <= local89.x); local92 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
                vec<float, 3> local93 = (transpose(local77.field6) * ((vec<float, 3>(vec<int, 3>(local92, local91, local90)) + 0.5) - local85));
                float local94 = length((local93 / local81));
                float local95 = ((1. - local94) * mix(local86, (length(local93) / max(local94, 0.0010000000474974513)), min(local94, 1.)));
                if ((local95 < -1.5)) {
                    continue;
                }
                atomic_fetch_max_explicit((&global32[__wgslMin((function1(vec<unsigned, 3>(vec<int, 3>(local92, local91, local90)), global31, (10u)) + 0u), (__wgslDiv(__global32_ArrayLength, 4u) - 1u))]), __wgslFtoi<int>(((local95 + 8.) * 4096.)), memory_order_relaxed);
            }}}
        }}}
    }}}
}

int function8(unsigned parameter10, const device array<float, 1>& global41, unsigned __global41_ArrayLength)
{
    return __wgslMod(__wgslFtoi<int>(abs(global41[__wgslMin(((parameter10 * 12u) + 10u), (__wgslDiv(__global41_ArrayLength, 4u) - 1u))])), 4096);
}

int function9(unsigned parameter11, const device array<float, 1>& global41, unsigned __global41_ArrayLength)
{
    unsigned local30 = 0u;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local31 = 1u; (local31 < 8u); local31++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        if ((global41[__wgslMin(((parameter11 * 12u) + local31), (__wgslDiv(__global41_ArrayLength, 4u) - 1u))] > global41[__wgslMin(((parameter11 * 12u) + local30), (__wgslDiv(__global41_ArrayLength, 4u) - 1u))])) {
            local30 = local31;
        }
    }}}
    return int(local30);
}

void function10(vec<float, 3> parameter12, int parameter13, int parameter14, const constant __type0_Packed& global31, unsigned global35, device array<atomic_int, 1>& global32, unsigned __global32_ArrayLength)
{
    vec<int, 3> local32 = __wgslFtoi<vec<int, 3>>(floor(parameter12));
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local33 = 0; (local33 < 27); local33 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<int, 3> local34 = __wgslSubInt(__wgslAddInt(local32, vec<int, 3>(__wgslMod(local33, 3), __wgslMod(__wgslDiv(local33, 3), 3), __wgslDiv(local33, 9))), 1);
        if ((any((local34 < vec<int, 3>(0, 0, 0))) || any((local34 >= vec<int, 3>(function0(global31)))))) {
            continue;
        }
        vec<float, 3> local35 = ((parameter12 - vec<float, 3>(local34)) - 0.5);
        float local36 = (1. - (__wgslDot(local35, local35) / 2.25));
        if ((local36 <= 0.)) {
            continue;
        }
        atomic_fetch_max_explicit((&global32[__wgslMin(((function1(vec<unsigned, 3>(local34), global31, (10u)) + 1u) + 8u), (__wgslDiv(__global32_ArrayLength, 4u) - 1u))]), __wgslAddInt(__wgslMulInt(__wgslAddInt(__wgslMulInt(__wgslFtoi<int>((local36 * 4096.)), 8), parameter14), 4096), parameter13), memory_order_relaxed);
    }}}
}

void function3(unsigned parameter2, float parameter3, device array<atomic_int, 1>& global32, unsigned __global32_ArrayLength)
{
    atomic_fetch_add_explicit((&global32[__wgslMin(parameter2, (__wgslDiv(__global32_ArrayLength, 4u) - 1u))]), __wgslFtoi<int>(rint((parameter3 * 4096.))), memory_order_relaxed);
}

void function7(vec<float, 3> parameter8, float parameter9, const constant __type0_Packed& global31, device array<atomic_int, 1>& global33, unsigned __global33_ArrayLength, unsigned global35, device array<atomic_int, 1>& global32, unsigned __global32_ArrayLength)
{
    vec<int, 3> local22 = __wgslFtoi<vec<int, 3>>(floor(parameter8));
    function6(parameter8, vec<float, 3>(2., 2., 2.), global31, global33, __global33_ArrayLength);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local23 = 0; (local23 < 27); local23 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<int, 3> local24 = __wgslSubInt(__wgslAddInt(local22, vec<int, 3>(__wgslMod(local23, 3), __wgslMod(__wgslDiv(local23, 3), 3), __wgslDiv(local23, 9))), 1);
        if ((any((local24 < vec<int, 3>(0, 0, 0))) || any((local24 >= vec<int, 3>(function0(global31)))))) {
            continue;
        }
        vec<float, 3> local25 = ((parameter8 - vec<float, 3>(local24)) - 0.5);
        float local26 = (1. - (__wgslDot(local25, local25) / 2.25));
        if ((local26 <= 0.)) {
            continue;
        }
        float local27 = ((local26 * local26) * local26);
        unsigned local28 = (function1(vec<unsigned, 3>(local24), global31, (10u)) + 1u);
        function3(local28, local27, global32, __global32_ArrayLength);
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local29 = 0u; (local29 < 3u); local29++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            function3(((local28 + 1u) + local29), (local27 * local25[__wgslMin(unsigned(local29), (3u - 1u))]), global32, __global32_ArrayLength);
        }}}
        function3((local28 + 4u), (local27 * parameter9), global32, __global32_ArrayLength);
    }}}
}

void function11(vec<float, 3> parameter15, vec<float, 3> parameter16, float parameter17, bool parameter18, int parameter19, const constant __type0_Packed& global31, unsigned global35, device array<atomic_int, 1>& global32, unsigned __global32_ArrayLength)
{
    vec<int, 3> local37 = __wgslFtoi<vec<int, 3>>(floor(parameter15));
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local38 = 0; (local38 < 125); local38 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<int, 3> local39 = __wgslSubInt(__wgslAddInt(local37, vec<int, 3>(__wgslMod(local38, 5), __wgslMod(__wgslDiv(local38, 5), 5), __wgslDiv(local38, 25))), 2);
        if ((any((local39 < vec<int, 3>(0, 0, 0))) || any((local39 >= vec<int, 3>(function0(global31)))))) {
            continue;
        }
        vec<float, 3> local40 = ((vec<float, 3>(local39) + 0.5) - parameter15);
        if ((__wgslDot(local40, local40) > 4.400000095367432)) {
            continue;
        }
        unsigned local41 = (function1(vec<unsigned, 3>(local39), global31, (10u)) + 1u);
        int local42 = atomic_load_explicit((&global32[__wgslMin((local41 + 8u), (__wgslDiv(__global32_ArrayLength, 4u) - 1u))]), memory_order_relaxed);
        if (((local42 > 0) && (__wgslMod(local42, 4096) != parameter19))) {
            continue;
        }
        float local43 = (__wgslDot(local40, parameter16) - parameter17);
        unsigned local44 = (local41 + 5u);
        float local45 = ((1. - (__wgslDot(local40, local40) / 4.400000095367432)) * (1. - (__wgslDot(local40, local40) / 4.400000095367432)));
        if (parameter18) {
            function3((local44 + 1u), local45, global32, __global32_ArrayLength);
            function3((local44 + 2u), (local45 * local43), global32, __global32_ArrayLength);
        } else {
            atomic_fetch_max_explicit((&global32[__wgslMin(local44, (__wgslDiv(__global32_ArrayLength, 4u) - 1u))]), __wgslFtoi<int>(((local43 + 8.) * 4096.)), memory_order_relaxed);
        }
    }}}
}

[[kernel]]  void function16(vec<unsigned, 3> parameter25 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    unsigned __global44_ArrayLength = __ArgumentBuffer_0.__global44_ArrayLength;
    const device array<vec<float, 4>, 1>& global40 = __ArgumentBuffer_0.global40;
    const device array<vec<float, 4>, 1>& global44 = __ArgumentBuffer_0.global44;
    unsigned __global40_ArrayLength = __ArgumentBuffer_0.__global40_ArrayLength;
    const device array<float, 1>& global41 = __ArgumentBuffer_0.global41;
    unsigned __global43_ArrayLength = __ArgumentBuffer_0.__global43_ArrayLength;
    unsigned __global41_ArrayLength = __ArgumentBuffer_0.__global41_ArrayLength;
    device array<atomic_int, 1>& global33 = __ArgumentBuffer_0.global33;
    const device array<vec<float, 4>, 1>& global43 = __ArgumentBuffer_0.global43;
    const constant __type0_Packed& global31 = __ArgumentBuffer_0.global31;
    unsigned __global32_ArrayLength = __ArgumentBuffer_0.__global32_ArrayLength;
    device array<atomic_int, 1>& global32 = __ArgumentBuffer_0.global32;
    unsigned __global42_ArrayLength = __ArgumentBuffer_0.__global42_ArrayLength;
    unsigned __global33_ArrayLength = __ArgumentBuffer_0.__global33_ArrayLength;
    const device array<vec<float, 4>, 1>& global42 = __ArgumentBuffer_0.global42;
    unsigned local96 = parameter25.x;
    if (((local96 >= global31.field4) || (global40[__wgslMin(local96, (__wgslDiv(__global40_ArrayLength, 16u) - 1u))].y < -500.))) {
        return;
    }
    vec<float, 3> local97 = global40[__wgslMin(local96, (__wgslDiv(__global40_ArrayLength, 16u) - 1u))].xyz;
    bool local98 = (global41[__wgslMin(((local96 * 12u) + 9u), (__wgslDiv(__global41_ArrayLength, 4u) - 1u))] > 0.);
    if ((!local98)) {
        if ((function5(local97, global31, global42, __global42_ArrayLength) > 0.)) {
            if (false) {
                function12(local97, global31, global33, __global33_ArrayLength);
            } else {
                function15(local97, global31, global33, __global33_ArrayLength, (10u), global32, __global32_ArrayLength);
            }
        }
        return;
    }
    if (false) {
        return;
    }
    if (false) {
        function10(((local97 / global31.field1) * float(global31.field5)), function8(local96, global41, __global41_ArrayLength), function9(local96, global41, __global41_ArrayLength), global31, (10u), global32, __global32_ArrayLength);
        return;
    }
    vec<float, 3> local99 = ((local97 / global31.field1) * float(global31.field5));
    vec<unsigned, 3> local100 = min(__wgslFtoi<vec<unsigned, 3>>((local97 / global31.field1)), (__unpack(global31.field0) - 1u));
    vec<unsigned, 3> local101 = (__unpack(global31.field0) + 1u);
    float local102 = global42[__wgslMin((local100.x + (local101.x * (local100.y + (local101.y * local100.z)))), (__wgslDiv(__global42_ArrayLength, 16u) - 1u))].x;
    function7(local99, local102, global31, global33, __global33_ArrayLength, (10u), global32, __global32_ArrayLength);
    vec<float, 4> local103 = global44[__wgslMin(local96, (__wgslDiv(__global44_ArrayLength, 16u) - 1u))];
    float local104 = length(local103.xyz);
    vec<int, 3> local105 = __wgslAddInt(vec<int, 3>(__unpack(global31.field0)), 1);
    float local106 = float(global31.field5);
    if ((local104 > 0.)) {
        vec<float, 3> local107 = (local103.xyz / local104);
        float local108 = ((local103.w / global31.field1) * local106);
        vec<int, 3> local109 = __wgslFtoi<vec<int, 3>>(floor(((local99 + (local107 * (local108 + 0.30000001192092896))) / local106)));
        bool local110 = ((((max(abs(local107.x), max(abs(local107.y), abs(local107.z))) > 0.949999988079071) && all((local109 >= vec<int, 3>(0, 0, 0)))) && all((local109 < vec<int, 3>(__unpack(global31.field0))))) && (global43[__wgslMin(unsigned(__wgslAddInt(local109.x, __wgslMulInt(local105.x, __wgslAddInt(local109.y, __wgslMulInt(local105.y, local109.z))))), (__wgslDiv(__global43_ArrayLength, 16u) - 1u))].x == 1.));
        if ((!local110)) {
            function11(local99, local107, local108, (local104 > 2.5), function8(local96, global41, __global41_ArrayLength), global31, (10u), global32, __global32_ArrayLength);
        }
    }
    vec<int, 3> local111 = __wgslFtoi<vec<int, 3>>(floor((local97 / global31.field1)));
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local112 = 0u; (local112 < 3u); local112++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local113 = 0; (local113 < 2); local113 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            vec<int, 3> local114 = local111;
            local114[__wgslMin(unsigned(local112), (3u - 1u))] = __wgslAddInt(local114[__wgslMin(unsigned(local112), (3u - 1u))], __wgslSubInt(__wgslMulInt(local113, 2), 1));
            if (((any((local114 < vec<int, 3>(0, 0, 0))) || any((local114 >= vec<int, 3>(__unpack(global31.field0))))) || (global43[__wgslMin(unsigned(__wgslAddInt(local114.x, __wgslMulInt(local105.x, __wgslAddInt(local114.y, __wgslMulInt(local105.y, local114.z))))), (__wgslDiv(__global43_ArrayLength, 16u) - 1u))].x != 1.))) {
                continue;
            }
            float local115 = (float(__wgslAddInt(local111[__wgslMin(unsigned(local112), (3u - 1u))], local113)) * local106);
            if ((abs((local99[__wgslMin(unsigned(local112), (3u - 1u))] - local115)) > 1.5)) {
                continue;
            }
            vec<float, 3> local116 = local99;
            local116[__wgslMin(unsigned(local112), (3u - 1u))] = ((2. * local115) - local99[__wgslMin(unsigned(local112), (3u - 1u))]);
            function7(local116, local102, global31, global33, __global33_ArrayLength, (10u), global32, __global32_ArrayLength);
        }}}
    }}}
}

