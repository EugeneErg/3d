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
    device array<vec<float, 4>, 1>& global69 [[id(1)]];
    device array<atomic_int, 1>& global45 [[id(2)]];
    device array<vec<float, 4>, 1>& global70 [[id(3)]];
    device array<vec<float, 4>, 1>& global71 [[id(4)]];
    device array<vec<float, 4>, 1>& global72 [[id(5)]];
    unsigned __global69_ArrayLength [[id(6)]];
    unsigned __global45_ArrayLength [[id(7)]];
    unsigned __global70_ArrayLength [[id(8)]];
    unsigned __global71_ArrayLength [[id(9)]];
    unsigned __global72_ArrayLength [[id(10)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global38) == 1920);

static_assert(sizeof(__ArgumentBufferT_0_0::global69) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global45) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global70) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global71) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global72) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::__global69_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global45_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global70_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global71_ArrayLength) == 4);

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
 [[clang::always_inline]] static auto __wgslAddInt(T lhs, U rhs)
 {
 using V = decltype(lhs + rhs); return as_type<V>(make_unsigned_t<V>(lhs) + make_unsigned_t<V>(rhs)); }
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

unsigned function52(unsigned parameter100, unsigned parameter101)
{
    return ((parameter100 * 20u) + parameter101);
}

float function62(unsigned parameter119, unsigned parameter120, const constant __type1_Packed& global38, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength)
{
    if ((global38.field38 == 0.)) {
        return 0.;
    }
    return min((float(atomic_load_explicit((&global45[__wgslMin(function52(parameter119, (13u + parameter120)), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), memory_order_relaxed)) / (65536. * global38.field25)), 1.);
}

float function10(float parameter13, float parameter14)
{
    if (((parameter13 > 0.) && (parameter14 > 0.))) {
        return (0.5 * (parameter13 + parameter14));
    }
    return select(1., (parameter13 + parameter14), ((parameter13 + parameter14) > 0.));
}

float function9(float parameter11, float parameter12)
{
    float local12 = (parameter11 - 0.5);
    float local13 = (parameter12 - 0.5);
    float local14 = (local12 / max((local12 - local13), 0.00009999999747378752));
    return clamp(local14, 0.019999999552965164, 1.);
}

vec<float, 2> function65(vec<int, 3> parameter124, const constant __type1_Packed& global38, device array<vec<float, 4>, 1>& global69, unsigned __global69_ArrayLength, device array<vec<float, 4>, 1>& global71, unsigned __global71_ArrayLength)
{
    unsigned local135 = function0(vec<unsigned, 3>(clamp(parameter124, vec<int, 3>(0, 0, 0), __wgslSubInt(vec<int, 3>(__unpack(global38.field20)), 1))), global38);
    return select(vec<float, 2>(global69[__wgslMin(local135, (__wgslDiv(__global69_ArrayLength, 16u) - 1u))].w, 1.), vec<float, 2>(0., 0.), (global71[__wgslMin(local135, (__wgslDiv(__global71_ArrayLength, 16u) - 1u))].w == 2.));
}

float function66(vec<int, 3> parameter125, vec<int, 3> parameter126, const constant __type1_Packed& global38, device array<vec<float, 4>, 1>& global69, unsigned __global69_ArrayLength, device array<vec<float, 4>, 1>& global71, unsigned __global71_ArrayLength)
{
    vec<float, 2> local136 = function65(__wgslAddInt(parameter125, parameter126), global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength);
    if ((local136.y > 0.)) {
        return local136.x;
    }
    vec<float, 2> local137 = vec<float, 2>(0., 0.);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local138 = 0; (local138 < 3); local138 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        if ((parameter126[__wgslMin(unsigned(local138), (3u - 1u))] != 0)) {
            vec<int, 3> local139 = parameter126;
            local139[__wgslMin(unsigned(local138), (3u - 1u))] = 0;
            if (any((local139 != vec<int, 3>(0, 0, 0)))) {
                local137 = (local137 + function65(__wgslAddInt(parameter125, local139), global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength));
            }
        }
    }}}
    return select(global69[__wgslMin(function0(vec<unsigned, 3>(parameter125), global38), (__wgslDiv(__global69_ArrayLength, 16u) - 1u))].w, (local137.x / local137.y), (local137.y > 0.));
}

