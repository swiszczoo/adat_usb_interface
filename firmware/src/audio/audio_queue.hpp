#pragma once
#include "../common/num_types.hpp"
#include <etl/array.h>

template <u32 L>
class AudioQueue {
public:
    std::pair<i32*, i32*> GetWritePtr(u32 n)
    {
        assert(n <= L);

        if (this->IsWraparound(n)) {
            return { m_buf_1_8.data(), m_buf_9_16.data() };
        }
        return { &m_buf_1_8.at(m_w), &m_buf_9_16.at(m_w) };
    };

    void NotifyWrite(u32 n)
    {
        assert(n <= L);

        if (this->IsWraparound(n)) {
            m_l = m_w;
            m_w = n;
        } else {
            m_w += n;
            m_l = std::max(m_l, m_w);
            if (m_w >= L) {
                m_w = 0;
            }
        }

        m_totalWrites += n;
    };

    std::pair<i32*, i32*> GetReadPtr(u32 n)
    {
        if (m_r >= m_l) {
            m_r = 0;
        }

        assert(m_r + n < L);

        return { &m_buf_1_8.at(m_r), &m_buf_9_16.at(m_r) };
    }

    void NotifyRead(u32 n)
    {
        m_r += n;
        m_totalReads += n;

        assert(m_totalWrites - m_totalReads < L);
    };

    u32 GetN() const // of elements
    {
        return m_totalWrites - m_totalReads;
    }

    bool IsEmpty() const
    {
        return this->GetN() == 0;
    }

private:
    etl::array<i32, L> m_buf_1_8;
    etl::array<i32, L> m_buf_9_16;
    volatile u32 m_w {0};
    volatile u32 m_r {0};
    volatile u32 m_l {L}; // wraparound point
    volatile u32 m_totalWrites {0};
    volatile u32 m_totalReads {0};

    bool IsWraparound(u32 n) const
    {
        return m_w + n > L;
    }
};
