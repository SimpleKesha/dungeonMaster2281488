#include "BitSet.h"

#include <cstring>
#include <sstream>

namespace {

std::size_t popcountWord(BitSet::Word word)
{
    std::size_t total = 0;
    while (word != 0) {
        word &= word - 1;
        ++total;
    }
    return total;
}

unsigned lowestBit(BitSet::Word word)
{
    unsigned bit = 0;
    while ((word & (BitSet::Word{1} << bit)) == 0) {
        ++bit;
    }
    return bit;
}

BitSet::Word makeTailMask(std::size_t size)
{
    const unsigned tailBits = static_cast<unsigned>(size % BitSet::kWordBits);
    if (tailBits == 0) {
        return ~BitSet::Word{0};
    }
    return (BitSet::Word{1} << tailBits) - 1;
}

}

std::size_t g_copyWordCount = 0;

BitSet::BitSet(std::size_t size)
    : m_words(nullptr),
      m_size(size),
      m_wordCount(size / kWordBits + (size % kWordBits != 0 ? 1 : 0)),
      m_tailMask(makeTailMask(size))
{
    if (size == 0) {
        throw Error("BitSet: размер диапазона должен быть больше 0");
    }
    m_words = new Word[m_wordCount]();
}

BitSet::~BitSet()
{
    delete[] m_words;
}

BitSet::BitSet(const BitSet &other)
    : m_words(new Word[other.m_wordCount]),
      m_size(other.m_size),
      m_wordCount(other.m_wordCount),
      m_tailMask(other.m_tailMask)
{
    std::memcpy(m_words, other.m_words, m_wordCount * sizeof(Word));
}

BitSet &BitSet::operator=(const BitSet &other)
{
    ++g_copyWordCount;
    if (this == &other) {
        return *this;
    }

    Word *fresh = new Word[other.m_wordCount];
    std::memcpy(fresh, other.m_words, other.m_wordCount * sizeof(Word));

    delete[] m_words;
    m_words = fresh;
    m_size = other.m_size;
    m_wordCount = other.m_wordCount;
    m_tailMask = other.m_tailMask;
    return *this;
}

BitSet::BitSet(BitSet &&other) noexcept
    : m_words(other.m_words),
      m_size(other.m_size),
      m_wordCount(other.m_wordCount),
      m_tailMask(other.m_tailMask)
{
    other.m_words = nullptr;
    other.m_size = 0;
    other.m_wordCount = 0;
}

BitSet &BitSet::operator=(BitSet &&other) noexcept
{
    if (this != &other) {
        BitSet temp(std::move(other));
        swap(temp);
    }
    return *this;
}

void BitSet::swap(BitSet &other) noexcept{
    using std::swap;
    swap(m_words, other.m_words);
    swap(m_size, other.m_size);
    swap(m_wordCount, other.m_wordCount);
    swap(m_tailMask, other.m_tailMask);
}

void BitSet::checkIndex(std::size_t value) const
{
    if (value >= m_size) {
        throw Error("BitSet: значение " + std::to_string(value) +
                    " вне диапазона [0, " + std::to_string(m_size) + ")");
    }
}

void BitSet::checkSameSize(const BitSet &other) const
{
    if (m_size != other.m_size) {
        throw Error("BitSet: разные размеры диапазона (" +
                    std::to_string(m_size) + " и " +
                    std::to_string(other.m_size) + ")");
    }
}

void BitSet::setBit(std::size_t value, bool on)
{
    checkIndex(value);
    const std::size_t word = value / kWordBits;
    const unsigned bit = static_cast<unsigned>(value % kWordBits);
    if (on) {
        m_words[word] |= (Word{1} << bit);
    } else {
        m_words[word] &= ~(Word{1} << bit);
    }
}

void BitSet::insert(std::size_t value)
{
    setBit(value, true);
}

void BitSet::erase(std::size_t value)
{
    setBit(value, false);
}

bool BitSet::contains(std::size_t value) const
{
    checkIndex(value);
    return (m_words[value / kWordBits] &
            (Word{1} << static_cast<unsigned>(value % kWordBits))) != 0;
}

BitSet::BitReference BitSet::operator[](std::size_t value)
{
    checkIndex(value);
    return BitReference(*this, value);
}

bool BitSet::operator[](std::size_t value) const
{
    return contains(value);
}

BitSet::BitReference BitSet::at(std::size_t value)
{
    return (*this)[value];
}

