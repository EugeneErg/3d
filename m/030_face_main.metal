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
    device array<atomic_int, 1>& global47 [[id(2)]];
    device array<vec<float, 4>, 1>& global72 [[id(3)]];
    device array<atomic_int, 1>& global73 [[id(4)]];
    device array<type3, 1>& global74 [[id(5)]];
    device array<vec<float, 4>, 1>& global100 [[id(6)]];
    device array<vec<float, 4>, 1>& global46 [[id(7)]];
    unsigned __global45_ArrayLength [[id(8)]];
    unsigned __global47_ArrayLength [[id(9)]];
    unsigned __global72_ArrayLength [[id(10)]];
    unsigned __global73_ArrayLength [[id(11)]];
    unsigned __global74_ArrayLength [[id(12)]];
    unsigned __global100_ArrayLength [[id(13)]];
    unsigned __global46_ArrayLength [[id(14)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global38) == 1920);

static_assert(sizeof(__ArgumentBufferT_0_0::global45) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global47) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global72) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global73) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global74) == 48);

static_assert(sizeof(__ArgumentBufferT_0_0::global100) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global46) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::__global45_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global47_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global72_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global73_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global74_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global100_ArrayLength) == 4);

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

type2 function4(vec<float, 3> parameter3, unsigned parameter4, const constant __type1_Packed& global38)
{
    vec<float, 3> local2 = (parameter3 / global38.field24);
    vec<float, 3> local3 = vec<float, 3>(__unpack(global38.field20));
    vec<float, 3> local4 = clamp((local2 - 0.5), vec<float, 3>(0., 0., 0.), (local3 - 1.000100016593933));
    if ((parameter4 < 3u)) {
        local4[__wgslMin(parameter4, (3u - 1u))] = clamp(local2[__wgslMin(parameter4, (3u - 1u))], 0., (local3[__wgslMin(parameter4, (3u - 1u))] - 0.00009999999747378752));
    }
    vec<unsigned, 3> local5 = __wgslFtoi<vec<unsigned, 3>>(local4);
    return type2({
        local5,
        (local4 - vec<float, 3>(local5)),
    });
}

vec<unsigned, 3> function5(unsigned parameter5)
{
    return vec<unsigned, 3>((parameter5 & 1u), ((parameter5 >> 1u) & 1u), (parameter5 >> 2u));
}

float function6(vec<unsigned, 3> parameter6, vec<float, 3> parameter7)
{
    vec<float, 3> local6 = mix((1. - parameter7), parameter7, vec<float, 3>(parameter6));
    return ((local6.x * local6.y) * local6.z);
}

float function90(vec<float, 3> parameter152, const constant __type1_Packed& global38, device array<vec<float, 4>, 1>& global72, device array<vec<float, 4>, 1>& global46, unsigned __global46_ArrayLength, unsigned __global72_ArrayLength)
{
    type2 local155 = function4(parameter152, 3u, global38);
    unsigned local156 = function0(function3(parameter152, global38), global38);
    float local157 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local158 = 0u; (local158 < 8u); local158++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<unsigned, 3> local159 = function5(local158);
        unsigned local160 = function0((local155.field52 + local159), global38);
        local157 = (local157 + (function6(local159, local155.field53) * global72[__wgslMin(select(local160, local156, (global46[__wgslMin(local160, (__wgslDiv(__global46_ArrayLength, 16u) - 1u))].x == 1.)), (__wgslDiv(__global72_ArrayLength, 16u) - 1u))].w));
    }}}
    return local157;
}

float function88(unsigned parameter150, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength, thread int& global105)
{
    unsigned local148 = function85(parameter150, global105, global47, __global47_ArrayLength);
    if ((local148 == 3u)) {
        return 0.;
    }
    return float(atomic_load_explicit((&global47[__wgslMin(function52(parameter150, ((local148 * 4u) + 2u)), (__wgslDiv(__global47_ArrayLength, 4u) - 1u))]), memory_order_relaxed));
}

