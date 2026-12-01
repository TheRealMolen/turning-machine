#include "pch.h"

#define DOCTEST_CONFIG_IMPLEMENT
#include "doctest.h"

#include "libmolen.h"

// -------------------------------------------------------------------

class TapeSegment
{
public:
    using SegmentPtr = shared_ptr<TapeSegment>;
    using WeakSegmentPtr = weak_ptr<TapeSegment>;

    TapeSegment()
    {
        fill(begin(Buf), end(Buf), 0);
    }

public:
    static SegmentPtr ScanToLeftmost(const SegmentPtr& start)
    {
        if (!start.get())
            return start;

        SegmentPtr curr = start;
        for (;;)
        {
            SegmentPtr left = curr->Left.lock();
            if (!left.get())
                return curr;

            curr = left;
        }
        return curr;
    }

private:
    static constexpr int NumSegmentValues = 1024;
    // TODO: iterator thru bits
    static constexpr int NumSegmentBytes = NumSegmentValues;
    array<u8, NumSegmentBytes> Buf;

    WeakSegmentPtr Left;
    SegmentPtr Right;

public:

    class const_iterator;

    // -------------------------------------------------------------------
    class iterator
    {
    public:
        iterator() = default;
        iterator(const SegmentPtr& segment)
            : mSegment(segment)
        {
        }
        iterator(const const_iterator& cit);

        const SegmentPtr& GetSegment() const { return mSegment; }

        bool Read() const
        {
            if (!mSegment)
                throw string("tried to read from invalid Segment iterator");

            if (mCurrentByte >= NumSegmentBytes)
                throw string("tried to read from out-of-bounds Segment iterator");

            return mSegment->Buf[mCurrentByte];
        }

        void Write(bool newVal)
        {
            if (!mSegment)
                throw string("tried to write to invalid Segment iterator");

            if (mCurrentByte >= NumSegmentBytes)
                throw string("tried to write to out-of-bounds Segment iterator");

            mSegment->Buf[mCurrentByte] = newVal;
        }

        void MoveLeft()
        {
            if (!mSegment)
                throw string("tried to move along invalid Segment iterator");

            if (mCurrentByte > 0)
            {
                --mCurrentByte;
                return;
            }

            if (mSegment->Left.expired())
            {
                SegmentPtr newSeg = make_shared<TapeSegment>();
                newSeg->Right = mSegment;
                mSegment->Left = newSeg;
            }
            
            mSegment = mSegment->Left.lock();
            mCurrentByte = NumSegmentBytes - 1;
        }
        void MoveRight()
        {
            if (!mSegment)
                throw string("tried to move along invalid Segment iterator");

            if (mCurrentByte+1 < NumSegmentBytes)
            {
                ++mCurrentByte;
                return;
            }

            if (!mSegment->Right)
            {
                mSegment->Right = make_shared<TapeSegment>();
                mSegment->Right->Left = mSegment;
            }
            
            mSegment = mSegment->Right;
            mCurrentByte = 0;
        }

    private:
        SegmentPtr mSegment;
        u32 mCurrentByte = 0;
    };

    // -------------------------------------------------------------------
    class const_iterator
    {
    public:
        const_iterator() = default;
        const_iterator(const SegmentPtr& segment)
            : mSegment(segment)
        {
        }

        const SegmentPtr& GetSegment() const { return mSegment; }

        bool Read() const
        {
            if (!mSegment)
                throw string("tried to read from invalid Segment iterator");

            if (mCurrentByte >= NumSegmentBytes)
                throw string("tried to read from out-of-bounds Segment iterator");

            return mSegment->Buf[mCurrentByte];
        }

