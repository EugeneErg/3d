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
    device array<vec<float, 4>, 1>& global46 [[id(2)]];
    device array<vec<float, 4>, 1>& global47 [[id(3)]];
    device array<type6, 1>& global72 [[id(4)]];
    unsigned __global53_ArrayLength [[id(5)]];
    unsigned __global46_ArrayLength [[id(6)]];
    unsigned __global47_ArrayLength [[id(7)]];
    unsigned __global72_ArrayLength [[id(8)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global38) == 1920);

static_assert(sizeof(__ArgumentBufferT_0_0::global53) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global46) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global47) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global72) == 144);

static_assert(sizeof(__ArgumentBufferT_0_0::__global53_ArrayLength) == 4);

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

template<typename T>
 [[clang::always_inline]] static T __wgslNegateInt(T value)
 {
 return as_type<T>(make_unsigned_t<T>(0) - make_unsigned_t<T>(value)); }
template <typename T> T __wgslSqrt(T value) { return sqrt(select(value, T(0), value < T(0) || value > T(numeric_limits<T>::infinity()))); }unsigned function0(vec<unsigned, 3> parameter0, const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local0 = (__unpack(global38.field20) + 1u);
    return (parameter0.x + (local0.x * (parameter0.y + (local0.y * parameter0.z))));
}

float function24(thread type3* parameter39, const constant __type1_Packed& global38)
{
    float local29 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local30 = 0u; (local30 < global38.field33); local30++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local29 = (local29 + (*parameter39).field54[__wgslMin(unsigned(local30), (8u - 1u))]);
    }}}
    return local29;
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

float function70(unsigned parameter130, unsigned parameter131, unsigned parameter132, unsigned parameter133, unsigned parameter134, float parameter135, const constant __type1_Packed& global38, device array<atomic_int, 1>& global53, unsigned __global53_ArrayLength)
{
    float local131 = function67(parameter134, global38);
    int local132 = function68((parameter135 / local131), (((parameter130 * 31u) + parameter134) + parameter132), global38);
    if ((local132 == 0)) {
        return 0.;
    }
    function69(parameter130, parameter131, parameter134, __wgslNegateInt(local132), global53, __global53_ArrayLength);
    function69(parameter132, parameter133, parameter134, local132, global53, __global53_ArrayLength);
    return (float(local132) * local131);
}

float function23(unsigned parameter37, float parameter38, const constant __type1_Packed& global38)
{
    type0 local28 = global38.field48[__wgslMin(parameter37, (8u - 1u))];
    return select((local28.field4 + (local28.field7 * (parameter38 - local28.field2))), (local28.field6 * (parameter38 - local28.field2)), (parameter38 < local28.field2));
}

float function79(unsigned parameter155, unsigned parameter156, const constant __type1_Packed& global38, device array<atomic_int, 1>& global53, unsigned __global53_ArrayLength, device array<type6, 1>& global72, unsigned __global72_ArrayLength)
{
    type3 local141 = global72[__wgslMin(parameter155, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field69;
    type3 local142 = global72[__wgslMin(parameter155, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field71;
    float local143 = function27((&local141), (&local142), global38);
    float local144 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local145 = 0u; (local145 < global38.field33); local145++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        if ((local142.field54[__wgslMin(unsigned(local145), (8u - 1u))] > 0.)) {
            local144 = (local144 + (function70(parameter155, 36u, parameter156, 9u, local145, local142.field54[__wgslMin(unsigned(local145), (8u - 1u))], global38, global53, __global53_ArrayLength) * function23(local145, local143, global38)));
        }
    }}}
    return function70(parameter155, 18u, parameter156, 9u, 8u, local144, global38, global53, __global53_ArrayLength);
}

float function25(thread type3* parameter40, const constant __type1_Packed& global38)
{
    float local31 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local32 = 0u; (local32 < global38.field33); local32++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local31 = (local31 + (max((*parameter40).field54[__wgslMin(unsigned(local32), (8u - 1u))], 0.) / global38.field48[__wgslMin(unsigned(local32), (8u - 1u))].field1));
    }}}
    return local31;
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

