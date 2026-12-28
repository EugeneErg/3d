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
    device array<atomic_int, 1>& global45 [[id(2)]];
    device array<vec<float, 4>, 1>& global46 [[id(3)]];
    device array<vec<float, 4>, 1>& global47 [[id(4)]];
    device array<type6, 1>& global72 [[id(5)]];
    device array<float, 1>& global49 [[id(6)]];
    device array<vec<float, 4>, 1>& global50 [[id(7)]];
    unsigned __global51_ArrayLength [[id(8)]];
    unsigned __global45_ArrayLength [[id(9)]];
    unsigned __global46_ArrayLength [[id(10)]];
    unsigned __global47_ArrayLength [[id(11)]];
    unsigned __global72_ArrayLength [[id(12)]];
    unsigned __global49_ArrayLength [[id(13)]];
    unsigned __global50_ArrayLength [[id(14)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global38) == 1920);

static_assert(sizeof(__ArgumentBufferT_0_0::global51) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global45) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global46) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global47) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global72) == 144);

static_assert(sizeof(__ArgumentBufferT_0_0::global49) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global50) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::__global51_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global45_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global46_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global47_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global72_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global49_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global50_ArrayLength) == 4);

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

float function22(unsigned parameter35, float parameter36, const constant __type1_Packed& global38)
{
    type0 local27 = global38.field48[__wgslMin(parameter35, (8u - 1u))];
    return (((local27.field4 + (local27.field7 * (local27.field3 - local27.field2))) + local27.field5) + (local27.field8 * (parameter36 - local27.field3)));
}

float function27(thread type3* parameter44, thread type3* parameter45, const constant __type1_Packed& global38)
{
    float local34 = (*parameter44).field55;
    float local35 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local36 = 0u; (local36 < global38.field33); local36++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        type0 local37 = global38.field48[__wgslMin(unsigned(local36), (8u - 1u))];
        float local38 = max((*parameter44).field54[__wgslMin(unsigned(local36), (8u - 1u))], 0.);
        float local39 = max((*parameter45).field54[__wgslMin(unsigned(local36), (8u - 1u))], 0.);
        local34 = (local34 - ((local38 * function22(local36, 0., global38)) + (local39 * (local37.field4 - (local37.field7 * local37.field2)))));
        local35 = (local35 + ((local38 * local37.field8) + (local39 * local37.field7)));
    }}}
    return select(global38.field39, clamp((local34 / max(local35, 9.999999682655225e-21)), 1., 4000.), (local35 > global38.field43));
}

float function25(thread type3* parameter40, const constant __type1_Packed& global38)
{
    float local31 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local32 = 0u; (local32 < global38.field33); local32++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local31 = (local31 + (max((*parameter40).field54[__wgslMin(unsigned(local32), (8u - 1u))], 0.) / global38.field48[__wgslMin(unsigned(local32), (8u - 1u))].field1));
    }}}
    return local31;
}

float function77(thread type3* parameter152, float parameter153, const constant __type1_Packed& global38)
{
    return (((function25(parameter152, global38) * 8.314000129699707) * parameter153) / (((101325. * global38.field24) * global38.field24) * global38.field24));
}

float function20(const constant __type1_Packed& global38)
{
    return ((global38.field30 * global38.field24) / global38.field23);
}

float function21(float parameter34, const constant __type1_Packed& global38)
{
    return max(((global38.field31 * 101325.) + (parameter34 * function20(global38))), 0.);
}

float function19(float parameter32, float parameter33)
{
    return ((parameter32 * 101325.) / max(parameter33, 1.));
}

float function61(unsigned parameter118, device array<vec<float, 4>, 1>& global46, unsigned __global46_ArrayLength, device array<vec<float, 4>, 1>& global47, unsigned __global47_ArrayLength)
{
    return clamp((1. - global46[__wgslMin(parameter118, (__wgslDiv(__global46_ArrayLength, 16u) - 1u))].w), select(0., 0.5, function2(global47[__wgslMin(parameter118, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w)), 1.);
}

bool function78(vec<unsigned, 3> parameter154, const constant __type1_Packed& global38, device array<vec<float, 4>, 1>& global50, unsigned __global50_ArrayLength)
{
    if ((global38.field42 == 0.)) {
        return false;
    }
    unsigned local138 = function0(parameter154, global38);
    if ((global50[__wgslMin((local138 + function1(global38).y), (__wgslDiv(__global50_ArrayLength, 16u) - 1u))].x != 1.)) {
        return false;
    }
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local139 = 0u; (local139 < 6u); local139++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        if ((__wgslMod(local139, 3u) != 1u)) {
            unsigned local140 = function59(parameter154, local138, local139, global38);
            if (((local140 != local138) && (global50[__wgslMin(local140, (__wgslDiv(__global50_ArrayLength, 16u) - 1u))].x == 1.))) {
                return true;
            }
        }
    }}}
    return false;
}

