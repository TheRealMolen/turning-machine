#pragma once

#include "libmolen.h"

// -------------------------------------------------------------------

struct TapeSegment
{
    TapeSegment()
    {
        fill(begin(Buf), end(Buf), 0);
    }

    static constexpr int NumSegmentValues = 1024;
    array<u8, NumSegmentValues> Buf;

    TapeSegment* Left = nullptr;
    TapeSegment* Right = nullptr;
};

// -------------------------------------------------------------------
// -------------------------------------------------------------------

class InfiniteTape
{
    using SegmentPtr = unique_ptr<TapeSegment>;
    static constexpr int NumSegmentValues = TapeSegment::NumSegmentValues;

public:
    InfiniteTape()
    {
        mAllSegments.emplace_back(make_unique<TapeSegment>());
    }


    void ExtendLeft()
    {
        auto& oldLeft = mAllSegments.front();
        SegmentPtr newLeft = make_unique<TapeSegment>();
        newLeft->Right = oldLeft.get();
        oldLeft->Left = newLeft.get();
        mAllSegments.emplace_front(std::move(newLeft));
    }

    void ExtendRight()
    {
        auto& oldRight = mAllSegments.back();
        SegmentPtr newRight = make_unique<TapeSegment>();
        newRight->Left = oldRight.get();
        oldRight->Right = newRight.get();
        mAllSegments.emplace_back(std::move(newRight));
    }

private:

    deque<SegmentPtr> mAllSegments;

public:

    class const_iterator;

    // -------------------------------------------------------------------
    class iterator
    {
    public:
        iterator() = default;
        iterator(InfiniteTape& tape)
            : mTape(&tape)
            , mSegment(tape.mAllSegments.front().get())
        {
        }
        iterator(const const_iterator& cit);

        const InfiniteTape* GetTape() const { return mTape; }
        const TapeSegment* GetSegment() const { return mSegment; }

        bool Read() const
        {
            if (!mSegment)
                throw string("tried to read from invalid Segment iterator");

            if (mCurrentByte >= NumSegmentValues)
                throw string("tried to read from out-of-bounds Segment iterator");

            return mSegment->Buf[mCurrentByte];
        }

        void Write(bool newVal)
        {
            if (!mSegment)
                throw string("tried to write to invalid Segment iterator");

            if (mCurrentByte >= NumSegmentValues)
                throw string("tried to write to out-of-bounds Segment iterator");

            mSegment->Buf[mCurrentByte] = newVal;
        }

        void MoveLeft()
        {
            if (!mSegment || !mTape)
                throw string("tried to move along invalid Segment iterator");

            if (mCurrentByte > 0)
            {
                --mCurrentByte;
                return;
            }

            if (!mSegment->Left)
            {
                mTape->ExtendLeft();
                if (!mSegment->Left)
                    throw string("failed to extend tape");
            }
            
            mSegment = mSegment->Left;
            mCurrentByte = NumSegmentValues - 1;
        }
        void MoveRight()
        {
            if (!mSegment || !mTape)
                throw string("tried to move along invalid Segment iterator");

            if (mCurrentByte+1 < NumSegmentValues)
            {
                ++mCurrentByte;
                return;
            }

            if (!mSegment->Right)
            {
                mTape->ExtendRight();
                if (!mSegment->Right)
                    throw string("failed to extend tape");
            }
            
            mSegment = mSegment->Right;
            mCurrentByte = 0;
        }

    private:

        InfiniteTape* mTape = nullptr;
        TapeSegment* mSegment = nullptr;
        u32 mCurrentByte = 0;

        friend const_iterator;
    };

    // -------------------------------------------------------------------
    class const_iterator
    {
    public:
        const_iterator() = default;
        const_iterator(InfiniteTape& tape)
            : mTape(&tape)
            , mSegment(tape.mAllSegments.front().get())
        {
        }
        const_iterator(const iterator& it)
            : mTape(it.mTape)
            , mSegment(it.mSegment)
            , mCurrentByte(it.mCurrentByte)
        {
        }


        const TapeSegment* GetSegment() const { return mSegment; }

        bool Read() const
        {
            if (!mSegment)
                throw string("tried to read from invalid Segment iterator");

            if (mCurrentByte >= NumSegmentValues)
                throw string("tried to read from out-of-bounds Segment iterator");

            return mSegment->Buf[mCurrentByte];
        }

        bool TryMoveLeft()
        {
            if (!mSegment || !mTape)
                throw string("tried to move along invalid Segment iterator");

            if (mCurrentByte > 0)
            {
                --mCurrentByte;
                return true;
            }

            if (!mSegment->Left)
                return false;
            
            mSegment = mSegment->Left;
            mCurrentByte = NumSegmentValues - 1;
            return true;
        }
        bool TryMoveRight()
        {
            if (!mSegment || !mTape)
                throw string("tried to move along invalid Segment iterator");

            if (mCurrentByte+1 < NumSegmentValues)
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

    public:
        bool operator==(const iterator& other) const
        {
            return (mSegment == other.mSegment) && (mCurrentByte == other.mCurrentByte) && (mTape == other.mTape);
        }
        bool operator!=(const iterator& other) const
        {
            return (mSegment != other.mSegment) || (mCurrentByte != other.mCurrentByte) || (mTape != other.mTape);
        }

    private:
        InfiniteTape* mTape = nullptr;
        const TapeSegment* mSegment = nullptr;
        u32 mCurrentByte = 0;

        friend iterator;
    };

    friend iterator;
    friend const_iterator;

public:
    iterator It() { return iterator(*this); }
    const_iterator CIt() { return const_iterator(*this); }

private:
    InfiniteTape(const InfiniteTape&) = delete;
    InfiniteTape(InfiniteTape&&) = delete;
    void operator=(const InfiniteTape&) = delete;
    void operator=(InfiniteTape&&) = delete;
};

// -------------------------------------------------------------------

