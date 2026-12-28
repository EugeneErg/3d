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
    device array<vec<float, 4>, 1>& global71 [[id(2)]];
    device array<atomic_int, 1>& global47 [[id(3)]];
    device array<type3, 1>& global74 [[id(4)]];
    device array<vec<float, 4>, 1>& global46 [[id(5)]];
    unsigned __global45_ArrayLength [[id(6)]];
    unsigned __global71_ArrayLength [[id(7)]];
    unsigned __global47_ArrayLength [[id(8)]];
    unsigned __global74_ArrayLength [[id(9)]];
    unsigned __global46_ArrayLength [[id(10)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global38) == 1920);

static_assert(sizeof(__ArgumentBufferT_0_0::global45) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global71) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global47) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global74) == 48);

static_assert(sizeof(__ArgumentBufferT_0_0::global46) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::__global45_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global71_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global47_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global74_ArrayLength) == 4);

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

template<typename T, typename U>
 [[clang::always_inline]] static auto __wgslAddInt(T lhs, U rhs)
 {
 using V = decltype(lhs + rhs); return as_type<V>(make_unsigned_t<V>(lhs) + make_unsigned_t<V>(rhs)); }
template<typename T, typename U>
 [[clang::always_inline]] static auto __wgslSubInt(T lhs, U rhs)
 {
 using V = decltype(lhs - rhs); return as_type<V>(make_unsigned_t<V>(lhs) - make_unsigned_t<V>(rhs)); }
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

vec<unsigned, 3> function3(vec<float, 3> parameter2, const constant __type1_Packed& global38)
{
    return __wgslFtoi<vec<unsigned, 3>>(clamp((parameter2 / global38.field24), vec<float, 3>(0., 0., 0.), (vec<float, 3>(__unpack(global38.field20)) - 0.0010000000474974513)));
}

unsigned function0(vec<unsigned, 3> parameter0, const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local0 = (__unpack(global38.field20) + 1u);
    return (parameter0.x + (local0.x * (parameter0.y + (local0.y * parameter0.z))));
}

int function84(unsigned parameter144, device array<type3, 1>& global74, unsigned __global74_ArrayLength)
{
    return __wgslAddInt(__wgslFtoi<int>(abs(global74[__wgslMin(parameter144, (__wgslDiv(__global74_ArrayLength, 48u) - 1u))].field57)), 1);
}

unsigned function52(unsigned parameter100, unsigned parameter101)
{
    return ((parameter100 * 20u) + parameter101);
}

unsigned function85(unsigned parameter145, int parameter146, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength)
{
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local142 = 0u; (local142 < 3u); local142++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        if ((atomic_load_explicit((&global47[__wgslMin(function52(parameter145, ((local142 * 4u) + 1u)), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed) == parameter146)) {
            return local142;
        }
    }}}
    return 3u;
}

