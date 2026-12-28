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
    device array<vec<float, 4>, 1>& global51 [[id(1)]];
    device array<vec<float, 4>, 1>& global46 [[id(2)]];
    device array<vec<float, 4>, 1>& global47 [[id(3)]];
    device array<type6, 1>& global72 [[id(4)]];
    device array<vec<float, 4>, 1>& global73 [[id(5)]];
    unsigned __global51_ArrayLength [[id(6)]];
    unsigned __global46_ArrayLength [[id(7)]];
    unsigned __global47_ArrayLength [[id(8)]];
    unsigned __global72_ArrayLength [[id(9)]];
    unsigned __global73_ArrayLength [[id(10)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global38) == 1920);

static_assert(sizeof(__ArgumentBufferT_0_0::global51) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global46) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global47) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global72) == 144);

static_assert(sizeof(__ArgumentBufferT_0_0::global73) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::__global51_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global46_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global47_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global72_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global73_ArrayLength) == 4);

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

unsigned function0(vec<unsigned, 3> parameter0, const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local0 = (__unpack(global38.field20) + 1u);
    return (parameter0.x + (local0.x * (parameter0.y + (local0.y * parameter0.z))));
}

bool function2(float parameter1)
{
    return ((parameter1 == 0.) || (parameter1 == 3.));
}

float function61(unsigned parameter118, device array<vec<float, 4>, 1>& global46, unsigned __global46_ArrayLength, device array<vec<float, 4>, 1>& global47, unsigned __global47_ArrayLength)
{
    return clamp((1. - global46[__wgslMin(parameter118, (__wgslDiv(__global46_ArrayLength, 16u) - 1u))].w), select(0., 0.5, function2(global47[__wgslMin(parameter118, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w)), 1.);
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

unsigned function76(vec<unsigned, 3> parameter150, unsigned parameter151, const constant __type1_Packed& global38, device array<vec<float, 4>, 1>& global47, unsigned __global47_ArrayLength)
{
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local136 = 0u; (local136 < 6u); local136++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        unsigned local137 = function59(parameter150, parameter151, local136, global38);
        if (((local137 != parameter151) && function2(global47[__wgslMin(local137, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w))) {
            return local137;
        }
    }}}
    return parameter151;
}

float function24(thread type3* parameter39, const constant __type1_Packed& global38)
{
    float local29 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local30 = 0u; (local30 < global38.field33); local30++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local29 = (local29 + (*parameter39).field54[__wgslMin(unsigned(local30), (8u - 1u))]);
    }}}
    return local29;
}

float function28(unsigned parameter46, const constant __type1_Packed& global38)
{
    return global38.field49[__wgslMin(__wgslDiv(parameter46, 4u), (2u - 1u))][__wgslMin(__wgslMod(parameter46, 4u), (4u - 1u))];
}

float function29(const constant __type1_Packed& global38)
{
    float local40 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local41 = 0u; (local41 < global38.field33); local41++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local40 = (local40 + (function28(local41, global38) * global38.field48[__wgslMin(unsigned(local41), (8u - 1u))].field1));
    }}}
    return ((101325. / (8.314000129699707 * global38.field39)) * local40);
}

[[kernel]]  void function80(vec<unsigned, 3> parameter157 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    unsigned __global72_ArrayLength = __ArgumentBuffer_0.__global72_ArrayLength;
    unsigned __global73_ArrayLength = __ArgumentBuffer_0.__global73_ArrayLength;
    device array<vec<float, 4>, 1>& global73 = __ArgumentBuffer_0.global73;
    unsigned __global51_ArrayLength = __ArgumentBuffer_0.__global51_ArrayLength;
    device array<vec<float, 4>, 1>& global46 = __ArgumentBuffer_0.global46;
    device array<type6, 1>& global72 = __ArgumentBuffer_0.global72;
    device array<vec<float, 4>, 1>& global51 = __ArgumentBuffer_0.global51;
    unsigned __global47_ArrayLength = __ArgumentBuffer_0.__global47_ArrayLength;
    const constant __type1_Packed& global38 = __ArgumentBuffer_0.global38;
    unsigned __global46_ArrayLength = __ArgumentBuffer_0.__global46_ArrayLength;
    device array<vec<float, 4>, 1>& global47 = __ArgumentBuffer_0.global47;
    if (any((parameter157 >= __unpack(global38.field20)))) {
        return;
    }
    unsigned local146 = function0(parameter157, global38);
    if ((!function2(global47[__wgslMin(local146, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w))) {
        global73[__wgslMin(local146, (__wgslDiv(__global73_ArrayLength, 16u) - 1u))] = vec<float, 4>(0., 0., 0., 0.);
        return;
    }
    float local147 = function61(local146, global46, __global46_ArrayLength, global47, __global47_ArrayLength);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local148 = 0u; (local148 < 6u); local148++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        unsigned local149 = function59(parameter157, local146, local148, global38);
        if (((local149 == local146) || (global47[__wgslMin(local149, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w != 1.))) {
            continue;
        }
        vec<unsigned, 3> local150 = parameter157;
        if ((local148 < 3u)) {
            local150[__wgslMin(unsigned(local148), (3u - 1u))] = (local150[__wgslMin(unsigned(local148), (3u - 1u))] - 1u);
        } else {
            local150[__wgslMin((local148 - 3u), (3u - 1u))] = (local150[__wgslMin((local148 - 3u), (3u - 1u))] + 1u);
        }
        if ((function76(local150, local149, global38, global47, __global47_ArrayLength) == local146)) {
            local147 = (local147 + function61(local149, global46, __global46_ArrayLength, global47, __global47_ArrayLength));
        }
    }}}
    type3 local151 = global72[__wgslMin(local146, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field69;
    type3 local152 = global72[__wgslMin(local146, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field71;
    float local153 = ((global38.field24 * global38.field24) * global38.field24);
    float local154 = ((function24((&local151), global38) + max(function24((&local152), global38), 0.)) / max((global51[__wgslMin(local146, (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].y * local153), 9.999999682655225e-21));
    global73[__wgslMin(local146, (__wgslDiv(__global73_ArrayLength, 16u) - 1u))].y = select(function29(global38), clamp(local154, 0.05000000074505806, 50.), (global51[__wgslMin(local146, (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].y > 0.019999999552965164));
    global73[__wgslMin(local146, (__wgslDiv(__global73_ArrayLength, 16u) - 1u))].z = local147;
}

