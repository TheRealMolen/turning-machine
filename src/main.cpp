#include "pch.h"

#define DOCTEST_CONFIG_IMPLEMENT
#include "doctest.h"

#include "libmolen.h"
#include "tape.h"

// -------------------------------------------------------------------
// -------------------------------------------------------------------

using StateId = u32;
constexpr StateId kInvalidState = ~0u;

struct StateOp
{
    bool NewVal = false;
    bool MoveRight = true;  // if false, we move left
    bool Stop = false;
    bool Valid = false;
    StateId NewState = kInvalidState;
};

struct StateDef
{
    array<StateOp, 2> Ops;
};

struct MachineDef
{
    vector<StateDef> States;

    static shared_ptr<MachineDef> ParseLongform(const string& s);
};

// -------------------------------------------------------------------

shared_ptr<MachineDef> MachineDef::ParseLongform(const string& s)
{
    shared_ptr<MachineDef> defPtr = make_shared<MachineDef>();
    MachineDef& def = *defPtr;

    stringlist lines = stringlist::fromstring(s);
    for (const string& line : lines)
    {
        // stateid input > newstateid output action
        // 33 0 > 34 1 l
        istringstream in(line);

        in >> ws;
        if (in.eof())
            continue;

        StateId stateId = kInvalidState;
        bool input = false;
        StateId newState = kInvalidState;
        bool newVal = false;
        char action = 'x';

        in >> stateId >> input >> ">" >> newState >> newVal >> ws >> action;

        bool right = true;
        bool stop = false;
        switch (action)
        {
        case 'l': case 'L':
            right = false;
            break;
        case 'r': case 'R':
            right = true;
            break;
        case 's': case 'S':
            stop = true;
            break;

        default:
            throw format("invalid state action '{}' in line '{}'", action, line);
        }

        if (size(def.States) <= stateId)
            def.States.resize(stateId + 1);

        StateDef& state = def.States[stateId];
        StateOp& op = state.Ops[input];
        if (op.Valid)
            throw format("multiply defined state/input for {}/{}", stateId, input);

        op.MoveRight = right;
        op.Stop = stop;
        op.NewVal = newVal;
        op.NewState = newState;
        op.Valid = true;
    }

    return defPtr;
}

// -------------------------------------------------------------------
// -------------------------------------------------------------------

class Machine
{
public:
    Machine(const shared_ptr<const MachineDef>& def, const string& initialTape) : mDef(def), mHead(mTape.It())
    {
        if (def->States.empty())
            throw "invalid machine def - no states";

        auto initialIt = mHead;

        for (const char c : initialTape)
        {
            bool val = false;
            if (c == '0')
                val = false;
            else if (c == '1')
                val = true;
            else
                throw "bad bit in input";

            initialIt.Write(val);
            initialIt.MoveRight();
        }
    }

    void Step();
    void Run(u64 maxSteps = 1'000'000'000);

    bool HasStopped() const { return mHasStopped; }

    string GetLeftTape() const;

private:
    shared_ptr<const MachineDef> mDef;

    InfiniteTape mTape;
    InfiniteTape::iterator mHead;
    
    StateId mCurrState = 0;
    bool mHasStopped = false;
};

// -------------------------------------------------------------------

void Machine::Step()
{
    const int input = mHead.Read() ? 1 : 0;

    if (mCurrState >= size(mDef->States))
        throw format("ended up at nonexistent state {}", mCurrState);

    const StateDef& currState = mDef->States[mCurrState];

    const StateOp& op = currState.Ops[input];
    if (!op.Valid)
        throw format("ended up at undefined case {}/{}", mCurrState, input);

    mHead.Write(op.NewVal);
    if (op.MoveRight)
        mHead.MoveRight();
    else
        mHead.MoveLeft();

    StateId oldState = mCurrState;
    mCurrState = op.NewState;

    if (mCurrState >= size(mDef->States))
        throw format("jumped to nonexistent state {} from {}/{}", mCurrState, oldState, input);

    if (op.Stop)
        mHasStopped = true;
}

// -------------------------------------------------------------------

void Machine::Run(u64 maxSteps)
{
    for (u64 i=0; i<maxSteps; ++i)
    {
        Step();

        if (HasStopped())
            return;
    }
}

// -------------------------------------------------------------------

string Machine::GetLeftTape() const
{
    // wind back to the leftmost part of the tape
    InfiniteTape::const_iterator cit(mHead);
    int tapeLen = 1;
    for (;;)
    {
        ++tapeLen;
        if (!cit.TryMoveLeft())
            break;
    }
    // wind forward to the first 1
    for (; cit != mHead; cit.TryMoveRight())
    {
        --tapeLen;
        if (cit.Read())
            break;
    }

    string tape;
    tape.reserve(tapeLen);
    for (;; cit.TryMoveRight())
    {
        tape += ('0' + cit.Read());
        if (cit == mHead)
            break;
    }

    return tape;
}

// -------------------------------------------------------------------
// -------------------------------------------------------------------

TEST_CASE("[tm] trivial machine")
{
    const string s = R"(
0 0 > 0 0s
0 1 > 0 0s
)";
    shared_ptr<MachineDef> def = MachineDef::ParseLongform(s);