void function52(unsigned parameter100, unsigned parameter101, float parameter102, device array<atomic_int, 1>& global45, unsigned __global45_ArrayLength)
{
    atomic_fetch_add_explicit((&global45[__wgslMin(((parameter100 * 24u) + parameter101), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), __wgslFtoi<int>(rint((parameter102 * 8192.))), memory_order_relaxed);
}

[[kernel]]  void function80(vec<unsigned, 3> parameter157 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    unsigned __global72_ArrayLength = __ArgumentBuffer_0.__global72_ArrayLength;
    unsigned __global50_ArrayLength = __ArgumentBuffer_0.__global50_ArrayLength;
    device array<atomic_int, 1>& global45 = __ArgumentBuffer_0.global45;
    device array<float, 1>& global49 = __ArgumentBuffer_0.global49;
    unsigned __global51_ArrayLength = __ArgumentBuffer_0.__global51_ArrayLength;
    device array<vec<float, 4>, 1>& global50 = __ArgumentBuffer_0.global50;
    unsigned __global49_ArrayLength = __ArgumentBuffer_0.__global49_ArrayLength;
    device array<vec<float, 4>, 1>& global46 = __ArgumentBuffer_0.global46;
    unsigned __global47_ArrayLength = __ArgumentBuffer_0.__global47_ArrayLength;
    unsigned __global45_ArrayLength = __ArgumentBuffer_0.__global45_ArrayLength;
    device array<vec<float, 4>, 1>& global51 = __ArgumentBuffer_0.global51;
    const constant __type1_Packed& global38 = __ArgumentBuffer_0.global38;
    device array<type6, 1>& global72 = __ArgumentBuffer_0.global72;
    unsigned __global46_ArrayLength = __ArgumentBuffer_0.__global46_ArrayLength;
    device array<vec<float, 4>, 1>& global47 = __ArgumentBuffer_0.global47;
    if (any((parameter157 >= __unpack(global38.field20)))) {
        return;
    }
    unsigned local146 = function0(parameter157, global38);
    float local147 = global47[__wgslMin(local146, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w;
    if ((local147 == 2.)) {
        return;
    }
    int local148 = function60(parameter157, local146, global45, __global45_ArrayLength, global38, global47, __global47_ArrayLength);
    type3 local149 = global72[__wgslMin(local146, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field69;
    type3 local150 = global72[__wgslMin(local146, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field71;
    float local151 = function27((&local149), (&local150), global38);
    float local152 = function77((&local149), local151, global38);
    if ((local147 != 1.)) {
        global51[__wgslMin(local146, (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].x = local151;
    }
    global51[__wgslMin(local146, (__wgslDiv(__global51_ArrayLength, 16u) - 1u))].y = local152;
    if ((local147 == 1.)) {
        float local153 = function21(global49[__wgslMin(local146, (__wgslDiv(__global49_ArrayLength, 4u) - 1u))], global38);
        global50[__wgslMin(local146, (__wgslDiv(__global50_ArrayLength, 16u) - 1u))].y = select(mix(global50[__wgslMin(local146, (__wgslDiv(__global50_ArrayLength, 16u) - 1u))].y, local153, min((global38.field23 / 0.05000000074505806), 1.)), local153, (global50[__wgslMin(local146, (__wgslDiv(__global50_ArrayLength, 16u) - 1u))].y == 0.));
    } else {
        global50[__wgslMin(local146, (__wgslDiv(__global50_ArrayLength, 16u) - 1u))].y = 0.;
    }
    global50[__wgslMin(local146, (__wgslDiv(__global50_ArrayLength, 16u) - 1u))].z = select(0., function19(local152, global50[__wgslMin(local146, (__wgslDiv(__global50_ArrayLength, 16u) - 1u))].y), ((local148 == -1) && (local147 == 1.)));
    if (((local147 == 0.) && (local148 == 0))) {
        global49[__wgslMin(local146, (__wgslDiv(__global49_ArrayLength, 4u) - 1u))] = 0.;
    }
    if ((local148 <= 0)) {
        return;
    }
    unsigned local154 = unsigned(__wgslSubInt(local148, 1));
    float local155 = function61(local146, global46, __global46_ArrayLength, global47, __global47_ArrayLength);
    if (((local147 == 0.) && function78(parameter157, global38, global50, __global50_ArrayLength))) {
        atomic_fetch_add_explicit((&global45[__wgslMin(((local154 * 24u) + 5u), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), 1, memory_order_relaxed);
        atomic_fetch_add_explicit((&global45[__wgslMin(((local154 * 24u) + 20u), (__wgslDiv(__global45_ArrayLength, 4u) - 1u))]), 1, memory_order_relaxed);
    }
    function52(local154, 1u, local155, global45, __global45_ArrayLength);
    function52(local154, 3u, ((global49[__wgslMin(local146, (__wgslDiv(__global49_ArrayLength, 4u) - 1u))] * local155) / 16.), global45, __global45_ArrayLength);
    function52(local154, 2u, local152, global45, __global45_ArrayLength);
}