float function67(vec<unsigned, 3> parameter127, const constant __type1_Packed& global38, device array<vec<float, 4>, 1>& global69, unsigned __global69_ArrayLength, device array<vec<float, 4>, 1>& global71, unsigned __global71_ArrayLength)
{
    vec<int, 3> local140 = vec<int, 3>(parameter127);
    vec<int, 3> local141 = vec<int, 3>(1, 0, 0);
    vec<int, 3> local142 = vec<int, 3>(0, 1, 0);
    vec<int, 3> local143 = vec<int, 3>(0, 0, 1);
    float local144 = global69[__wgslMin(function0(parameter127, global38), (__wgslDiv(__global69_ArrayLength, 16u) - 1u))].w;
    vec<float, 3> local145 = vec<float, 3>(function66(local140, local141, global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength), function66(local140, local142, global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength), function66(local140, local143, global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength));
    vec<float, 3> local146 = vec<float, 3>(function66(local140, __wgslNegateInt(local141), global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength), function66(local140, __wgslNegateInt(local142), global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength), function66(local140, __wgslNegateInt(local143), global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength));
    vec<float, 3> local147 = ((local145 - local146) * 0.5);
    vec<float, 3> local148 = ((local145 + local146) - (2. * local144));
    float local149 = length(local147);
    if ((local149 < 0.05000000074505806)) {
        return 0.;
    }
    float local150 = ((((function66(local140, __wgslAddInt(local141, local142), global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength) - function66(local140, __wgslSubInt(local141, local142), global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength)) - function66(local140, __wgslAddInt(__wgslNegateInt(local141), local142), global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength)) + function66(local140, __wgslSubInt(__wgslNegateInt(local141), local142), global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength)) * 0.25);
    float local151 = ((((function66(local140, __wgslAddInt(local142, local143), global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength) - function66(local140, __wgslSubInt(local142, local143), global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength)) - function66(local140, __wgslAddInt(__wgslNegateInt(local142), local143), global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength)) + function66(local140, __wgslSubInt(__wgslNegateInt(local142), local143), global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength)) * 0.25);
    float local152 = ((((function66(local140, __wgslAddInt(local143, local141), global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength) - function66(local140, __wgslSubInt(local143, local141), global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength)) - function66(local140, __wgslAddInt(__wgslNegateInt(local143), local141), global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength)) + function66(local140, __wgslSubInt(__wgslNegateInt(local143), local141), global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength)) * 0.25);
    float local153 = (__wgslDot((local147 * local147), local148) + (2. * ((((local147.x * local147.y) * local150) + ((local147.y * local147.z) * local151)) + ((local147.z * local147.x) * local152))));
    return (clamp((((local153 / (local149 * local149)) - ((local148.x + local148.y) + local148.z)) / local149), -1., 1.) / global38.field24);
}