        bool TryMoveLeft()
        {
            if (!mSegment)
                throw string("tried to move along invalid Segment iterator");

            if (mCurrentByte > 0)
            {
                --mCurrentByte;
                return true;
            }

            SegmentPtr left = mSegment->Left.lock();
            if (!left)
                return false;
            
            mSegment = std::move(left);
            mCurrentByte = NumSegmentBytes - 1;
            return true;
        }
        bool TryMoveRight()
        {
            if (!mSegment)
                throw string("tried to move along invalid Segment iterator");

            if (mCurrentByte+1 < NumSegmentBytes)
            {
                ++mCurrentByte;
                return true;
            }

            if (!mSegment->Right)
                return false;
            
            mSegment = mSegment->Right;
            mCurrentByte = 0;
            return true;
        }

    private:
        SegmentPtr mSegment;
        u32 mCurrentByte = 0;

        friend TapeSegment::iterator;
    };

    friend iterator;
    friend const_iterator;
};

TapeSegment::iterator::iterator(const const_iterator& cit)
    : mSegment(cit.mSegment)
    , mCurrentByte(cit.mCurrentByte)
{
}

// -------------------------------------------------------------------
// -------------------------------------------------------------------

TEST_CASE("[tape segments] can be constructed")
{
    TapeSegment::SegmentPtr seg = make_shared<TapeSegment>();

    {
        auto it = TapeSegment::iterator(seg);
        REQUIRE(it.GetSegment() == seg);
    }

    {
        TapeSegment::const_iterator cit(seg);
        REQUIRE(!cit.TryMoveLeft());
        do
        {
            REQUIRE(cit.Read() == false);
        } while(cit.TryMoveRight());
    }
}

TEST_CASE("[tape segments] basic read/write")
{
    TapeSegment::SegmentPtr seg = make_shared<TapeSegment>();
    auto it = TapeSegment::iterator(seg);

    it.Write(true);
    REQUIRE(it.Read() == true);
    it.Write(false);
    REQUIRE(it.Read() == false);
    it.Write(true);
    REQUIRE(it.Read() == true);
}

TEST_CASE("[tape segments] lifetime")
{
    TapeSegment::SegmentPtr seg = make_shared<TapeSegment>();
    
    // ensure that a segment gets created to the left of seg
    {
        auto it = TapeSegment::iterator(seg);
        it.MoveLeft();
    }
    {
        auto it = TapeSegment::const_iterator(seg);
        REQUIRE(it.TryMoveLeft());
    }
}

TEST_CASE("[tape segments] can be destructed")
{
    TapeSegment::WeakSegmentPtr wseg;
    {
        TapeSegment::SegmentPtr seg = make_shared<TapeSegment>();
        wseg = seg;

        auto itl = TapeSegment::iterator(seg);
        itl.MoveLeft();

        auto itr = TapeSegment::iterator(seg); 
        for (int i=0; i<1000000; ++i)
        {
            itr.MoveRight();
            if (itr.GetSegment() != seg)
                break;
        }
    }

    REQUIRE(wseg.expired());
}

TEST_CASE("[tape segments] recall")
{
    TapeSegment::SegmentPtr seg = make_shared<TapeSegment>();

    constexpr int kNumTestVals = 2000;

    {
        auto it = TapeSegment::iterator(seg);
        srand(12345);
        for (int i=0; i<kNumTestVals; ++i, it.MoveRight())
        {
            const bool r = rand() > (RAND_MAX / 2);
            it.Write(r);
            REQUIRE(it.Read() == r);
        }
    }

    {
        auto it = TapeSegment::const_iterator(seg);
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
// -------------------------------------------------------------------

// -------------------------------------------------------------------

class InfiniteTape
{
    using SegmentPtr = TapeSegment::SegmentPtr;

public:
    InfiniteTape()
    {
        SegmentPtr initial = make_shared<TapeSegment>();
        Head = TapeSegment::iterator(initial);
    }

    ~InfiniteTape()
    {

    }

private:
    TapeSegment::iterator Head;

private:
    InfiniteTape(const InfiniteTape&) = delete;
    InfiniteTape(InfiniteTape&&) = delete;
    void operator=(const InfiniteTape&) = delete;
    void operator=(InfiniteTape&&) = delete;
};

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