float function89(vec<float, 3> parameter151, const constant __type1_Packed& global38, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength, thread int& global105, device array<vec<float, 4>, 1>& global46, unsigned __global46_ArrayLength)
{
    type2 local149 = function4(parameter151, 3u, global38);
    unsigned local150 = function0(function3(parameter151, global38), global38);
    float local151 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local152 = 0u; (local152 < 8u); local152++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<unsigned, 3> local153 = function5(local152);
        unsigned local154 = function0((local149.field52 + local153), global38);
        local151 = (local151 + (function6(local153, local149.field53) * function88(select(local154, local150, (global46[__wgslMin(local154, (__wgslDiv(__global46_ArrayLength, 16u) - 1u))].x == 1.)), global47, __global47_ArrayLength, global105)));
    }}}
    return (local151 / global38.field25);
}

vec<float, 3> function91(vec<float, 3> parameter153, bool parameter154, const constant __type1_Packed& global38, device array<vec<float, 4>, 1>& global72, device array<vec<float, 4>, 1>& global46, unsigned __global46_ArrayLength, unsigned __global72_ArrayLength, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength, thread int& global105)
{
    vec<float, 3> local161 = vec<float, 3>(0., 0., 0.);
    float local162 = (0.5 * global38.field24);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local163 = 0u; (local163 < 3u); local163++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<float, 3> local164 = vec<float, 3>(0., 0., 0.);
        local164[__wgslMin(unsigned(local163), (3u - 1u))] = local162;
        local161[__wgslMin(unsigned(local163), (3u - 1u))] = select((function90((parameter153 - local164), global38, global72, global46, __global46_ArrayLength, __global72_ArrayLength) - function90((parameter153 + local164), global38, global72, global46, __global46_ArrayLength, __global72_ArrayLength)), (function89((parameter153 - local164), global38, global47, __global47_ArrayLength, global105, global46, __global46_ArrayLength) - function89((parameter153 + local164), global38, global47, __global47_ArrayLength, global105, global46, __global46_ArrayLength)), parameter154);
    }}}
    return local161;
}

vec<unsigned, 3> function1(const constant __type1_Packed& global38)
{
    vec<unsigned, 3> local1 = (__unpack(global38.field20) + 1u);
    return vec<unsigned, 3>(1u, local1.x, (local1.x * local1.y));
}

vec<float, 4> function93(vec<float, 3> parameter157, const constant __type1_Packed& global38, device array<vec<float, 4>, 1>& global46, unsigned __global46_ArrayLength)
{
    vec<unsigned, 3> local173 = function3(parameter157, global38);
    vec<float, 4> local174 = vec<float, 4>(0., 0., 0., 1.);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local175 = 0u; (local175 < 6u); local175++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        unsigned local176 = __wgslMod(local175, 3u);
        bool local177 = (local175 > 2u);
        if (((!local177) && (local173[__wgslMin(local176, (3u - 1u))] == 0u))) {
            continue;
        }
        unsigned local178 = function0(local173, global38);
        unsigned local179 = select((local178 - function1(global38)[__wgslMin(local176, (3u - 1u))]), (local178 + function1(global38)[__wgslMin(local176, (3u - 1u))]), local177);
        if ((global46[__wgslMin(local179, (__wgslDiv(__global46_ArrayLength, 16u) - 1u))].x != 1.)) {
            continue;
        }
        float local180 = abs(((float(local173[__wgslMin(local176, (3u - 1u))]) + float(local177)) - (parameter157[__wgslMin(local176, (3u - 1u))] / global38.field24)));
        if ((local180 < local174.w)) {
            vec<float, 3> local181 = vec<float, 3>(0., 0., 0.);
            local181[__wgslMin(local176, (3u - 1u))] = select(-1., 1., local177);
            local174 = vec<float, 4>(local181, local180);
        }
    }}}
    return local174;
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

unsigned function68(unsigned parameter126, unsigned parameter127, const constant __type1_Packed& global38)
{
    return ((((function65(global38) * 2u) + 1u) + (parameter126 * 16u)) + parameter127);
}

