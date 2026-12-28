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
};

struct __type0_Packed {
    packed_uint3 field0;
    float field1;
};

template<> struct __PackedTypeImpl<type0> { using Type = __type0_Packed; };
template<> struct __UnpackedTypeImpl<__type0_Packed> { using Type = type0; };

struct __ArgumentBufferT_0_0 {
    const constant __type0_Packed& global31 [[id(0)]];
    const device array<vec<float, 4>, 1>& global32 [[id(1)]];
    const device array<vec<float, 4>, 1>& global33 [[id(2)]];
    texture3d<float, access::write> global36 [[id(3)]];
    const device array<int, 1>& global34 [[id(4)]];
    const device array<vec<float, 4>, 1>& global35 [[id(5)]];
    device array<int, 1>& global37 [[id(6)]];
    unsigned __global32_ArrayLength [[id(7)]];
    unsigned __global33_ArrayLength [[id(8)]];
    unsigned __global34_ArrayLength [[id(9)]];
    unsigned __global35_ArrayLength [[id(10)]];
    unsigned __global37_ArrayLength [[id(11)]];
};

static_assert(sizeof(__ArgumentBufferT_0_0::global31) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global32) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global33) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global34) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::global35) == 16);

static_assert(sizeof(__ArgumentBufferT_0_0::global37) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global32_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global33_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global34_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global35_ArrayLength) == 4);

static_assert(sizeof(__ArgumentBufferT_0_0::__global37_ArrayLength) == 4);

static __attribute__((always_inline)) __type0_Packed __pack(type0 unpacked)
{
    __type0_Packed packed;
    packed.field0 = unpacked.field0;
    packed.field1 = unpacked.field1;
    return packed;
}

static type0 __unpack(__type0_Packed packed)
{
    type0 unpacked;
    unpacked.field0 = packed.field0;
    unpacked.field1 = packed.field1;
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
template<typename T, typename U>
 [[clang::always_inline]] static auto __wgslMulInt(T lhs, U rhs)
 {
 using V = decltype(lhs * rhs); return as_type<V>(make_unsigned_t<V>(lhs) * make_unsigned_t<V>(rhs)); }
float function0(vec<unsigned, 3> parameter0, const constant __type0_Packed& global31, const device array<vec<float, 4>, 1>& global33, unsigned __global33_ArrayLength, const device array<int, 1>& global34, unsigned __global34_ArrayLength, const device array<vec<float, 4>, 1>& global35, unsigned __global35_ArrayLength)
{
    vec<unsigned, 3> local0 = (__unpack(global31.field0) + 1u);
    float local1 = 0.;
    float local2 = 0.;
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local3 = 0; (local3 < 27); local3 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<int, 3> local4 = __wgslSubInt(vec<int, 3>(__wgslMod(local3, 3), __wgslMod(__wgslDiv(local3, 3), 3), __wgslDiv(local3, 9)), 1);
        vec<int, 3> local5 = __wgslAddInt(vec<int, 3>(parameter0), local4);
        if ((any((local5 < vec<int, 3>(0, 0, 0))) || any((local5 >= vec<int, 3>(__unpack(global31.field0)))))) {
            continue;
        }
        unsigned local6 = (unsigned(local5.x) + (local0.x * (unsigned(local5.y) + (local0.y * unsigned(local5.z)))));
        if ((global33[__wgslMin(local6, (__wgslDiv(__global33_ArrayLength, 16u) - 1u))].x == 1.)) {
            continue;
        }
        float local7 = float(__wgslMulInt(__wgslMulInt(__wgslSubInt(2, abs(local4.x)), __wgslSubInt(2, abs(local4.y))), __wgslSubInt(2, abs(local4.z))));
        local1 = (local1 + ((local7 * float(global34[__wgslMin(((local6 * 20u) + 0u), (__wgslDiv(__global34_ArrayLength, 4u) - 1u))])) / 8.));
        local2 = (local2 + (local7 * global35[__wgslMin(local6, (__wgslDiv(__global35_ArrayLength, 16u) - 1u))].w));
    }}}
    return clamp((local1 / max(local2, 0.0010000000474974513)), 0., 1.);
}

