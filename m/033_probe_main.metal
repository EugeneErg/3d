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
    vec<float, 3> field69;
    vec<unsigned, 3> field70;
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
    device array<atomic_int, 1>& global50 [[id(2)]];
    device array<atomic_int, 1>& global76 [[id(3)]];
    device array<type3, 1>& global77 [[id(4)]];
    device array<vec<float, 4>, 1>& global46 [[id(5)]];
    unsigned __global45_ArrayLength [[id(6)]];
    unsigned __global50_ArrayLength [[id(7)]];
    unsigned __global76_ArrayLength [[id(8)]];
    unsigned __global77_ArrayLength [[id(9)]];
    unsigned __global46_ArrayLength [[id(10)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global38) == 1920);

static_assert(sizeof(__ArgumentBufferT_0_0::global45) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global50) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global76) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global77) == 48);

static_assert(sizeof(__ArgumentBufferT_0_0::global46) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::__global45_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global50_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global76_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global77_ArrayLength) == 4);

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
template <typename T> T __wgslSqrt(T value) { return sqrt(select(value, T(0), value < T(0) || value > T(numeric_limits<T>::infinity()))); }float function24(thread type3* parameter39, const constant __type1_Packed& global38)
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

int function87(unsigned parameter148, device array<type3, 1>& global77, unsigned __global77_ArrayLength)
{
    return __wgslAddInt(__wgslFtoi<int>(abs(global77[__wgslMin(parameter148, (__wgslDiv(__global77_ArrayLength, 48u) - 1u))].field57)), 1);
}

unsigned function55(unsigned parameter104, unsigned parameter105)
{
    return ((parameter104 * 20u) + parameter105);
}

unsigned function88(unsigned parameter149, int parameter150, device array<atomic_int, 1>& global50, unsigned __global50_ArrayLength)
{
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local155 = 0u; (local155 < 3u); local155++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        if ((atomic_load_explicit((&global50[__wgslMin(function55(parameter149, ((local155 * 4u) + 1u)), (__wgslDiv(__global50_ArrayLength, 4u) - 1u))]), memory_order_relaxed) == parameter150)) {
            return local155;
        }
    }}}
    return 3u;
}

int function63(unsigned parameter120, unsigned parameter121, device array<atomic_int, 1>& global50, unsigned __global50_ArrayLength)
{
    int local143 = atomic_load_explicit((&global50[__wgslMin(function55(parameter120, ((parameter121 * 4u) + 3u)), (__wgslDiv(__global50_ArrayLength, 4u) - 1u))]), memory_order_relaxed);
    if ((local143 <= 0)) {
        return 0;
    }
    return atomic_load_explicit((&global50[__wgslMin(((unsigned(__wgslSubInt(local143, 1)) - 3u) + 4u), (__wgslDiv(__global50_ArrayLength, 4u) - 1u))]), memory_order_relaxed);
}

int function89(unsigned parameter151, const constant __type1_Packed& global38, device array<type3, 1>& global77, unsigned __global77_ArrayLength, device array<atomic_int, 1>& global50, unsigned __global50_ArrayLength, device array<vec<float, 4>, 1>& global45, unsigned __global45_ArrayLength)
{
    if (((parameter151 >= global38.field21) || (global45[__wgslMin(parameter151, (__wgslDiv(__global45_ArrayLength, 16u) - 1u))].y < -500.))) {
        return 0;
    }
    type3 local156 = global77[__wgslMin(parameter151, (__wgslDiv(__global77_ArrayLength, 48u) - 1u))];
    if ((!function35((&local156), global38))) {
        return 0;
    }
    unsigned local157 = function0(function3(global45[__wgslMin(parameter151, (__wgslDiv(__global45_ArrayLength, 16u) - 1u))].xyz, global38), global38);
    unsigned local158 = function88(local157, function87(parameter151, global77, __global77_ArrayLength), global50, __global50_ArrayLength);
    if ((local158 == 3u)) {
        return 0;
    }
    return function63(local157, local158, global50, __global50_ArrayLength);
}

