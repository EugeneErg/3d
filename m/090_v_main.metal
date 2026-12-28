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
    vec<unsigned, 3> field0;
    float field1;
    float field2;
    float field3;
    vec<float, 2> field4;
    vec<float, 3> field5;
    float field6;
    vec<float, 3> field7;
};

struct type1 {
    array<float, 8> field8;
    float field9;
    array<float, 3> field10;
};

struct type2 {
    type1 field11;
    type1 field12;
    type1 field13;
};

struct __type0_Packed {
    packed_uint3 field0;
    float field1;
    float field2;
    float field3;
    vec<float, 2> field4;
    packed_float3 field5;
    float field6;
    packed_float3 field7;
    uint8_t __padding1[4]; 
};

template<> struct __PackedTypeImpl<type0> { using Type = __type0_Packed; };
template<> struct __UnpackedTypeImpl<__type0_Packed> { using Type = type0; };

struct __ArgumentBufferT_0_0 {
    const constant __type0_Packed& global0 [[id(0)]];
    const device array<type2, 1>& global1 [[id(1)]];
    const device array<vec<float, 4>, 1>& global2 [[id(2)]];
    texture3d<float, access::write> global3 [[id(3)]];
    unsigned __global1_ArrayLength [[id(4)]];
    unsigned __global2_ArrayLength [[id(5)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global0) == 64);

static_assert(sizeof(__ArgumentBufferT_0_0::global1) == 144);

static_assert(sizeof(__ArgumentBufferT_0_0::global2) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::__global1_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global2_ArrayLength) == 4);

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
    return unpacked;
}

float function0(array<float, 8> parameter0)
{
    float local0 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local1 = 0; (local1 < 8); local1 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        local0 = (local0 + parameter0[__wgslMin(unsigned(local1), (8u - 1u))]);
    }}}
    return local0;
}

float function1(vec<unsigned, 3> parameter1, const constant __type0_Packed& global0, const device array<vec<float, 4>, 1>& global2, unsigned __global2_ArrayLength, const device array<type2, 1>& global1, unsigned __global1_ArrayLength)
{
    vec<unsigned, 3> local2 = (__unpack(global0.field0) + 1u);
    unsigned local3 = (parameter1.x + (local2.x * (parameter1.y + (local2.y * parameter1.z))));
    if ((global2[__wgslMin(local3, (__wgslDiv(__global2_ArrayLength, 16u) - 1u))].x == 1.)) {
        return 0.;
    }
    float local4 = (max(function0(global1[__wgslMin(local3, (__wgslDiv(__global1_ArrayLength, 144u) - 1u))].field13.field8), 0.) / ((global0.field1 * global0.field1) * global0.field1));
    if ((local4 <= 1.0000000116860974e-7)) {
        return 0.;
    }
    return ((1.5 * local4) / (global0.field3 * max(pow((local4 / ((global0.field2 * 4.190000057220459) * global0.field3)), 0.3333300054073334), 1.0000000116860974e-7)));
}

[[kernel]]  void function2(vec<unsigned, 3> parameter2 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    texture3d<float, access::write> global3 = __ArgumentBuffer_0.global3;
    const device array<vec<float, 4>, 1>& global2 = __ArgumentBuffer_0.global2;
    unsigned __global2_ArrayLength = __ArgumentBuffer_0.__global2_ArrayLength;
    const constant __type0_Packed& global0 = __ArgumentBuffer_0.global0;
    const device array<type2, 1>& global1 = __ArgumentBuffer_0.global1;
    unsigned __global1_ArrayLength = __ArgumentBuffer_0.__global1_ArrayLength;
    if (any((parameter2 >= __unpack(global0.field0)))) {
        return;
    }
    float local5 = function1(parameter2, global0, global2, __global2_ArrayLength, global1, __global1_ArrayLength);
    float local6 = 0.;
    vec<float, 3> local7 = ((vec<float, 3>(parameter2) + 0.5) * global0.field1);
    vec<float, 3> local8 = normalize((__unpack(global0.field5) + ((__unpack(global0.field7) - local7) * global0.field6)));
    if ((local5 > 0.)) {
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local9 = 1; (local9 < 24); local9 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            vec<float, 3> local10 = ((vec<float, 3>(parameter2) + 0.5) + ((local8 * float(local9)) * 1.5));
            if ((any((local10 < vec<float, 3>(0., 0., 0.))) || any((local10 >= vec<float, 3>(__unpack(global0.field0)))))) {
                break;
            }
            local6 = (local6 + function1(__wgslFtoi<vec<unsigned, 3>>(local10), global0, global2, __global2_ArrayLength, global1, __global1_ArrayLength));
        }}}
    }
    global3.write(vec<float, 4>(local5, exp(((-0.22499999403953552 * global0.field1) * (local6 + (0.30000001192092896 * local5)))), 0., 0.), uint3(parameter2));
}

