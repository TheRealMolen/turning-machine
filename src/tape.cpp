#include "pch.h"

#include "doctest.h"

#include "tape.h"

// -------------------------------------------------------------------

InfiniteTape::iterator::iterator(const const_iterator& cit)
    : mTape(cit.mTape)
    , mSegment(const_cast<TapeSegment*>(cit.mSegment))
    , mCurrentByte(cit.mCurrentByte)
{
}

// -------------------------------------------------------------------
// -------------------------------------------------------------------

TEST_CASE("[infitape] can be constructed")
{
    InfiniteTape tape;

    {
        InfiniteTape::iterator it = tape.It();
        REQUIRE(it.GetSegment() != nullptr);
        REQUIRE(it.GetSegment()->Left == nullptr);
        REQUIRE(it.GetSegment()->Right == nullptr);
    }

    {
        InfiniteTape::const_iterator cit = tape.CIt();
        REQUIRE(!cit.TryMoveLeft());
        do
        {
            REQUIRE(cit.Read() == false);
        } while(cit.TryMoveRight());
    }
}

TEST_CASE("[infitape] basic read/write")
{
    InfiniteTape tape;
    auto it = tape.It();

    it.Write(true);
    REQUIRE(it.Read() == true);
    it.Write(false);
    REQUIRE(it.Read() == false);
    it.Write(true);
    REQUIRE(it.Read() == true);
}

TEST_CASE("[infitape] lifetime")
{
    InfiniteTape tape;
    auto cit = tape.CIt();
    
    // ensure that a segment gets created to the left of seg
    {
        auto it = tape.It();
        it.MoveLeft();
    }
    {
        REQUIRE(cit.TryMoveLeft());
    }
}

TEST_CASE("[infitape] recall")
{
    InfiniteTape tape;

    constexpr int kNumTestVals = 2000;

    {
        auto it = tape.It();
        srand(12345);
        for (int i=0; i<kNumTestVals; ++i, it.MoveRight())
        {
            const bool r = rand() > (RAND_MAX / 2);
            it.Write(r);
            REQUIRE(it.Read() == r);
        }
    }

    {
        auto it = tape.CIt();
        REQUIRE(!it.TryMoveLeft());

        srand(12345);
        for (int i=0; i<kNumTestVals; ++i)
        {
            const bool r = rand() > (RAND_MAX / 2);
            REQUIRE(it.Read() == r);
            REQUIRE(it.TryMoveRight());
        }
        do
        {
            REQUIRE(it.Read() == false);
        } while (it.TryMoveRight());
    }
}

// -------------------------------------------------------------------