unsigned function56(unsigned parameter106, unsigned parameter107, const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local137 = (__unpack(global38.field20) + 1u);
    return (((((local137.x * local137.y) * local137.z) * 20u) + (parameter106 * 128u)) + parameter107);
}

vec<float, 3> function61(unsigned parameter118, const constant __type1_Packed& global38, device array<atomic_int, 1>& global50, unsigned __global50_ArrayLength)
{
    vec<unsigned, 3> local139 = (__unpack(global38.field20) + 1u);
    unsigned local140 = unsigned(atomic_load_explicit((&global50[__wgslMin(function56(parameter118, 0u, global38), (__wgslDiv(__global50_ArrayLength, 4u) - 1u))]), memory_order_relaxed));
    return vec<float, 3>(float(__wgslMod(local140, local139.x)), float(__wgslMod(__wgslDiv(local140, local139.x), local139.y)), float(__wgslDiv(local140, (local139.x * local139.y))));
}

float function57(unsigned parameter108, unsigned parameter109, const constant __type1_Packed& global38, device array<atomic_int, 1>& global50, unsigned __global50_ArrayLength)
{
    return as_type<float>(atomic_load_explicit((&global50[__wgslMin(function56(parameter108, parameter109, global38), (__wgslDiv(__global50_ArrayLength, 4u) - 1u))]), memory_order_relaxed));
}

vec<float, 3> function58(unsigned parameter110, unsigned parameter111, const constant __type1_Packed& global38, device array<atomic_int, 1>& global50, unsigned __global50_ArrayLength)
{
    return vec<float, 3>(function57(parameter110, parameter111, global38, global50, __global50_ArrayLength), function57(parameter110, (parameter111 + 1u), global38, global50, __global50_ArrayLength), function57(parameter110, (parameter111 + 2u), global38, global50, __global50_ArrayLength));
}

vec<float, 3> function90(vec<float, 3> parameter152, vec<float, 3> parameter153)
{
    float local159 = __wgslDot(parameter153, parameter153);
    vec<float, 3> local160 = (parameter153 * ((0.5 + (local159 / 24.)) + ((local159 * local159) / 240.)));
    return (parameter152 + ((2. / (1. + __wgslDot(local160, local160))) * cross(local160, (parameter152 + cross(local160, parameter152)))));
}

bool function52(unsigned parameter100, thread bool& global47, device array<vec<float, 4>, 1>& global46, unsigned __global46_ArrayLength)
{
    return ((global47 && (global46[__wgslMin(parameter100, (__wgslDiv(__global46_ArrayLength, 16u) - 1u))].x == 0.)) && (global46[__wgslMin(parameter100, (__wgslDiv(__global46_ArrayLength, 16u) - 1u))].w < -1.75));
}