bool function92(vec<float, 3> parameter155, vec<float, 3> parameter156, const constant __type1_Packed& global38, device array<type3, 1>& global74, unsigned __global74_ArrayLength, device array<atomic_int, 1>& global47, unsigned __global47_ArrayLength, device array<vec<float, 4>, 1>& global45, unsigned __global45_ArrayLength, device array<atomic_int, 1>& global73, unsigned __global73_ArrayLength, thread int& global104)
{
    vec<int, 3> local165 = vec<int, 3>(function3(parameter155, global38));
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local166 = 0; (local166 < 27); local166 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<int, 3> local167 = __wgslSubInt(__wgslAddInt(local165, vec<int, 3>(__wgslMod(local166, 3), __wgslMod(__wgslDiv(local166, 3), 3), __wgslDiv(local166, 9))), 1);
        if ((any((local167 < vec<int, 3>(0, 0, 0))) || any((local167 >= vec<int, 3>(__unpack(global38.field20)))))) {
            continue;
        }
        int local168 = atomic_load_explicit((&global73[__wgslMin(function67(function0(vec<unsigned, 3>(local167), global38), global38), (__wgslDiv(__global73_ArrayLength, 4u) - 1u))]), memory_order_relaxed);
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local169 = 0; ((local169 < 64) && (local168 > 0)); local169 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            unsigned local170 = unsigned(__wgslSubInt(local168, 1));
            local168 = atomic_load_explicit((&global73[__wgslMin(function68(local170, 0u, global38), (__wgslDiv(__global73_ArrayLength, 4u) - 1u))]), memory_order_relaxed);
            vec<float, 3> local171 = ((global45[__wgslMin(local170, (__wgslDiv(__global45_ArrayLength, 16u) - 1u))].xyz - parameter155) / global38.field24);
            float local172 = __wgslDot(local171, parameter156);
            if (((((local172 > 0.30000001192092896) && (local172 < 0.8999999761581421)) && (length((local171 - (local172 * parameter156))) < 0.36000001430511475)) && (function86(local170, global38, global74, __global74_ArrayLength, global47, __global47_ArrayLength, global45, __global45_ArrayLength) == global104))) {
                return true;
            }
        }}}
    }}}
    return false;
}

