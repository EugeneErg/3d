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
template<typename T>
static T __wgslSign(T e)
{
    return select(select(T(-1), T(1), e > 0), T(0), e == 0);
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
    vec<float, 3> field0;
    float field1;
    vec<float, 3> field2;
    float field3;
    vec<float, 3> field4;
    float field5;
    vec<float, 3> field6;
    float field7;
    vec<float, 2> field8;
    float field9;
    float field10;
    vec<float, 3> field11;
    float field12;
    vec<float, 3> field13;
    float field14;
    vec<float, 4> field15;
    vec<float, 3> field16;
    float field17;
    vec<float, 3> field18;
    float field19;
    array<vec<float, 4>, 8> field20;
    vec<float, 3> field21;
    float field22;
    vec<float, 3> field23;
    float field24;
    vec<float, 3> field25;
    float field26;
    vec<float, 3> field27;
    float field28;
    vec<float, 3> field29;
    float field30;
    vec<float, 3> field31;
    float field32;
    vec<float, 3> field33;
    float field34;
    vec<float, 3> field35;
    float field36;
    vec<float, 3> field37;
    float field38;
};

struct type1 {
    vec<float, 4> field39;
    vec<float, 4> field40;
    vec<float, 4> field41;
    vec<float, 4> field42;
};

struct type2 {
    float field43;
    vec<float, 3> field44;
    int field45;
};

struct type3 {
    float field46;
    unsigned field47;
    vec<float, 3> field48;
    vec<float, 3> field49;
};

struct type4 {
    vec<float, 3> field50;
    vec<float, 3> field51;
    vec<float, 3> field52;
    int field53;
    float field54;
};

struct type5 {
    vec<float, 2> field55;
    float field56;
};

struct __function31_VertexOutput {
    vec<float, 4> __value [[position]];

    template<typename T>
    __function31_VertexOutput(T value)
        : __value(value)
    { }
};

struct __type0_Packed {
    packed_float3 field0;
    float field1;
    packed_float3 field2;
    float field3;
    packed_float3 field4;
    float field5;
    packed_float3 field6;
    float field7;
    vec<float, 2> field8;
    float field9;
    float field10;
    packed_float3 field11;
    float field12;
    packed_float3 field13;
    float field14;
    vec<float, 4> field15;
    packed_float3 field16;
    float field17;
    packed_float3 field18;
    float field19;
    array<vec<float, 4>, 8> field20;
    packed_float3 field21;
    float field22;
    packed_float3 field23;
    float field24;
    packed_float3 field25;
    float field26;
    packed_float3 field27;
    float field28;
    packed_float3 field29;
    float field30;
    packed_float3 field31;
    float field32;
    packed_float3 field33;
    float field34;
    packed_float3 field35;
    float field36;
    packed_float3 field37;
    float field38;
};

template<> struct __PackedTypeImpl<type0> { using Type = __type0_Packed; };
template<> struct __UnpackedTypeImpl<__type0_Packed> { using Type = type0; };

static __attribute__((always_inline)) __type0_Packed __pack(type0 unpacked)
{
    __type0_Packed packed;
    packed.field0 = unpacked.field0;
    packed.field1 = unpacked.field1;
    packed.field2 = unpacked.field2;
    packed.field3 = unpacked.field3;
    packed.field4 = unpacked.field4;
    packed.field5 = unpacked.field5;
    packed.field6 = unpacked.field6;
    packed.field7 = unpacked.field7;
    packed.field8 = unpacked.field8;
    packed.field9 = unpacked.field9;
    packed.field10 = unpacked.field10;
    packed.field11 = unpacked.field11;
    packed.field12 = unpacked.field12;
    packed.field13 = unpacked.field13;
    packed.field14 = unpacked.field14;
    packed.field15 = unpacked.field15;
    packed.field16 = unpacked.field16;
    packed.field17 = unpacked.field17;
    packed.field18 = unpacked.field18;
    packed.field19 = unpacked.field19;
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
    return packed;
}

static type0 __unpack(__type0_Packed packed)
{
    type0 unpacked;
    unpacked.field0 = packed.field0;
    unpacked.field1 = packed.field1;
    unpacked.field2 = packed.field2;
    unpacked.field3 = packed.field3;
    unpacked.field4 = packed.field4;
    unpacked.field5 = packed.field5;
    unpacked.field6 = packed.field6;
    unpacked.field7 = packed.field7;
    unpacked.field8 = packed.field8;
    unpacked.field9 = packed.field9;
    unpacked.field10 = packed.field10;
    unpacked.field11 = packed.field11;
    unpacked.field12 = packed.field12;
    unpacked.field13 = packed.field13;
    unpacked.field14 = packed.field14;
    unpacked.field15 = packed.field15;
    unpacked.field16 = packed.field16;
    unpacked.field17 = packed.field17;
    unpacked.field18 = packed.field18;
    unpacked.field19 = packed.field19;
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
    return unpacked;
}

vec<float, 4> function1(unsigned parameter1)
{
    return vec<float, 4>(((float((parameter1 & 1u)) * 4.) - 1.), ((float((parameter1 >> 1u)) * 4.) - 1.), 0., 1.);
}

[[vertex]] __function31_VertexOutput function31(unsigned parameter70 [[vertex_id]])
{
    return function1(parameter70);
}