type6 function53(vec<float, 3> parameter101, vec<float, 3> parameter102, const constant __type1_Packed& global38, thread bool& global47, device array<vec<float, 4>, 1>& global46, unsigned __global46_ArrayLength)
{
    type6 local124 = type6({
        parameter101,
        vec<unsigned, 3>(0u, 0u, 0u),
    });
    vec<float, 3> local125 = (vec<float, 3>(__unpack(global38.field20)) * global38.field24);
    float local126 = (global38.field24 * 0.019999999552965164);
    unsigned local127 = min((1u + __wgslFtoi<unsigned>(((length(parameter102) / global38.field24) * 2.))), 8u);
    vec<float, 3> local128 = (parameter102 / float(local127));
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local129 = 0u; (local129 < 3u); local129++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local130 = 0u; (local130 < local127); local130++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            float local131 = local124.field69[__wgslMin(unsigned(local129), (3u - 1u))];
            local124.field69[__wgslMin(unsigned(local129), (3u - 1u))] = (local124.field69[__wgslMin(unsigned(local129), (3u - 1u))] + local128[__wgslMin(unsigned(local129), (3u - 1u))]);
            bool local132 = ((local124.field69[__wgslMin(unsigned(local129), (3u - 1u))] < local126) || (local124.field69[__wgslMin(unsigned(local129), (3u - 1u))] > (local125[__wgslMin(unsigned(local129), (3u - 1u))] - local126)));
            unsigned local133 = function0(function3(local124.field69, global38), global38);
            float local134 = global46[__wgslMin(local133, (__wgslDiv(__global46_ArrayLength, 16u) - 1u))].x;
            bool local135 = function52(local133, global47, global46, __global46_ArrayLength);
            if ((((local132 || (local134 == 1.)) || ((local134 == 2.) && (global38.field26 > 0.))) || local135)) {
                float local136 = select(((floor((local131 / global38.field24)) * global38.field24) + local126), (((floor((local131 / global38.field24)) + 1.) * global38.field24) - local126), (local128[__wgslMin(unsigned(local129), (3u - 1u))] > 0.));
                local124.field69[__wgslMin(unsigned(local129), (3u - 1u))] = clamp(local136, local126, (local125[__wgslMin(unsigned(local129), (3u - 1u))] - local126));
                local124.field70[__wgslMin(unsigned(local129), (3u - 1u))] = select(1u, 2u, local135);
                break;
            }
        }}}
    }}}
    return local124;
}

float function79(const constant __type1_Packed& global38)
{
    return float(max(global38.field20.x, max(global38.field20.y, global38.field20.z)));
}

float function80(float parameter144, const constant __type1_Packed& global38)
{
    return (536870912. / (float(global38.field21) * parameter144));
}

float function81(const constant __type1_Packed& global38)
{
    return function80(function79(global38), global38);
}

float function7(float parameter8, unsigned parameter9)
{
    unsigned local7 = (((as_type<unsigned>(parameter8) ^ (parameter9 * 2654435761u)) * 747796405u) + 2891336453u);
    unsigned local8 = (((local7 >> ((local7 >> 28u) + 4u)) ^ local7) * 277803737u);
    return (float((((local8 >> 22u) ^ local8) >> 16u)) / 65536.);
}

int function86(float parameter146, unsigned parameter147)
{
    return __wgslFtoi<int>(floor((parameter146 + function7(parameter146, parameter147))));
}

float function78(thread type3* parameter143, const constant __type1_Packed& global38)
{
    float local150 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local151 = 0u; (local151 < global38.field33); local151++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local150 = (local150 + ((*parameter143).field54[__wgslMin(unsigned(local151), (8u - 1u))] * __wgslSqrt(global38.field48[__wgslMin(unsigned(local151), (8u - 1u))].field18)));
    }}}
    return (local150 / max(function24(parameter143, global38), 1.0000000031710769e-30));
}

unsigned function69(unsigned parameter128)
{
    return parameter128;
}

