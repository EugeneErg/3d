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
    device array<vec<float, 4>, 1>& global45 [[id(1)]];
    device array<atomic_int, 1>& global46 [[id(2)]];
    device array<vec<float, 4>, 1>& global47 [[id(3)]];
    device array<vec<float, 4>, 1>& global48 [[id(4)]];
    device array<vec<float, 4>, 1>& global49 [[id(5)]];
    unsigned __global45_ArrayLength [[id(6)]];
    unsigned __global46_ArrayLength [[id(7)]];
    unsigned __global47_ArrayLength [[id(8)]];
    unsigned __global48_ArrayLength [[id(9)]];
    unsigned __global49_ArrayLength [[id(10)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global38) == 1920);

static_assert(sizeof(__ArgumentBufferT_0_0::global45) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global46) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global47) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global48) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global49) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::__global45_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global46_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global47_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global48_ArrayLength) == 4);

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

template <typename T> T __wgslSqrt(T value) { return sqrt(select(value, T(0), value < T(0) || value > T(numeric_limits<T>::infinity()))); }unsigned function0(vec<unsigned, 3> parameter0, const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local0 = (__unpack(global38.field20) + 1u);
    return (parameter0.x + (local0.x * (parameter0.y + (local0.y * parameter0.z))));
}

float function52(unsigned parameter100, device array<atomic_int, 1>& global46, unsigned __global46_ArrayLength)
{
    return (float(atomic_exchange_explicit((&global46[__wgslMin(parameter100, (__wgslDiv(__global46_ArrayLength, 4u) - 1u))]), 0, memory_order_relaxed)) / 65536.);
}

float function12(vec<float, 3> parameter17, const constant __type1_Packed& global38)
{
    float local17 = (-__wgslDot(__unpack(global38.field22), parameter17));
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local18 = 0; (local18 < 4); local18 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<float, 3> local19 = (global38.field34[__wgslMin(unsigned(local18), (4u - 1u))].xyz - parameter17);
        local17 = (local17 - (global38.field34[__wgslMin(unsigned(local18), (4u - 1u))].w / __wgslSqrt((__wgslDot(local19, local19) + 0.0024999999441206455))));
    }}}
    return local17;
}

float function17(vec<float, 3> parameter26, float parameter27, unsigned parameter28, float parameter29, const constant __type1_Packed& global38)
{
    if ((global38.field27 <= 0.)) {
        return 0.;
    }
    float local25 = (length(cross((parameter26 - global38.field28.xyz), global38.field47.xyz)) / global38.field27);
    float local26 = ((global38.field47.w / parameter29) * global38.field23);
    return (max((1. - (local25 * local25)), 0.) * clamp((global38.field29[__wgslMin(parameter28, (4u - 1u))] - parameter27), (-local26), local26));
}