[[kernel]]  void function1(vec<unsigned, 3> parameter1 [[thread_position_in_grid]], constant __ArgumentBufferT_0_0& __ArgumentBuffer_0 [[buffer(0)]])
{
    texture3d<float, access::write> global36 = __ArgumentBuffer_0.global36;
    unsigned __global34_ArrayLength = __ArgumentBuffer_0.__global34_ArrayLength;
    device array<int, 1>& global37 = __ArgumentBuffer_0.global37;
    const device array<int, 1>& global34 = __ArgumentBuffer_0.global34;
    unsigned __global35_ArrayLength = __ArgumentBuffer_0.__global35_ArrayLength;
    const device array<vec<float, 4>, 1>& global33 = __ArgumentBuffer_0.global33;
    unsigned __global32_ArrayLength = __ArgumentBuffer_0.__global32_ArrayLength;
    const constant __type0_Packed& global31 = __ArgumentBuffer_0.global31;
    unsigned __global33_ArrayLength = __ArgumentBuffer_0.__global33_ArrayLength;
    unsigned __global37_ArrayLength = __ArgumentBuffer_0.__global37_ArrayLength;
    const device array<vec<float, 4>, 1>& global32 = __ArgumentBuffer_0.global32;
    const device array<vec<float, 4>, 1>& global35 = __ArgumentBuffer_0.global35;
    if (any((parameter1 >= __unpack(global31.field0)))) {
        return;
    }
    vec<unsigned, 3> local8 = (__unpack(global31.field0) + 1u);
    unsigned local9 = (parameter1.x + (local8.x * (parameter1.y + (local8.y * parameter1.z))));
    float local10 = global32[__wgslMin(local9, (__wgslDiv(__global32_ArrayLength, 16u) - 1u))].w;
    bool local11 = (global33[__wgslMin(local9, (__wgslDiv(__global33_ArrayLength, 16u) - 1u))].x == 1.);
    if (local11) {
        local10 = 0.;
        int local12 = 9;
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local13 = 0; (local13 < 27); local13 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            vec<int, 3> local14 = __wgslSubInt(vec<int, 3>(__wgslMod(local13, 3), __wgslMod(__wgslDiv(local13, 3), 3), __wgslDiv(local13, 9)), 1);
            vec<int, 3> local15 = __wgslAddInt(vec<int, 3>(parameter1), local14);
            int local16 = __wgslAddInt(__wgslAddInt(abs(local14.x), abs(local14.y)), abs(local14.z));
            if ((((local16 > local12) || any((local15 < vec<int, 3>(0, 0, 0)))) || any((local15 >= vec<int, 3>(__unpack(global31.field0)))))) {
                continue;
            }
            unsigned local17 = (unsigned(local15.x) + (local8.x * (unsigned(local15.y) + (local8.y * unsigned(local15.z)))));
            if ((global33[__wgslMin(local17, (__wgslDiv(__global33_ArrayLength, 16u) - 1u))].x == 1.)) {
                continue;
            }
            local10 = select(max(local10, global32[__wgslMin(local17, (__wgslDiv(__global32_ArrayLength, 16u) - 1u))].w), global32[__wgslMin(local17, (__wgslDiv(__global32_ArrayLength, 16u) - 1u))].w, (local16 < local12));
            local12 = local16;
        }}}
    }
    unsigned local18 = ((parameter1.x + (global31.field0.x * (parameter1.y + (global31.field0.y * parameter1.z)))) * 11u);
    float local19 = 1.;
    float local20 = 0.;
    int local21 = 0;
    int local22 = (global37[__wgslMin(local18, (__wgslDiv(__global37_ArrayLength, 4u) - 1u))] & 1);
    { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (int local23 = 0; (local23 < 27); local23 += 1u) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
        vec<int, 3> local24 = __wgslSubInt(__wgslAddInt(vec<int, 3>(parameter1), vec<int, 3>(__wgslMod(local23, 3), __wgslMod(__wgslDiv(local23, 3), 3), __wgslDiv(local23, 9))), 1);
        if ((any((local24 < vec<int, 3>(0, 0, 0))) || any((local24 >= vec<int, 3>(__unpack(global31.field0)))))) {
            continue;
        }
        unsigned local25 = (unsigned(local24.x) + (local8.x * (unsigned(local24.y) + (local8.y * unsigned(local24.z)))));
        if ((global33[__wgslMin(local25, (__wgslDiv(__global33_ArrayLength, 16u) - 1u))].x == 1.)) {
            continue;
        }
        local19 = min(local19, global32[__wgslMin(local25, (__wgslDiv(__global32_ArrayLength, 16u) - 1u))].w);
        local20 = max(local20, global32[__wgslMin(local25, (__wgslDiv(__global32_ArrayLength, 16u) - 1u))].w);
        local21 = __wgslAddInt(local21, global34[__wgslMin(((local25 * 20u) + 0u), (__wgslDiv(__global34_ArrayLength, 4u) - 1u))]);
    }}}
    float local26 = 0.;
    if (((local22 == 0) && (local21 == 0))) {
        if ((local20 < 0.5)) {
            local26 = 1.;
        } else if ((local19 > 0.5009999871253967)) {
            local26 = 2.;
        }
    }
    global36.write(vec<float, 4>(min(local10, 1.), float(local11), select(0., function0(parameter1, global31, global33, __global33_ArrayLength, global34, __global34_ArrayLength, global35, __global35_ArrayLength), (local21 > 0)), local26), uint3(parameter1));
    if ((global37[__wgslMin(local18, (__wgslDiv(__global37_ArrayLength, 4u) - 1u))] != 0)) {
        global37[__wgslMin(local18, (__wgslDiv(__global37_ArrayLength, 4u) - 1u))] = __wgslMulInt(local22, 2);
        { volatile uint32_t __wgslEnsureForwardProgress = 0; if (!__wgslEnsureForwardProgress) for (unsigned local27 = 1u; (local27 < 11u); local27++) { if (++__wgslEnsureForwardProgress == 4294967295u) break; {
            global37[__wgslMin((local18 + local27), (__wgslDiv(__global37_ArrayLength, 4u) - 1u))] = 0;
        }}}
    }
}