int function60(unsigned parameter116, unsigned parameter117, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength)
{
    int local130 = atomic_load_explicit((&global47[__wgslMin(function52(parameter116, ((parameter117 * 4u) + 3u)), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed);
    if ((local130 <= 0)) {
        return 0;
    }
    return atomic_load_explicit((&global47[__wgslMin(((unsigned(__wgslSubInt(local130, 1)) - 3u) + 4u), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed);
}

int function86(unsigned parameter147, const constant __type1_Packed& global38, device array<type3, 1>& global74, unsigned __global74_ArrayLength, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength, device array<vec<float, 4>, 1>& global45, unsigned __global45_ArrayLength)
{
    if (((parameter147 >= global38.field21) || (global45[__wgslMin(parameter147, (__wgslDiv(__global45_ArrayLength, 16u) - 1u))].y < -500.))) {
        return 0;
    }
    type3 local143 = global74[__wgslMin(parameter147, (__wgslDiv(__global74_ArrayLength, 48u) - 1u))];
    if ((!function35((&local143), global38))) {
        return 0;
    }
    unsigned local144 = function0(function3(global45[__wgslMin(parameter147, (__wgslDiv(__global45_ArrayLength, 16u) - 1u))].xyz, global38), global38);
    unsigned local145 = function85(local144, function84(parameter147, global74, __global74_ArrayLength), global47, __global47_ArrayLength);
    if ((local145 == 3u)) {
        return 0;
    }
    return function60(local144, local145, global47, __global47_ArrayLength);
}

unsigned function53(unsigned parameter102, unsigned parameter103, const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local124 = (__unpack(global38.field20) + 1u);
    return (((((local124.x * local124.y) * local124.z) * 20u) + (parameter102 * 128u)) + parameter103);
}

vec<float, 3> function58(unsigned parameter114, const constant __type1_Packed& global38, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength)
{
    vec<unsigned, 3> local126 = (__unpack(global38.field20) + 1u);
    unsigned local127 = unsigned(atomic_load_explicit((&global47[__wgslMin(function53(parameter114, 0u, global38), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed));
    return vec<float, 3>(float(__wgslMod(local127, local126.x)), float(__wgslMod(__wgslDiv(local127, local126.x), local126.y)), float(__wgslDiv(local127, (local126.x * local126.y))));
}

float function76(const constant __type1_Packed& global38)
{
    return float(max(global38.field20.x, max(global38.field20.y, global38.field20.z)));
}

float function77(float parameter140, const constant __type1_Packed& global38)
{
    return (536870912. / (float(global38.field21) * parameter140));
}

float function78(const constant __type1_Packed& global38)
{
    return function77(function76(global38), global38);
}

float function7(float parameter8, unsigned parameter9)
{
    unsigned local7 = (((as_type<unsigned>(parameter8) ^ (parameter9 * 2654435761u)) * 747796405u) + 2891336453u);
    unsigned local8 = (((local7 >> ((local7 >> 28u) + 4u)) ^ local7) * 277803737u);
    return (float((((local8 >> 22u) ^ local8) >> 16u)) / 65536.);
}

int function83(float parameter142, unsigned parameter143)
{
    return __wgslFtoi<int>(floor((parameter142 + function7(parameter142, parameter143))));
}

void function88(unsigned parameter150, unsigned parameter151, float parameter152, unsigned parameter153, const constant __type1_Packed& global38, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength)
{
    atomic_fetch_add_explicit((&global47[__wgslMin(function53(parameter150, parameter151, global38), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), function83(parameter152, (parameter153 + parameter151)), memory_order_relaxed);
}

float function79(const constant __type1_Packed& global38)
{
    return function77(2.5, global38);
}

float function80(const constant __type1_Packed& global38)
{
    return function77((2.5 * function76(global38)), global38);
}

float function81(const constant __type1_Packed& global38)
{
    return function77((function76(global38) * function76(global38)), global38);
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

float function37(thread type3* parameter59, float parameter60, const constant __type1_Packed& global38)
{
    return (ceil((((function33(parameter59, parameter60, global38) * global38.field25) / ((global38.field24 * global38.field24) * global38.field24)) * 4096.)) / 4096.);
}

vec<unsigned, 3> function1(const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local1 = (__unpack(global38.field20) + 1u);
    return vec<unsigned, 3>(1u, local1.x, (local1.x * local1.y));
}

int function82(vec<unsigned, 3> parameter141, const constant __type1_Packed& global38, device array<vec<float, 4>, 1>& global46, unsigned __global46_ArrayLength)
{
    int local139 = 0;
    unsigned local140 = function0(parameter141, global38);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local141 = 0u; (local141 < 3u); local141++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local139 = __wgslAddInt(local139, __wgslAddInt(int(((parameter141[__wgslMin(unsigned(local141), (3u - 1u))] > 0u) && (global46[__wgslMin((local140 - function1(global38)[__wgslMin(unsigned(local141), (3u - 1u))]), (__wgslDiv(__global46_ArrayLength, 16u) - 1u))].x == 1.))), int((global46[__wgslMin((local140 + function1(global38)[__wgslMin(unsigned(local141), (3u - 1u))]), (__wgslDiv(__global46_ArrayLength, 16u) - 1u))].x == 1.))));
    }}}
    return local139;
}

[[kernel]]  void function89(vec<unsigned, 3> parameter154 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    unsigned __global46_ArrayLength = __ArgumentBuffer_0.__global46_ArrayLength;
    unsigned __global74_ArrayLength = __ArgumentBuffer_0.__global74_ArrayLength;
    device array<atomic_int, 1>& global47 = __ArgumentBuffer_0.global47;
    unsigned __global71_ArrayLength = __ArgumentBuffer_0.__global71_ArrayLength;
    device array<vec<float, 4>, 1>& global46 = __ArgumentBuffer_0.global46;
    unsigned __global47_ArrayLength = __ArgumentBuffer_0.__global47_ArrayLength;
    device array<vec<float, 4>, 1>& global71 = __ArgumentBuffer_0.global71;
    device array<type3, 1>& global74 = __ArgumentBuffer_0.global74;
    const constant __type1_Packed& global38 = __ArgumentBuffer_0.global38;
    unsigned __global45_ArrayLength = __ArgumentBuffer_0.__global45_ArrayLength;
    device array<vec<float, 4>, 1>& global45 = __ArgumentBuffer_0.global45;
    unsigned local148 = parameter154.x;
    int local149 = function86(local148, global38, global74, __global74_ArrayLength, global47, __global47_ArrayLength, global45, __global45_ArrayLength);
    if ((local149 <= 0)) {
        return;
    }
    unsigned local150 = unsigned(__wgslSubInt(local149, 1));
    type3 local151 = global74[__wgslMin(local148, (__wgslDiv(__global74_ArrayLength, 48u) - 1u))];
    float local152 = ((function24((&local151), global38) / global38.field32) * global38.field25);
    vec<float, 3> local153 = ((global45[__wgslMin(local148, (__wgslDiv(__global45_ArrayLength, 16u) - 1u))].xyz / global38.field24) - function58(local150, global38, global47, __global47_ArrayLength));
    vec<float, 3> local154 = ((vec<float, 3>(global71[__wgslMin((local148 * 3u), (__wgslDiv(__global71_ArrayLength, 16u) - 1u))].x, global71[__wgslMin(((local148 * 3u) + 1u), (__wgslDiv(__global71_ArrayLength, 16u) - 1u))].x, global71[__wgslMin(((local148 * 3u) + 2u), (__wgslDiv(__global71_ArrayLength, 16u) - 1u))].x) * global38.field23) / global38.field24);
    vec<float, 3> local155 = (((0.5 * vec<float, 3>((global71[__wgslMin(((local148 * 3u) + 2u), (__wgslDiv(__global71_ArrayLength, 16u) - 1u))].z - global71[__wgslMin(((local148 * 3u) + 1u), (__wgslDiv(__global71_ArrayLength, 16u) - 1u))].w), (global71[__wgslMin((local148 * 3u), (__wgslDiv(__global71_ArrayLength, 16u) - 1u))].w - global71[__wgslMin(((local148 * 3u) + 2u), (__wgslDiv(__global71_ArrayLength, 16u) - 1u))].y), (global71[__wgslMin(((local148 * 3u) + 1u), (__wgslDiv(__global71_ArrayLength, 16u) - 1u))].y - global71[__wgslMin((local148 * 3u), (__wgslDiv(__global71_ArrayLength, 16u) - 1u))].z))) * global38.field23) / 24.);
    vec<float, 3> local156 = (cross(local153, local154) + local155);
    vec<unsigned, 3> local157 = function3(global45[__wgslMin(local148, (__wgslDiv(__global45_ArrayLength, 16u) - 1u))].xyz, global38);
    unsigned local158 = (local148 ^ as_type<unsigned>(((global45[__wgslMin(local148, (__wgslDiv(__global45_ArrayLength, 16u) - 1u))].x + global45[__wgslMin(local148, (__wgslDiv(__global45_ArrayLength, 16u) - 1u))].y) + global45[__wgslMin(local148, (__wgslDiv(__global45_ArrayLength, 16u) - 1u))].z)));
    function88(local150, 37u, (local152 * function78(global38)), local158, global38, global47, __global47_ArrayLength);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local159 = 0u; (local159 < 3u); local159++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        function88(local150, (38u + local159), ((local152 * local153[__wgslMin(unsigned(local159), (3u - 1u))]) * function78(global38)), local158, global38, global47, __global47_ArrayLength);
        function88(local150, (41u + local159), ((local152 * local154[__wgslMin(unsigned(local159), (3u - 1u))]) * function79(global38)), local158, global38, global47, __global47_ArrayLength);
        function88(local150, (44u + local159), ((local152 * local156[__wgslMin(unsigned(local159), (3u - 1u))]) * function80(global38)), local158, global38, global47, __global47_ArrayLength);
        function88(local150, (47u + local159), (((local152 * local153[__wgslMin(unsigned(local159), (3u - 1u))]) * local153[__wgslMin(unsigned(local159), (3u - 1u))]) * function81(global38)), local158, global38, global47, __global47_ArrayLength);
        function88(local150, (50u + local159), (((local152 * local153[__wgslMin(unsigned(local159), (3u - 1u))]) * local153[__wgslMin(__wgslMod((local159 + 1u), 3u), (3u - 1u))]) * function81(global38)), local158, global38, global47, __global47_ArrayLength);
    }}}
    function88(local150, 53u, (function37((&local151), function30((&local151), global38), global38) * function78(global38)), local158, global38, global47, __global47_ArrayLength);
    if (((local151.field56 == 2.) && (function82(local157, global38, global46, __global46_ArrayLength) > 0))) {
        atomic_fetch_add_explicit((&global47[__wgslMin(function53(local150, 54u, global38), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), 1, memory_order_relaxed);
    }
}