    Machine tm(def, "");
    REQUIRE(!tm.HasStopped());

    SUBCASE("stops")
    {
        tm.Step();
        REQUIRE(tm.HasStopped());
    }

    SUBCASE("output")
    {
        tm.Step();
        REQUIRE(tm.GetLeftTape() == "0");
    }
}

TEST_CASE("[tm] simple case")
{
    const string s = R"(
0 0 > 1 1r
1 0 > 2 1r
2 0 > 3 1r
3 0 > 2 0l
2 1 > 1 0l
1 1 > 0 0l
0 1 > 0 1s
)";
    shared_ptr<MachineDef> def = MachineDef::ParseLongform(s);

    Machine tm(def, "");
    REQUIRE(!tm.HasStopped());

    int steps = 1;
    for (; steps<100; ++steps)
    {
        tm.Step();
        if (tm.HasStopped())
            break;
    }

    SUBCASE("stops")
    {
        REQUIRE(tm.HasStopped());
        REQUIRE(steps == 7);
    }
    SUBCASE("output")
    {
        REQUIRE(tm.GetLeftTape() == "10");
    }
}

TEST_CASE("[tm] U+1")
{
    const string s = R"(
0 0 > 0 0r
0 1 > 1 1r
1 0 > 0 1s
1 1 > 1 1r
)";
    shared_ptr<MachineDef> def = MachineDef::ParseLongform(s);

    SUBCASE("U+1 << 1")
    {
        const string input1 = "00001";
        Machine tm(def, input1);
        tm.Run();
        REQUIRE(tm.HasStopped());
        REQUIRE(tm.GetLeftTape() == "110");
    }
    SUBCASE("U+1 << 2")
    {
        const string input2 = "011";
        Machine tm(def, input2);
        tm.Run();
        REQUIRE(tm.HasStopped());
        REQUIRE(tm.GetLeftTape() == "1110");
    }
    SUBCASE("U+1 << 5")
    {
        const string input5 = "11111";
        Machine tm(def, input5);
        tm.Run();
        REQUIRE(tm.HasStopped());
        REQUIRE(tm.GetLeftTape() == "1111110");
    }
}

TEST_CASE("[tm] U*2")
{
    const string s = R"(
0 0 > 0 0r
0 1 > 1 0r
1 0 > 2 1l
1 1 > 1 1r
2 0 > 3 0r
2 1 > 4 0r
3 0 > 0 1s
3 1 > 3 1r
4 0 > 5 1l
4 1 > 4 1r
5 0 > 2 1l
5 1 > 5 1l
)";
    shared_ptr<MachineDef> def = MachineDef::ParseLongform(s);

    SUBCASE("U*2 << 1")
    {
        const string input1 = "01";
        Machine tm(def, input1);
        tm.Run();
        REQUIRE(tm.HasStopped());
        REQUIRE(tm.GetLeftTape() == "110");
    }
    SUBCASE("U*2 << 2")
    {
        const string input2 = "011";
        Machine tm(def, input2);
        tm.Run();
        REQUIRE(tm.HasStopped());
        REQUIRE(tm.GetLeftTape() == "11110");
    }
    SUBCASE("U*2 << 5")
    {
        const string input5 = "11111";
        Machine tm(def, input5);
        tm.Run();
        REQUIRE(tm.HasStopped());
        REQUIRE(tm.GetLeftTape() == "11111111110");
    }
}



// -------------------------------------------------------------------
// -------------------------------------------------------------------

void guarded_main([[maybe_unused]] int argc, [[maybe_unused]] const char** argv)
{
    cout << "turning machine, v0.0.1" << endl;
}

// -------------------------------------------------------------------

pair<bool,int> run_unit_tests(int& argc, const char**& argv)
{
    doctest::Context ctx;
    ctx.applyCommandLine(argc, argv);

    int result = ctx.run();

    return { ctx.shouldExit(), result };
}

// -------------------------------------------------------------------

int main(int argc, const char** argv)
{
    const auto& [shouldExit,testResult] = run_unit_tests(argc, argv);
    if (shouldExit)
        return testResult;

    try {
        guarded_main(argc, argv);
    }
    catch (const string msg)
    {
        cerr << "\n\nCatastrophe: " << msg << endl;
        return 1000;
    }

    return testResult;
}

// -------------------------------------------------------------------