[[kernel]]  void function94(vec<unsigned, 3> parameter158 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    int global104 { };
    int global105 { };
    unsigned __global100_ArrayLength = __ArgumentBuffer_0.__global100_ArrayLength;
    unsigned __global74_ArrayLength = __ArgumentBuffer_0.__global74_ArrayLength;
    device array<atomic_int, 1>& global47 = __ArgumentBuffer_0.global47;
    device array<vec<float, 4>, 1>& global100 = __ArgumentBuffer_0.global100;
    unsigned __global46_ArrayLength = __ArgumentBuffer_0.__global46_ArrayLength;
    device array<vec<float, 4>, 1>& global72 = __ArgumentBuffer_0.global72;
    unsigned __global73_ArrayLength = __ArgumentBuffer_0.__global73_ArrayLength;
    unsigned __global47_ArrayLength = __ArgumentBuffer_0.__global47_ArrayLength;
    device array<vec<float, 4>, 1>& global46 = __ArgumentBuffer_0.global46;
    device array<type3, 1>& global74 = __ArgumentBuffer_0.global74;
    const constant __type1_Packed& global38 = __ArgumentBuffer_0.global38;
    unsigned __global72_ArrayLength = __ArgumentBuffer_0.__global72_ArrayLength;
    unsigned __global45_ArrayLength = __ArgumentBuffer_0.__global45_ArrayLength;
    device array<vec<float, 4>, 1>& global45 = __ArgumentBuffer_0.global45;
    device array<atomic_int, 1>& global73 = __ArgumentBuffer_0.global73;
    unsigned local182 = parameter158.x;
    if ((function86(local182, global38, global74, __global74_ArrayLength, global47, __global47_ArrayLength, global45, __global45_ArrayLength) <= 0)) {
        if ((local182 < global38.field21)) {
            global100[__wgslMin(local182, (__wgslDiv(__global100_ArrayLength, 16u) - 1u))] = vec<float, 4>(0., 0., 0., 0.);
        }
        return;
    }
    global104 = function86(local182, global38, global74, __global74_ArrayLength, global47, __global47_ArrayLength, global45, __global45_ArrayLength);
    global105 = function84(local182, global74, __global74_ArrayLength);
    vec<float, 3> local183 = global45[__wgslMin(local182, (__wgslDiv(__global45_ArrayLength, 16u) - 1u))].xyz;
    type3 local184 = global74[__wgslMin(local182, (__wgslDiv(__global74_ArrayLength, 48u) - 1u))];
    float local185 = function34((&local184), function30((&local184), global38), global38);
    float local186 = global38.field24;
    vec<float, 4> local187 = global100[__wgslMin(local182, (__wgslDiv(__global100_ArrayLength, 16u) - 1u))];
    float local188 = length(local187.xyz);
    float local189 = ((local185 - 0.6000000238418579) / 0.4000000059604645);
    if ((local184.field56 > 2.)) {
        global74[__wgslMin(local182, (__wgslDiv(__global74_ArrayLength, 48u) - 1u))].field56 = (global74[__wgslMin(local182, (__wgslDiv(__global74_ArrayLength, 48u) - 1u))].field56 - 3.);
        vec<float, 3> local190 = function91(local183, false, global38, global72, global46, __global46_ArrayLength, __global72_ArrayLength, global47, __global47_ArrayLength, global105);
        float local191 = length(local190);
        float local192 = ((function90(local183, global38, global72, global46, __global46_ArrayLength, __global72_ArrayLength) - 0.5) / max(local191, 0.0010000000474974513));
        vec<float, 4> local193 = function93(local183, global38, global46, __global46_ArrayLength);
        if (((local193.w < 0.5) && (local193.w < local192))) {
            global100[__wgslMin(local182, (__wgslDiv(__global100_ArrayLength, 16u) - 1u))] = vec<float, 4>((local193.xyz * (1. + local185)), (local193.w * local186));
        } else if (((local191 > 0.10000000149011612) && (local192 < 1.))) {
            global100[__wgslMin(local182, (__wgslDiv(__global100_ArrayLength, 16u) - 1u))] = vec<float, 4>(((local190 / local191) * (1. + local185)), (local192 * local186));
        } else {
            global100[__wgslMin(local182, (__wgslDiv(__global100_ArrayLength, 16u) - 1u))] = vec<float, 4>(0., 0., 0., 0.);
        }
        return;
    }
    if ((local188 == 0.)) {
        vec<float, 3> local194 = function91(local183, true, global38, global72, global46, __global46_ArrayLength, __global72_ArrayLength, global47, __global47_ArrayLength, global105);
        float local195 = length(local194);
        if ((((function89(local183, global38, global47, __global47_ArrayLength, global105, global46, __global46_ArrayLength) > 0.8500000238418579) || (local195 < 0.3499999940395355)) || function92(local183, (local194 / local195), global38, global74, __global74_ArrayLength, global47, __global47_ArrayLength, global45, __global45_ArrayLength, global73, __global73_ArrayLength, global104))) {
            return;
        }
        global100[__wgslMin(local182, (__wgslDiv(__global100_ArrayLength, 16u) - 1u))] = vec<float, 4>(((local194 / local195) * (3. + local185)), (((local189 - 0.5) * 0.5) * local186));
        return;
    }
    vec<float, 3> local196 = (local187.xyz / local188);
    if (function92(local183, local196, global38, global74, __global74_ArrayLength, global47, __global47_ArrayLength, global45, __global45_ArrayLength, global73, __global73_ArrayLength, global104)) {
        global100[__wgslMin(local182, (__wgslDiv(__global100_ArrayLength, 16u) - 1u))] = vec<float, 4>(0., 0., 0., 0.);
        return;
    }
    float local197 = select(1., 3., (local188 > 2.5));
    float local198 = (((local188 - local197) - local185) / 0.4000000059604645);
    if ((local185 < 0.9900000095367432)) {
        local197 = 3.;
    }
    if ((local198 != 0.)) {
        vec<float, 3> local199 = function91(local183, true, global38, global72, global46, __global46_ArrayLength, __global72_ArrayLength, global47, __global47_ArrayLength, global105);
        float local200 = length(local199);
        if ((local200 > 0.10000000149011612)) {
            local196 = normalize(mix(local196, (local199 / local200), min(abs(local198), 1.)));
        }
    }
    global100[__wgslMin(local182, (__wgslDiv(__global100_ArrayLength, 16u) - 1u))] = vec<float, 4>((local196 * (local197 + local185)), (local187.w - ((local198 * 0.5) * local186)));
}