[[kernel]]  void function53(vec<unsigned, 3> parameter101 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    device array<atomic_int, 1>& global46 = __ArgumentBuffer_0.global46;
    unsigned __global46_ArrayLength = __ArgumentBuffer_0.__global46_ArrayLength;
    device array<vec<float, 4>, 1>& global47 = __ArgumentBuffer_0.global47;
    unsigned __global49_ArrayLength = __ArgumentBuffer_0.__global49_ArrayLength;
    device array<vec<float, 4>, 1>& global45 = __ArgumentBuffer_0.global45;
    unsigned __global47_ArrayLength = __ArgumentBuffer_0.__global47_ArrayLength;
    device array<vec<float, 4>, 1>& global49 = __ArgumentBuffer_0.global49;
    const constant __type1_Packed& global38 = __ArgumentBuffer_0.global38;
    unsigned __global48_ArrayLength = __ArgumentBuffer_0.__global48_ArrayLength;
    unsigned __global45_ArrayLength = __ArgumentBuffer_0.__global45_ArrayLength;
    device array<vec<float, 4>, 1>& global48 = __ArgumentBuffer_0.global48;
    if (any((parameter101 > __unpack(global38.field20)))) {
        return;
    }
    unsigned local124 = function0(parameter101, global38);
    vec<float, 3> local125 = vec<float, 3>(0., 0., 0.);
    vec<float, 3> local126 = vec<float, 3>(0., 0., 0.);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local127 = 0u; (local127 < 3u); local127++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        float local128 = function52((((local124 * 24u) + 0u) + local127), global46, __global46_ArrayLength);
        float local129 = function52((((local124 * 24u) + 3u) + local127), global46, __global46_ArrayLength);
        if ((local129 > 0.00009999999747378752)) {
            local125[__wgslMin(unsigned(local127), (3u - 1u))] = (local128 / local129);
            local126[__wgslMin(unsigned(local127), (3u - 1u))] = 1.;
        }
    }}}
    int local130 = atomic_exchange_explicit((&global46[__wgslMin(((local124 * 24u) + 7u), (__wgslDiv(__global46_ArrayLength, 4u) - 1u))]), 0, memory_order_relaxed);
    float local131 = function52(((local124 * 24u) + 8u), global46, __global46_ArrayLength);
    float local132 = function52(((local124 * 24u) + 9u), global46, __global46_ArrayLength);
    float local133 = function52(((local124 * 24u) + 6u), global46, __global46_ArrayLength);
    float local134 = ((local132 + local133) / global38.field25);
    float local135 = select(0., (local131 / local132), (local132 > 0.00009999999747378752));
    float local136 = select(0., 1., (local130 > 0));
    if ((any((parameter101 == __unpack(global38.field20))) || (global49[__wgslMin(local124, (__wgslDiv(__global49_ArrayLength, 16u) - 1u))].x == 1.))) {
        local136 = 2.;
    } else if ((global49[__wgslMin(local124, (__wgslDiv(__global49_ArrayLength, 16u) - 1u))].x == 2.)) {
        local136 = 3.;
    }
    global48[__wgslMin(local124, (__wgslDiv(__global48_ArrayLength, 16u) - 1u))] = vec<float, 4>(local125, local136);
    global45[__wgslMin(local124, (__wgslDiv(__global45_ArrayLength, 16u) - 1u))].z = local135;
    if ((global49[__wgslMin(local124, (__wgslDiv(__global49_ArrayLength, 16u) - 1u))].x == 0.)) {
        global49[__wgslMin(local124, (__wgslDiv(__global49_ArrayLength, 16u) - 1u))].w = select((local132 / global38.field25), (-1. - (local133 / global38.field25)), ((local132 == 0.) && (local133 > 0.)));
    }
    vec<float, 3> local137 = vec<float, 3>(0., 0., 0.);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local138 = 0u; (local138 < 3u); local138++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<float, 3> local139 = ((vec<float, 3>(parameter101) + 0.5) * global38.field24);
        vec<float, 3> local140 = local139;
        local140[__wgslMin(unsigned(local138), (3u - 1u))] = (local140[__wgslMin(unsigned(local138), (3u - 1u))] - global38.field24);
        local137[__wgslMin(unsigned(local138), (3u - 1u))] = (local125[__wgslMin(unsigned(local138), (3u - 1u))] + (((function12(local140, global38) - function12(local139, global38)) / global38.field24) * global38.field23));
    }}}
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local141 = 0u; (local141 < 3u); local141++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<float, 3> local142 = ((vec<float, 3>(parameter101) + 0.5) * global38.field24);
        local142[__wgslMin(unsigned(local141), (3u - 1u))] = (local142[__wgslMin(unsigned(local141), (3u - 1u))] - (0.5 * global38.field24));
        local137[__wgslMin(unsigned(local141), (3u - 1u))] = (local137[__wgslMin(unsigned(local141), (3u - 1u))] + function17(local142, local137[__wgslMin(unsigned(local141), (3u - 1u))], local141, select(1., local135, (local135 > 0.)), global38));
    }}}
    global47[__wgslMin(local124, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))] = vec<float, 4>((local137 * local126), local134);
}

