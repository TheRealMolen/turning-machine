#pragma once

#include <cassert>
#include <chrono>
#include <string>

// -------------------------------------------------------------------

using namespace std;

// -------------------------------------------------------------------

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;
using i8 = int8_t;
using i16 = int16_t;
using i32 = int32_t;
using i64 = int64_t;

// -------------------------------------------------------------------

int isize(const auto& range)
{
    return int(size(range));
}

// -------------------------------------------------------------------
// -----   STRING LISTS  -----

class stringlist : public vector<string>
{
public:

    static stringlist fromstring(const string& str)
    {
        istringstream is(str);
        return fromistream(is);
    }

    static stringlist fromfile(const string& fname)
    {
        string fn = "data/" + fname;
        ifstream ifs(fn);
        if (!ifs)
            throw string("couldn't open file " + fn);

        return fromistream(ifs);
    }

    static stringlist fromistream(istream& is)
    {
        stringlist lst;
        string s;

        // skip the UTF8 BOM if there is one
        if (is.peek() == 0xEF)
        {
            is.get();
            if (is.get() != 0xBB || is.get() != 0xBF)
                throw "bad bom";
        }

        while (getline(is, s))
            lst.push_back(s);

        return lst;
    }

    static stringlist fromcsv(const string& str)
    {
        stringlist lst;

        size_t start = 0;
        size_t sep;
        do {
            // TODO: FIXME: quotes...!
            sep = str.find(',', start);
            lst.push_back(move(str.substr(start, sep != string::npos ? sep - start : sep)));
            start = sep + 1;
        } while (sep != string::npos);

        return lst;
    }
};
inline ostream& operator<<(ostream& os, const stringlist& lst)
{
    for (const auto& s : lst)
    {
        os << s << '\n';
    }
    return os;
}

// -------------------------------------------------------------------
// ----- string wrangling -----
vector<string> split(const string& str, const string& delim);


// taken from: https://stackoverflow.com/a/217605
static inline void ltrim(string& s) {
    s.erase(s.begin(), find_if(s.begin(), s.end(), [](unsigned char ch) {
        return !isspace(ch);
        }));
}
static inline void ltrim(string& s, const char* chars) {
    auto pos = s.find_first_not_of(chars);
    if (pos != string::npos)
        s.erase(s.begin(), s.begin() + pos);
}

static inline void rtrim(string& s) {
    s.erase(find_if(s.rbegin(), s.rend(), [](unsigned char ch) {
        return !isspace(ch);
        }).base(), s.end());
}
static inline void rtrim(string& s, const char* chars) {
    auto pos = s.find_last_not_of(chars);
    if (pos != string::npos)
        s.erase(s.begin() + pos + 1, s.end());
}

static inline void trim(string& s) {
    ltrim(s);
    rtrim(s);
}
static inline void trim(string& s, const char* chars) {
    ltrim(s, chars);
    rtrim(s, chars);
}

static inline string ltrim_copy(string s) {
    ltrim(s);
    return s;
}
static inline string ltrim_copy(string s, const char* chars) {
    ltrim(s, chars);
    return s;
}

static inline string rtrim_copy(string s) {
    rtrim(s);
    return s;
}
static inline string rtrim_copy(string s, const char* chars) {
    rtrim(s, chars);
    return s;
}

static inline string trim_copy(string s) {
    trim(s);
    return s;
}
static inline string trim_copy(string s, const char* chars) {
    trim(s, chars);
    return s;
}


// read a whitespace-delimited sequence of values into a vector
template<typename IntType = int>
vector<IntType> string_to_intlist(const string& str)
{
    vector<IntType> vec;
    istringstream is(str);
    while (!is.eof())
    {
        IntType i;
        is >> skipws >> i;
        vec.push_back(i);
    }

    return vec;
}
// read a delimited sequence of values into a vector
template<typename IntType = int>
vector<IntType> string_to_intlist(const string& str, [[maybe_unused]] char delim)
{
    vector<IntType> vec;
    istringstream is(str);
    while (!is.eof())
    {
        IntType i;
        is >> skipws >> i;
        vec.push_back(i);

        if (!is.eof())
        {
            char dummy;
            is >> dummy;
            assert(dummy == delim);
        }
    }

    return vec;
}


// read a delimiter that must match a certain string
// eg: is >> x >> "," >> y;
inline istream& operator>>(istream& is, const char* checkstr)
{
    // skip ws at the start of checkstr
    const char* currcheck = checkstr;
    while (isspace(*currcheck))
        ++currcheck;

    // skip ws at start of istream
    while (isspace(is.peek()))
        is.get();

    // go through checkstr char by char and ensure we get matching data out of is
    while (*currcheck)
    {
        if (is.peek() != *currcheck)
        {
            // oh no!
            int badval = is.peek();
            is.setstate(ios_base::failbit);

            throw format("unexpected input character. expected '{}'({}) but found '{}'({})", char(*currcheck), int(*currcheck), char(badval), int(badval));
        }

        is.get();
        ++currcheck;
    }

    return is;
}



// ----- handy -----
inline auto erase_unsorted(auto& container, auto it)
{
    swap(*it, *container.rbegin());
    container.pop_back();
    return it;
}

// -------------------------------------------------------------------

// -------------------------------------------------------------------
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

// -------------------------------------------------------------------

