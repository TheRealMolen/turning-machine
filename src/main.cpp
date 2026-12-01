#include "pch.h"

#define DOCTEST_CONFIG_IMPLEMENT
#include "doctest.h"

#include "libmolen.h"
#include "tape.h"

// -------------------------------------------------------------------
// -------------------------------------------------------------------

using StateId = u32;

struct StateOp
{
    bool NewVal = false;
    bool MoveRight = true;  // if false, we move left
    bool Stop = false;
    StateId NewState = 0;
};

struct StateDef
{
    array<StateOp, 2> Ops;
};

struct MachineDef
{
    vector<StateDef> States;
};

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
    const int currVal = mHead.Read() ? 1 : 0;

    if (mCurrState >= size(mDef->States))
        throw "ended up at nonexistent state";

    const StateDef& currState = mDef->States[mCurrState];

    const StateOp& op = currState.Ops[currVal];

    mHead.Write(op.NewVal);
    if (op.MoveRight)
        mHead.MoveRight();
    else
        mHead.MoveLeft();

    mCurrState = op.NewState;

    if (op.Stop)
        mHasStopped = true;
}

// -------------------------------------------------------------------
// -------------------------------------------------------------------

TEST_CASE("[tm] trivial case stops")
{
    shared_ptr<MachineDef> def = make_shared<MachineDef>();
    StateDef state0 = { { StateOp{false, true, true, 0}, StateOp{false, true, true, 0} } };
    def->States.emplace_back(state0);

    Machine tm(def, "");
    REQUIRE(!tm.HasStopped());

    tm.Step();
    REQUIRE(tm.HasStopped());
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