bool function2(float parameter1)
{
    return ((parameter1 == 0.) || (parameter1 == 3.));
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

void function80(unsigned parameter157, unsigned parameter158, float parameter159, const constant __type1_Packed& global38, device array<atomic_int, 1>& global53, unsigned __global53_ArrayLength, device array<type6, 1>& global72, unsigned __global72_ArrayLength, thread float& global73)
{
    if (((parameter159 <= 0.) || (parameter158 == parameter157))) {
        return;
    }
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local146 = 0u; (local146 < global38.field33); local146++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        float local147 = global72[__wgslMin(parameter157, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field69.field54[__wgslMin(unsigned(local146), (8u - 1u))];
        if ((local147 != 0.)) {
            function70(parameter157, 18u, parameter158, 18u, local146, (local147 * parameter159), global38, global53, __global53_ArrayLength);
        }
    }}}
    function70(parameter157, 18u, parameter158, 18u, 8u, ((global72[__wgslMin(parameter157, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field69.field55 - global73) * parameter159), global38, global53, __global53_ArrayLength);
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

vec<float, 3> function13(vec<float, 3> parameter18)
{
    float local20 = length(parameter18);
    return ((((-parameter18) / max(local20, 9.999999974752427e-7)) * 0.7070000171661377) * __wgslSqrt((local20 * 0.009999999776482582)));
}

[[kernel]]  void function81(vec<unsigned, 3> parameter160 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    float global73 = 0.;
    device array<vec<float, 4>, 1>& global46 = __ArgumentBuffer_0.global46;
    unsigned __global72_ArrayLength = __ArgumentBuffer_0.__global72_ArrayLength;
    unsigned __global47_ArrayLength = __ArgumentBuffer_0.__global47_ArrayLength;
    device array<type6, 1>& global72 = __ArgumentBuffer_0.global72;
    const constant __type1_Packed& global38 = __ArgumentBuffer_0.global38;
    unsigned __global46_ArrayLength = __ArgumentBuffer_0.__global46_ArrayLength;
    unsigned __global53_ArrayLength = __ArgumentBuffer_0.__global53_ArrayLength;
    device array<atomic_int, 1>& global53 = __ArgumentBuffer_0.global53;
    device array<vec<float, 4>, 1>& global47 = __ArgumentBuffer_0.global47;
    if (any((parameter160 >= __unpack(global38.field20)))) {
        return;
    }
    unsigned local148 = function0(parameter160, global38);
    if ((global47[__wgslMin(local148, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w != 1.)) {
        return;
    }
    type3 local149 = global72[__wgslMin(local148, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field71;
    if ((function24((&local149), global38) > 0.)) {
        global73 = function79(local148, local148, global38, global53, __global53_ArrayLength, global72, __global72_ArrayLength);
    }
    type3 local150 = global72[__wgslMin(local148, (__wgslDiv(__global72_ArrayLength, 144u) - 1u))].field69;
    float local151 = (((function25((&local150), global38) * 8.314000129699707) * 300.) / (((101325. * global38.field24) * global38.field24) * global38.field24));
    if ((local151 <= 0.)) {
        return;
    }
    unsigned local152 = function76(parameter160, local148, global38, global47, __global47_ArrayLength);
    if ((local152 != local148)) {
        function80(local148, local152, 1., global38, global53, __global53_ArrayLength, global72, __global72_ArrayLength, global73);
        return;
    }
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local153 = 0u; (local153 < 6u); local153++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        unsigned local154 = function59(parameter160, local148, local153, global38);
        vec<unsigned, 3> local155 = parameter160;
        if (((local154 == local148) || (global47[__wgslMin(local154, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w != 1.))) {
            continue;
        }
        if ((local153 < 3u)) {
            local155[__wgslMin(unsigned(local153), (3u - 1u))] = (local155[__wgslMin(unsigned(local153), (3u - 1u))] - 1u);
        } else {
            local155[__wgslMin((local153 - 3u), (3u - 1u))] = (local155[__wgslMin((local153 - 3u), (3u - 1u))] + 1u);
        }
        unsigned local156 = function76(local155, local154, global38, global47, __global47_ArrayLength);
        if ((local156 != local154)) {
            function80(local148, local156, 1., global38, global53, __global53_ArrayLength, global72, __global72_ArrayLength, global73);
            return;
        }
    }}}
    vec<unsigned, 3> local157 = function1(global38);
    vec<float, 3> local158 = ((0.5 * (global46[__wgslMin(local148, (__wgslDiv(__global46_ArrayLength, 16u) - 1u))].xyz + vec<float, 3>(global46[__wgslMin((local148 + local157.x), (__wgslDiv(__global46_ArrayLength, 16u) - 1u))].x, global46[__wgslMin((local148 + local157.y), (__wgslDiv(__global46_ArrayLength, 16u) - 1u))].y, global46[__wgslMin((local148 + local157.z), (__wgslDiv(__global46_ArrayLength, 16u) - 1u))].z))) + function13(function8(((vec<float, 3>(parameter160) + 0.5) * global38.field24), global38)));
    vec<float, 3> local159 = ((local158 * global38.field23) / global38.field24);
    float local160 = ((abs(local159.x) + abs(local159.y)) + abs(local159.z));
    vec<float, 3> local161 = (local159 * min(1., (0.8999999761581421 / max(local160, 0.00009999999747378752))));
    float local162 = max(abs(local161.x), max(abs(local161.y), abs(local161.z)));
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local163 = 0u; (local163 < 3u); local163++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        unsigned local164 = function59(parameter160, local148, select(local163, (local163 + 3u), (local161[__wgslMin(unsigned(local163), (3u - 1u))] > 0.)), global38);
        if (((local164 == local148) || (global47[__wgslMin(local164, (__wgslDiv(__global47_ArrayLength, 16u) - 1u))].w == 2.))) {
            continue;
        }
        if ((((local151 < 0.000009999999747378752) && (abs(local161[__wgslMin(unsigned(local163), (3u - 1u))]) == local162)) && (local162 > 0.))) {
            function80(local148, local164, 1., global38, global53, __global53_ArrayLength, global72, __global72_ArrayLength, global73);
            return;
        }
        function80(local148, local164, abs(local161[__wgslMin(unsigned(local163), (3u - 1u))]), global38, global53, __global53_ArrayLength, global72, __global72_ArrayLength, global73);
    }}}
}

