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
    device array<atomic_int, 1>& global47 [[id(1)]];
    unsigned __global47_ArrayLength [[id(2)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global38) == 1920);

static_assert(sizeof(__ArgumentBufferT_0_0::global47) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global47_ArrayLength) == 4);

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

unsigned function53(unsigned parameter102, unsigned parameter103, const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local124 = (__unpack(global38.field20) + 1u);
    return (((((local124.x * local124.y) * local124.z) * 20u) + (parameter102 * 128u)) + parameter103);
}

float function88(unsigned parameter150, unsigned parameter151, const constant __type1_Packed& global38, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength)
{
    return (float(atomic_exchange_explicit((&global47[__wgslMin(function53(parameter150, (119u + parameter151), global38), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), 0, memory_order_relaxed)) / 32768.);
}

float function54(unsigned parameter104, unsigned parameter105, const constant __type1_Packed& global38, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength)
{
    return as_type<float>(atomic_load_explicit((&global47[__wgslMin(function53(parameter104, parameter105, global38), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed));
}

vec<float, 3> function55(unsigned parameter106, unsigned parameter107, const constant __type1_Packed& global38, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength)
{
    return vec<float, 3>(function54(parameter106, parameter107, global38, global47, __global47_ArrayLength), function54(parameter106, (parameter107 + 1u), global38, global47, __global47_ArrayLength), function54(parameter106, (parameter107 + 2u), global38, global47, __global47_ArrayLength));
}

vec<float, 3> function64(unsigned parameter122, vec<float, 3> parameter123, const constant __type1_Packed& global38, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength)
{
    vec<float, 3> local133 = function55(parameter122, 16u, global38, global47, __global47_ArrayLength);
    vec<float, 3> local134 = function55(parameter122, 19u, global38, global47, __global47_ArrayLength);
    return vec<float, 3>((((local133.x * parameter123.x) + (local134.x * parameter123.y)) + (local134.z * parameter123.z)), (((local134.x * parameter123.x) + (local133.y * parameter123.y)) + (local134.y * parameter123.z)), (((local134.z * parameter123.x) + (local134.y * parameter123.y)) + (local133.z * parameter123.z)));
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

void function56(unsigned parameter108, unsigned parameter109, float parameter110, const constant __type1_Packed& global38, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength)
{
    atomic_store_explicit((&global47[__wgslMin(function53(parameter108, parameter109, global38), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), as_type<int>(parameter110), memory_order_relaxed);
}

void function57(unsigned parameter111, unsigned parameter112, vec<float, 3> parameter113, const constant __type1_Packed& global38, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength)
{
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local125 = 0u; (local125 < 3u); local125++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        function56(parameter111, (parameter112 + local125), parameter113[__wgslMin(unsigned(local125), (3u - 1u))], global38, global47, __global47_ArrayLength);
    }}}
}

vec<float, 3> function58(unsigned parameter114, const constant __type1_Packed& global38, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength)
{
    vec<unsigned, 3> local126 = (__unpack(global38.field20) + 1u);
    unsigned local127 = unsigned(atomic_load_explicit((&global47[__wgslMin(function53(parameter114, 0u, global38), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed));
    return vec<float, 3>(float(__wgslMod(local127, local126.x)), float(__wgslMod(__wgslDiv(local127, local126.x), local126.y)), float(__wgslDiv(local127, (local126.x * local126.y))));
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

vec<float, 3> function87(vec<float, 3> parameter148, vec<float, 3> parameter149)
{
    float local146 = __wgslDot(parameter149, parameter149);
    vec<float, 3> local147 = (parameter149 * ((0.5 + (local146 / 24.)) + ((local146 * local146) / 240.)));
    return (parameter148 + ((2. / (1. + __wgslDot(local147, local147))) * cross(local147, (parameter148 + cross(local147, parameter148)))));
}

[[kernel]]  void function89(vec<unsigned, 3> parameter152 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    unsigned __global47_ArrayLength = __ArgumentBuffer_0.__global47_ArrayLength;
    device array<atomic_int, 1>& global47 = __ArgumentBuffer_0.global47;
    const constant __type1_Packed& global38 = __ArgumentBuffer_0.global38;
    unsigned local148 = parameter152.x;
    if (((local148 >= 4096u) || (atomic_load_explicit((&global47[__wgslMin(function53(local148, 37u, global38), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed) == 0))) {
        return;
    }
    vec<float, 3> local149 = vec<float, 3>(function88(local148, 0u, global38, global47, __global47_ArrayLength), function88(local148, 1u, global38, global47, __global47_ArrayLength), function88(local148, 2u, global38, global47, __global47_ArrayLength));
    vec<float, 3> local150 = vec<float, 3>(function88(local148, 3u, global38, global47, __global47_ArrayLength), function88(local148, 4u, global38, global47, __global47_ArrayLength), function88(local148, 5u, global38, global47, __global47_ArrayLength));
    if ((atomic_load_explicit((&global47[__wgslMin(function53(local148, 1u, global38), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed) != 0)) {
        return;
    }
    float local151 = function54(local148, 15u, global38, global47, __global47_ArrayLength);
    vec<float, 3> local152 = (function55(local148, 5u, global38, global47, __global47_ArrayLength) + (local149 / local151));
    vec<float, 3> local153 = (function55(local148, 61u, global38, global47, __global47_ArrayLength) + local150);
    vec<float, 3> local154 = function64(local148, local153, global38, global47, __global47_ArrayLength);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local155 = 0; (local155 < 2); local155 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local156 = 0u; (local156 < 6u); local156++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            unsigned local157 = function53(local148, (64u + (local156 * 9u)), global38);
            float local158 = float(atomic_load_explicit((&global47[__wgslMin(local157, (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed));
            if ((local158 == 0.)) {
                continue;
            }
            vec<float, 3> local159 = (vec<float, 3>(float(atomic_load_explicit((&global47[__wgslMin((local157 + 1u), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed)), float(atomic_load_explicit((&global47[__wgslMin((local157 + 2u), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed)), float(atomic_load_explicit((&global47[__wgslMin((local157 + 3u), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed))) / (local158 * function78(global38)));
            float local160 = (float(atomic_load_explicit((&global47[__wgslMin((local157 + 4u), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed)) / (local158 * 65536.));
            vec<float, 3> local161 = vec<float, 3>(0., 0., 0.);
            local161[__wgslMin(__wgslDiv(local156, 2u), (3u - 1u))] = select(1., -1., ((local156 & 1u) == 1u));
            vec<float, 3> local162 = (local152 + cross(local154, local159));
            unsigned local163 = (local157 + 5u);
            float local164 = as_type<float>(atomic_load_explicit((&global47[__wgslMin(local163, (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed));
            float local165 = max((local164 - (__wgslDot(local162, local161) / ((1. / local151) + __wgslDot(local161, cross(function64(local148, cross(local159, local161), global38, global47, __global47_ArrayLength), local159))))), 0.);
            vec<float, 3> local166 = vec<float, 3>(as_type<float>(atomic_load_explicit((&global47[__wgslMin((local157 + 6u), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed)), as_type<float>(atomic_load_explicit((&global47[__wgslMin((local157 + 7u), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed)), as_type<float>(atomic_load_explicit((&global47[__wgslMin((local157 + 8u), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed)));
            vec<float, 3> local167 = (local162 - (__wgslDot(local162, local161) * local161));
            float local168 = length(local167);
            vec<float, 3> local169 = local166;
            if ((local168 > 9.999999717180685e-10)) {
                vec<float, 3> local170 = (local167 / local168);
                local169 = (local169 - (local167 / ((1. / local151) + __wgslDot(local170, cross(function64(local148, cross(local159, local170), global38, global47, __global47_ArrayLength), local159)))));
            }
            local169 = (local169 * min(1., ((local160 * local165) / max(length(local169), 9.999999682655225e-21))));
            atomic_store_explicit((&global47[__wgslMin(local163, (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), as_type<int>(local165), memory_order_relaxed);
            { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local171 = 0u; (local171 < 3u); local171++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
                atomic_store_explicit((&global47[__wgslMin(((local157 + 6u) + local171), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), as_type<int>(local169[__wgslMin(unsigned(local171), (3u - 1u))]), memory_order_relaxed);
            }}}
            vec<float, 3> local172 = ((((local165 - local164) * local161) + local169) - local166);
            local152 = (local152 + (local172 / local151));
            local153 = (local153 + cross(local159, local172));
            local154 = function64(local148, local153, global38, global47, __global47_ArrayLength);
        }}}
    }}}
    function57(local148, 5u, local152, global38, global47, __global47_ArrayLength);
    function57(local148, 61u, local153, global38, global47, __global47_ArrayLength);
    function57(local148, 8u, local154, global38, global47, __global47_ArrayLength);
    if (false) {
        return;
    }
    vec<float, 3> local173 = (local152 - function55(local148, 125u, global38, global47, __global47_ArrayLength));
    float local174 = (((length(function8(((function58(local148, global38, global47, __global47_ArrayLength) + function55(local148, 2u, global38, global47, __global47_ArrayLength)) * global38.field24), global38)) * global38.field23) * global38.field23) / global38.field24);
    function57(local148, 34u, (local173 * min(1., (local174 / max(length(local173), 9.999999717180685e-10)))), global38, global47, __global47_ArrayLength);
    function57(local148, 11u, function87(function64(local148, function87(local153, (-local154)), global38, global47, __global47_ArrayLength), local154), global38, global47, __global47_ArrayLength);
}