[[kernel]]  void function91(vec<unsigned, 3> parameter154 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    bool global47 = false;
    unsigned __global46_ArrayLength = __ArgumentBuffer_0.__global46_ArrayLength;
    unsigned __global77_ArrayLength = __ArgumentBuffer_0.__global77_ArrayLength;
    device array<atomic_int, 1>& global50 = __ArgumentBuffer_0.global50;
    unsigned __global76_ArrayLength = __ArgumentBuffer_0.__global76_ArrayLength;
    unsigned __global50_ArrayLength = __ArgumentBuffer_0.__global50_ArrayLength;
    device array<vec<float, 4>, 1>& global46 = __ArgumentBuffer_0.global46;
    device array<type3, 1>& global77 = __ArgumentBuffer_0.global77;
    const constant __type1_Packed& global38 = __ArgumentBuffer_0.global38;
    unsigned __global45_ArrayLength = __ArgumentBuffer_0.__global45_ArrayLength;
    device array<vec<float, 4>, 1>& global45 = __ArgumentBuffer_0.global45;
    device array<atomic_int, 1>& global76 = __ArgumentBuffer_0.global76;
    unsigned local161 = parameter154.x;
    int local162 = function89(local161, global38, global77, __global77_ArrayLength, global50, __global50_ArrayLength, global45, __global45_ArrayLength);
    if ((local162 <= 0)) {
        return;
    }
    unsigned local163 = unsigned(__wgslSubInt(local162, 1));
    vec<float, 3> local164 = function61(local163, global38, global50, __global50_ArrayLength);
    vec<float, 3> local165 = function58(local163, 2u, global38, global50, __global50_ArrayLength);
    vec<float, 3> local166 = global45[__wgslMin(local161, (__wgslDiv(__global45_ArrayLength, 16u) - 1u))].xyz;
    vec<float, 3> local167 = (((local166 / global38.field24) - local164) - local165);
    vec<float, 3> local168 = ((((local164 + local165) + function58(local163, 5u, global38, global50, __global50_ArrayLength)) + function90(local167, function58(local163, 8u, global38, global50, __global50_ArrayLength))) * global38.field24);
    type6 local169 = function53(local166, (local168 - local166), global38, global47, global46, __global46_ArrayLength);
    type3 local170 = global77[__wgslMin(local161, (__wgslDiv(__global77_ArrayLength, 48u) - 1u))];
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local171 = 0u; (local171 < 3u); local171++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        float local172 = ((local168[__wgslMin(unsigned(local171), (3u - 1u))] - local169.field69[__wgslMin(unsigned(local171), (3u - 1u))]) / global38.field24);
        if ((abs(local172) <= 0.00009999999747378752)) {
            continue;
        }
        unsigned local173 = ((local171 * 2u) + unsigned((local172 > 0.)));
        if (false) {
            atomic_fetch_max_explicit((&global50[__wgslMin(function56(local163, (55u + local173), global38), (__wgslDiv(__global50_ArrayLength, 4u) - 1u))]), __wgslFtoi<int>((min(abs(local172), 4.) * 65536.)), memory_order_relaxed);
            continue;
        }
        vec<unsigned, 3> local174 = function3(local169.field69, global38);
        if ((local172 > 0.)) {
            local174[__wgslMin(unsigned(local171), (3u - 1u))] = min((local174[__wgslMin(unsigned(local171), (3u - 1u))] + 1u), (global38.field20[__wgslMin(unsigned(local171), (3u - 1u))] - 1u));
        } else {
            local174[__wgslMin(unsigned(local171), (3u - 1u))] = (max(local174[__wgslMin(unsigned(local171), (3u - 1u))], 1u) - 1u);
        }
        unsigned local175 = function56(local163, (64u + (local173 * 9u)), global38);
        atomic_fetch_add_explicit((&global50[__wgslMin(local175, (__wgslDiv(__global50_ArrayLength, 4u) - 1u))]), 1, memory_order_relaxed);
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local176 = 0u; (local176 < 3u); local176++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            atomic_fetch_add_explicit((&global50[__wgslMin(((local175 + 1u) + local176), (__wgslDiv(__global50_ArrayLength, 4u) - 1u))]), function86((local167[__wgslMin(unsigned(local176), (3u - 1u))] * function81(global38)), (local161 + local176)), memory_order_relaxed);
        }}}
        atomic_fetch_add_explicit((&global50[__wgslMin((local175 + 4u), (__wgslDiv(__global50_ArrayLength, 4u) - 1u))]), __wgslFtoi<int>(((function78((&local170), global38) * as_type<float>(atomic_load_explicit((&global76[__wgslMin(function69(function0(local174, global38)), (__wgslDiv(__global76_ArrayLength, 4u) - 1u))]), memory_order_relaxed))) * 65536.)), memory_order_relaxed);
    }}}
}

