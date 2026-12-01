#pragma once

#include <chrono>
#include <string>

using namespace std;


using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;
using i8 = int8_t;
using i16 = int16_t;
using i32 = int32_t;
using i64 = int64_t;


int isize(const auto& range)
{
    return int(size(range));
}


// ----- profiling -----
class ScopeTimer
{
    string m_name;
    chrono::high_resolution_clock::time_point m_start;

public:
    explicit ScopeTimer(const char* name) : m_name(name), m_start(chrono::high_resolution_clock::now())
    { /**/
    }
    ~ScopeTimer()
    {
        const auto end = chrono::high_resolution_clock::now();
        const auto duration_ns = chrono::duration_cast<chrono::nanoseconds>(end - m_start).count();
        cout.imbue(locale(""));
        cout << m_name << " took " << duration_ns / 1000 << "us" << endl;
        cout.imbue(locale::classic());
    }
};
#define TIME_SCOPE(name)    ScopeTimer timer_##name(#name)

