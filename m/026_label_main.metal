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
    device array<atomic_int, 1>& global73 [[id(2)]];
    unsigned __global47_ArrayLength [[id(3)]];
    unsigned __global73_ArrayLength [[id(4)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global38) == 1920);

static_assert(sizeof(__ArgumentBufferT_0_0::global47) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global73) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global47_ArrayLength) == 4);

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

template<typename T, typename U>
 [[clang::always_inline]] static auto __wgslSubInt(T lhs, U rhs)
 {
 using V = decltype(lhs - rhs); return as_type<V>(make_unsigned_t<V>(lhs) - make_unsigned_t<V>(rhs)); }
template<typename T, typename U>
 [[clang::always_inline]] static auto __wgslAddInt(T lhs, U rhs)
 {
 using V = decltype(lhs + rhs); return as_type<V>(make_unsigned_t<V>(lhs) + make_unsigned_t<V>(rhs)); }
unsigned function0(vec<unsigned, 3> parameter0, const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local0 = (__unpack(global38.field20) + 1u);
    return (parameter0.x + (local0.x * (parameter0.y + (local0.y * parameter0.z))));
}

unsigned function52(unsigned parameter100, unsigned parameter101)
{
    return ((parameter100 * 20u) + parameter101);
}

unsigned function65(const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local135 = (__unpack(global38.field20) + 1u);
    return ((local135.x * local135.y) * local135.z);
}

unsigned function67(unsigned parameter125, const constant __type1_Packed& global38)
{
    return (function65(global38) + parameter125);
}

int function88(unsigned parameter150, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength)
{
    return atomic_load_explicit((&global47[__wgslMin(parameter150, (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed);
}

int function89(int parameter151, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength)
{
    int local148 = parameter151;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local149 = 0; ((local149 < 4096) && (local148 > 0)); local149 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        int local150 = function88(unsigned(__wgslSubInt(local148, 1)), global47, __global47_ArrayLength);
        if ((local150 == local148)) {
            break;
        }
        local148 = local150;
    }}}
    return local148;
}

unsigned function53(unsigned parameter102, unsigned parameter103, const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local124 = (__unpack(global38.field20) + 1u);
    return (((((local124.x * local124.y) * local124.z) * 20u) + (parameter102 * 128u)) + parameter103);
}

void function90(unsigned parameter152, unsigned parameter153, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength)
{
    int local151 = __wgslAddInt(int(parameter152), 1);
    int local152 = __wgslAddInt(int(parameter153), 1);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local153 = 0; (local153 < 4096); local153 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local151 = function89(local151, global47, __global47_ArrayLength);
        local152 = function89(local152, global47, __global47_ArrayLength);
        if ((local151 == local152)) {
            break;
        }
        int local154 = max(local151, local152);
        int local155 = min(local151, local152);
        int local156 = atomic_fetch_min_explicit((&global47[__wgslMin(unsigned(__wgslSubInt(local154, 1)), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), local155, memory_order_relaxed);
        if ((local156 == local154)) {
            break;
        }
        local151 = local155;
        local152 = local156;
    }}}
}

void function91(unsigned parameter154, unsigned parameter155, unsigned parameter156, unsigned parameter157, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength)
{
    int local157 = atomic_load_explicit((&global47[__wgslMin(function52(parameter154, ((parameter155 * 4u) + 1u)), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed);
    int local158 = atomic_load_explicit((&global47[__wgslMin(function52(parameter156, ((parameter157 * 4u) + 1u)), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed);
    if ((((local157 > 0) && (local158 > 0)) && (((local157 == local158) || (local157 == 1)) || (local158 == 1)))) {
        function90(function52(parameter154, ((parameter155 * 4u) + 3u)), function52(parameter156, ((parameter157 * 4u) + 3u)), global47, __global47_ArrayLength);
    }
}

[[kernel]]  void function92(vec<unsigned, 3> parameter158 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    device array<atomic_int, 1>& global47 = __ArgumentBuffer_0.global47;
    unsigned __global47_ArrayLength = __ArgumentBuffer_0.__global47_ArrayLength;
    unsigned __global73_ArrayLength = __ArgumentBuffer_0.__global73_ArrayLength;
    const constant __type1_Packed& global38 = __ArgumentBuffer_0.global38;
    device array<atomic_int, 1>& global73 = __ArgumentBuffer_0.global73;
    if (any((parameter158 > __unpack(global38.field20)))) {
        return;
    }
    unsigned local159 = function0(parameter158, global38);
    if (false) {
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local160 = 0u; (local160 < 17u); local160++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            atomic_store_explicit((&global47[__wgslMin(function52(local159, local160), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), 0, memory_order_relaxed);
        }}}
        atomic_store_explicit((&global73[__wgslMin(function67(local159, global38), (__wgslDiv(__global73_ArrayLength, 4u) - 1u))]), 0, memory_order_relaxed);
        return;
    }
    if ((any((parameter158 >= __unpack(global38.field20))) || (atomic_load_explicit((&global47[__wgslMin(function52(local159, 0u), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed) == 0))) {
        return;
    }
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local161 = 0u; (local161 < 3u); local161++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        unsigned local162 = function52(local159, ((local161 * 4u) + 3u));
        if ((atomic_load_explicit((&global47[__wgslMin(function52(local159, ((local161 * 4u) + 1u)), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed) == 0)) {
            continue;
        }
        if (false) {
            atomic_store_explicit((&global47[__wgslMin(local162, (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), __wgslAddInt(int(local162), 1), memory_order_relaxed);
            continue;
        }
        if (false) {
            atomic_store_explicit((&global47[__wgslMin(local162, (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), function89(function88(local162, global47, __global47_ArrayLength), global47, __global47_ArrayLength), memory_order_relaxed);
            continue;
        }
        if (false) {
            if ((function88(local162, global47, __global47_ArrayLength) != __wgslAddInt(int(local162), 1))) {
                continue;
            }
            unsigned local163 = unsigned(atomic_fetch_add_explicit((&global47[__wgslMin(function53(4096u, 0u, global38), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), 1, memory_order_relaxed));
            if ((local163 >= 4096u)) {
                continue;
            }
            atomic_store_explicit((&global47[__wgslMin(function52(local159, ((local161 * 4u) + 4u)), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), __wgslAddInt(int(local163), 1), memory_order_relaxed);
            atomic_store_explicit((&global47[__wgslMin(function53(local163, 0u, global38), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), int(local159), memory_order_relaxed);
            continue;
        }
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local164 = (local161 + 1u); (local164 < 3u); local164++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            function91(local159, local161, local159, local164, global47, __global47_ArrayLength);
        }}}
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local165 = 0; (local165 < 13); local165 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            vec<int, 3> local166 = __wgslSubInt(__wgslAddInt(vec<int, 3>(parameter158), vec<int, 3>(__wgslMod(local165, 3), __wgslMod(__wgslDiv(local165, 3), 3), __wgslDiv(local165, 9))), 1);
            if ((any((local166 < vec<int, 3>(0, 0, 0))) || any((local166 >= vec<int, 3>(__unpack(global38.field20)))))) {
                continue;
            }
            unsigned local167 = function0(vec<unsigned, 3>(local166), global38);
            if ((atomic_load_explicit((&global47[__wgslMin(function52(local167, 0u), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed) == 0)) {
                continue;
            }
            { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local168 = 0u; (local168 < 3u); local168++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
                function91(local159, local161, local167, local168, global47, __global47_ArrayLength);
            }}}
        }}}
    }}}
}

