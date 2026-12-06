#pragma once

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
// -------------------------------------------------------------------

class Machine
{
public:
    Machine(const shared_ptr<const MachineDef>& def, const string& initialTape);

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