bool BitSet::at(std::size_t value) const
{
    return contains(value);
}

BitSet &BitSet::operator|=(const BitSet &other)
{
    checkSameSize(other);
    for (std::size_t i = 0; i < m_wordCount; ++i) {
        m_words[i] |= other.m_words[i];
    }
    m_words[m_wordCount - 1] &= m_tailMask;
    return *this;
}

BitSet &BitSet::operator&=(const BitSet &other)
{
    checkSameSize(other);
    for (std::size_t i = 0; i < m_wordCount; ++i) {
        m_words[i] &= other.m_words[i];
    }
    m_words[m_wordCount - 1] &= m_tailMask;
    return *this;
}

BitSet &BitSet::operator^=(const BitSet &other)
{
    checkSameSize(other);
    for (std::size_t i = 0; i < m_wordCount; ++i) {
        m_words[i] ^= other.m_words[i];
    }
    m_words[m_wordCount - 1] &= m_tailMask;
    return *this;
}

BitSet &BitSet::operator-=(const BitSet &other)
{
    checkSameSize(other);
    for (std::size_t i = 0; i < m_wordCount; ++i) {
        m_words[i] &= ~other.m_words[i];
    }
    m_words[m_wordCount - 1] &= m_tailMask;
    return *this;
}

BitSet BitSet::operator~() const
{
    BitSet result(*this);
    for (std::size_t i = 0; i < result.m_wordCount; ++i) {
        result.m_words[i] = ~result.m_words[i];
    }

    result.m_words[result.m_wordCount - 1] &= result.m_tailMask;
    return result;
}

BitSet operator|(BitSet lhs, const BitSet &rhs)
{
    lhs |= rhs;
    return lhs;
}

BitSet operator&(BitSet lhs, const BitSet &rhs)
{
    lhs &= rhs;
    return lhs;
}

BitSet operator^(BitSet lhs, const BitSet &rhs)
{
    lhs ^= rhs;
    return lhs;
}

BitSet operator-(BitSet lhs, const BitSet &rhs)
{
    lhs -= rhs;
    return lhs;
}

std::size_t BitSet::count() const
{
    std::size_t total = 0;
    for (std::size_t i = 0; i < m_wordCount; ++i) {
        total += popcountWord(m_words[i]);
    }
    return total;
}

bool BitSet::empty() const
{
    for (std::size_t i = 0; i < m_wordCount; ++i) {
        if (m_words[i] != 0) {
            return false;
        }
    }
    return true;
}

bool BitSet::full() const
{
    for (std::size_t i = 0; i + 1 < m_wordCount; ++i) {
        if (m_words[i] != ~Word{0}) {
            return false;
        }
    }
    return m_words[m_wordCount - 1] == m_tailMask;
}

bool BitSet::isSubsetOf(const BitSet &other) const
{
    checkSameSize(other);
    for (std::size_t i = 0; i < m_wordCount; ++i) {
        if ((m_words[i] & ~other.m_words[i]) != 0) {
            return false;
        }
    }
    return true;
}

std::size_t BitSet::first() const
{
    for (std::size_t i = 0; i < m_wordCount; ++i) {
        if (m_words[i] != 0) {
            return i * kWordBits + lowestBit(m_words[i]);
        }
    }
    return npos;
}

std::size_t BitSet::next(std::size_t value) const
{
    if (value >= m_size) {
        return npos;
    }

    const std::size_t word = value / kWordBits;
    const unsigned bit = static_cast<unsigned>(value % kWordBits) + 1u;

    if (bit < kWordBits) {
        Word rest = m_words[word] & (~Word{0} << bit);
        if (rest != 0) {
            return word * kWordBits + lowestBit(rest);
        }
    }

    for (std::size_t i = word + 1; i < m_wordCount; ++i) {
        if (m_words[i] != 0) {
            return i * kWordBits + lowestBit(m_words[i]);
        }
    }
    return npos;
}

std::string toString(const BitSet &set, std::size_t limit)
{
    std::ostringstream out;
    out << "{ ";
    std::size_t value = set.first();
    std::size_t shown = 0;
    bool first = true;
    while (value != BitSet::npos) {
        if (shown == limit) {
            out << "...";
            break;
        }
        if (!first) {
            out << ", ";
        }
        out << value;
        first = false;
        ++shown;
        value = set.next(value);
    }
    out << " }";
    return out.str();
}