[[kernel]]  void function68(vec<unsigned, 3> parameter128 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    device array<atomic_int, 1>& global45 = __ArgumentBuffer_0.global45;
    unsigned __global71_ArrayLength = __ArgumentBuffer_0.__global71_ArrayLength;
    device array<vec<float, 4>, 1>& global70 = __ArgumentBuffer_0.global70;
    unsigned __global69_ArrayLength = __ArgumentBuffer_0.__global69_ArrayLength;
    unsigned __global72_ArrayLength = __ArgumentBuffer_0.__global72_ArrayLength;
    device array<vec<float, 4>, 1>& global69 = __ArgumentBuffer_0.global69;
    device array<vec<float, 4>, 1>& global72 = __ArgumentBuffer_0.global72;
    const constant __type1_Packed& global38 = __ArgumentBuffer_0.global38;
    unsigned __global45_ArrayLength = __ArgumentBuffer_0.__global45_ArrayLength;
    unsigned __global70_ArrayLength = __ArgumentBuffer_0.__global70_ArrayLength;
    device array<vec<float, 4>, 1>& global71 = __ArgumentBuffer_0.global71;
    if (any((parameter128 > __unpack(global38.field20)))) {
        return;
    }
    unsigned local154 = function0(parameter128, global38);
    vec<unsigned, 3> local155 = function1(global38);
    float local156 = global71[__wgslMin(local154, (__wgslDiv(__global71_ArrayLength, 16u) - 1u))].w;
    vec<float, 3> local157 = vec<float, 3>(0., 0., 0.);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local158 = 0u; (local158 < 3u); local158++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        float local159 = global72[__wgslMin(local154, (__wgslDiv(__global72_ArrayLength, 16u) - 1u))][__wgslMin(unsigned(local158), (4u - 1u))];
        global70[__wgslMin(local154, (__wgslDiv(__global70_ArrayLength, 16u) - 1u))][__wgslMin(unsigned(local158), (4u - 1u))] = (global70[__wgslMin(local154, (__wgslDiv(__global70_ArrayLength, 16u) - 1u))][__wgslMin(unsigned(local158), (4u - 1u))] + local159);
        global71[__wgslMin(local154, (__wgslDiv(__global71_ArrayLength, 16u) - 1u))][__wgslMin(unsigned(local158), (4u - 1u))] = select(0., local159, (function62(local154, local158, global38, global45, __global45_ArrayLength) >= 0.5));
    }}}
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local160 = 0u; (local160 < 3u); local160++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        if (((local156 == 2.) || (parameter128[__wgslMin(unsigned(local160), (3u - 1u))] == 0u))) {
            continue;
        }
        unsigned local161 = (local154 - local155[__wgslMin(unsigned(local160), (3u - 1u))]);
        float local162 = global71[__wgslMin(local161, (__wgslDiv(__global71_ArrayLength, 16u) - 1u))].w;
        if (((global69[__wgslMin(local154, (__wgslDiv(__global69_ArrayLength, 16u) - 1u))].w == 0.) && (global69[__wgslMin(local161, (__wgslDiv(__global69_ArrayLength, 16u) - 1u))].w == 0.))) {
            continue;
        }
        if ((local162 == 2.)) {
            continue;
        }
        if (((global38.field26 > 0.) && (((local156 == 1.) && (local162 == 3.)) || ((local156 == 3.) && (local162 == 1.))))) {
            continue;
        }
        local157[__wgslMin(unsigned(local160), (3u - 1u))] = (1. / function10(global69[__wgslMin(local154, (__wgslDiv(__global69_ArrayLength, 16u) - 1u))].z, global69[__wgslMin(local161, (__wgslDiv(__global69_ArrayLength, 16u) - 1u))].z));
        vec<unsigned, 3> local163 = parameter128;
        local163[__wgslMin(unsigned(local160), (3u - 1u))] = (local163[__wgslMin(unsigned(local160), (3u - 1u))] - 1u);
        if (((local156 == 1.) == (local162 == 1.))) {
            continue;
        }
        bool local164 = (local156 == 1.);
        local157[__wgslMin(unsigned(local160), (3u - 1u))] = (local157[__wgslMin(unsigned(local160), (3u - 1u))] / function9(global69[__wgslMin(select(local161, local154, local164), (__wgslDiv(__global69_ArrayLength, 16u) - 1u))].w, global69[__wgslMin(select(local154, local161, local164), (__wgslDiv(__global69_ArrayLength, 16u) - 1u))].w));
        if ((atomic_load_explicit((&global45[__wgslMin(function52(select(local161, local154, local164), 0u), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), memory_order_relaxed) > 0)) {
            continue;
        }
        float local165 = ((((global38.field35 * 0.5) * (function67(parameter128, global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength) + function67(local163, global38, global69, __global69_ArrayLength, global71, __global71_ArrayLength))) * global38.field23) / (global38.field30 * global38.field24));
        global70[__wgslMin(local154, (__wgslDiv(__global70_ArrayLength, 16u) - 1u))][__wgslMin(unsigned(local160), (4u - 1u))] = (global70[__wgslMin(local154, (__wgslDiv(__global70_ArrayLength, 16u) - 1u))][__wgslMin(unsigned(local160), (4u - 1u))] + (select((-local157[__wgslMin(unsigned(local160), (3u - 1u))]), local157[__wgslMin(unsigned(local160), (3u - 1u))], local164) * local165));
    }}}
    global72[__wgslMin(local154, (__wgslDiv(__global72_ArrayLength, 16u) - 1u))] = vec<float, 4>(local157, 0.);
}

