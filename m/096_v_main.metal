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

static uint __attribute__((always_inline)) __wgslMin(uint a, uint b)
{
return min(a, b);
}

struct type0 {
    vec<unsigned, 3> field0;
    float field1;
    float field2;
    float field3;
    unsigned field4;
    unsigned field5;
};

struct __type0_Packed {
    packed_uint3 field0;
    float field1;
    float field2;
    float field3;
    unsigned field4;
    unsigned field5;
};

template<> struct __PackedTypeImpl<type0> { using Type = __type0_Packed; };
template<> struct __UnpackedTypeImpl<__type0_Packed> { using Type = type0; };

struct __ArgumentBufferT_0_0 {
    const constant __type0_Packed& global31 [[id(0)]];
    device array<atomic_int, 1>& global32 [[id(1)]];
    device array<atomic_int, 1>& global33 [[id(2)]];
    texture3d<float, access::write> global40 [[id(3)]];
    unsigned __global32_ArrayLength [[id(4)]];
    unsigned __global33_ArrayLength [[id(5)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global31) == 32);

static_assert(sizeof(__ArgumentBufferT_0_0::global32) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global33) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global32_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global33_ArrayLength) == 4);

static __attribute__((always_inline)) __type0_Packed __pack(type0 unpacked)
{
    __type0_Packed packed;
    packed.field0 = unpacked.field0;
    packed.field1 = unpacked.field1;
    packed.field2 = unpacked.field2;
    packed.field3 = unpacked.field3;
    packed.field4 = unpacked.field4;
    packed.field5 = unpacked.field5;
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
    return unpacked;
}

vec<unsigned, 3> function0(const constant __type0_Packed& global31)
{
    return (__unpack(global31.field0) * global31.field5);
}

unsigned function2(vec<unsigned, 3> parameter1, const constant __type0_Packed& global31)
{
    return ((parameter1.x + (global31.field0.x * (parameter1.y + (global31.field0.y * parameter1.z)))) * 11u);
}

unsigned function1(vec<unsigned, 3> parameter0, const constant __type0_Packed& global31, unsigned global35)
{
    vec<unsigned, 3> local0 = function0(global31);
    return ((parameter0.x + (local0.x * (parameter0.y + (local0.y * parameter0.z)))) * 10u);
}

float function3(unsigned parameter2, device array<atomic_int, 1>& global32, unsigned __global32_ArrayLength)
{
    return (float(atomic_exchange_explicit((&global32[__wgslMin(parameter2, (__wgslDiv(__global32_ArrayLength, 4u) - 1u))]), 0, memory_order_relaxed)) / 4096.);
}

[[kernel]]  void function4(vec<unsigned, 3> parameter3 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    unsigned __global33_ArrayLength = __ArgumentBuffer_0.__global33_ArrayLength;
    device array<atomic_int, 1>& global33 = __ArgumentBuffer_0.global33;
    const constant __type0_Packed& global31 = __ArgumentBuffer_0.global31;
    texture3d<float, access::write> global40 = __ArgumentBuffer_0.global40;
    device array<atomic_int, 1>& global32 = __ArgumentBuffer_0.global32;
    unsigned __global32_ArrayLength = __ArgumentBuffer_0.__global32_ArrayLength;
    if ((any((parameter3 >= function0(global31))) || (atomic_load_explicit((&global33[__wgslMin(function2(__wgslDiv(parameter3, global31.field5), global31), (__wgslDiv(__global33_ArrayLength, 4u) - 1u))]), memory_order_relaxed) == 0))) {
        return;
    }
    unsigned local1 = function1(parameter3, global31, (10u));
    vec<float, 4> local2 = vec<float, 4>(-1., -1., 0., 0.);
    float local3 = function3((local1 + 0u), global32, __global32_ArrayLength);
    if ((local3 > 0.)) {
        local2.y = max((local3 - 8.), -1.);
    }
    if (true) {
        unsigned local4 = (local1 + 1u);
        float local5 = function3(local4, global32, __global32_ArrayLength);
        vec<float, 3> local6 = vec<float, 3>(function3((local4 + 1u), global32, __global32_ArrayLength), function3((local4 + 2u), global32, __global32_ArrayLength), function3((local4 + 3u), global32, __global32_ArrayLength));
        int local7 = atomic_exchange_explicit((&global32[__wgslMin((local4 + 8u), (__wgslDiv(__global32_ArrayLength, 4u) - 1u))]), 0, memory_order_relaxed);
        float local8 = function3((local4 + 4u), global32, __global32_ArrayLength);
        float local9 = function3((local4 + 5u), global32, __global32_ArrayLength);
        float local10 = function3((local4 + 6u), global32, __global32_ArrayLength);
        float local11 = function3((local4 + 7u), global32, __global32_ArrayLength);
        if ((local5 > 0.0020000000949949026)) {
            float local12 = (0.5 - (length(local6) / local5));
            if (((local9 > 0.) || (local10 > 0.0010000000474974513))) {
                local12 = (local12 + 0.5);
            }
            if ((local9 > 0.)) {
                local12 = min(local12, (8. - local9));
            }
            if ((local10 > 0.0010000000474974513)) {
                local12 = min(local12, ((-local11) / local10));
            }
            local2 = vec<float, 4>(local12, local2.y, float(__wgslMod(__wgslDiv(local7, 4096), 8)), (local8 / local5));
        }
    }
    global40.write(local2, uint3(parameter3));
}

