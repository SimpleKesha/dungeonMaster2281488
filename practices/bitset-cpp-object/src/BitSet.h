#ifndef BITSET_H
#define BITSET_H

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>

class BitSet {
public:
    using Word = unsigned long long;
    static constexpr std::size_t kWordBits = 64;

    class Error : public std::runtime_error {
    public:
        explicit Error(const std::string &what) : std::runtime_error(what) {}
    };

    class BitReference {
    public:
        BitReference(BitSet &owner, std::size_t index)
            : m_owner(owner), m_index(index) {}

        BitReference &operator=(bool value) {
            m_owner.setBit(m_index, value);
            return *this;
        }

        BitReference &operator=(const BitReference &other) {
            return *this = static_cast<bool>(other);
        }

        operator bool() const { return m_owner.contains(m_index); }

        BitReference &operator&=(bool value) {
            return *this = (static_cast<bool>(*this) && value);
        }
        BitReference &operator|=(bool value) {
            return *this = (static_cast<bool>(*this) || value);
        }
        BitReference &operator^=(bool value) {
            return *this = (static_cast<bool>(*this) != value);
        }

        BitReference operator~() const {
            m_owner.setBit(m_index, !m_owner.contains(m_index));
            return BitReference(m_owner, m_index);
        }

        bool operator==(const BitReference &other) const {
            return static_cast<bool>(*this) == static_cast<bool>(other);
        }
        bool operator!=(const BitReference &other) const {
            return !(*this == other);
        }

        bool value() const { return m_owner.contains(m_index); }
        std::size_t index() const { return m_index; }

    private:
        BitSet &m_owner;
        std::size_t m_index;
    };

    explicit BitSet(std::size_t size);
    ~BitSet();
    BitSet(const BitSet &other);
    BitSet &operator=(const BitSet &other);

    BitSet(BitSet &&other) noexcept;
    BitSet &operator=(BitSet &&other) noexcept;

    void setBit(std::size_t value, bool on);

    void swap(BitSet &other) noexcept;

    void insert(std::size_t value);
    void erase(std::size_t value);
    bool contains(std::size_t value) const;

    BitReference operator[](std::size_t value);
    bool operator[](std::size_t value) const;
    BitReference at(std::size_t value);
    bool at(std::size_t value) const;

    BitSet &operator|=(const BitSet &other);
    BitSet &operator&=(const BitSet &other);
    BitSet &operator^=(const BitSet &other);
    BitSet &operator-=(const BitSet &other);
    BitSet operator~() const;

    friend BitSet operator|(BitSet lhs, const BitSet &rhs);
    friend BitSet operator&(BitSet lhs, const BitSet &rhs);
    friend BitSet operator^(BitSet lhs, const BitSet &rhs);
    friend BitSet operator-(BitSet lhs, const BitSet &rhs);

    std::size_t count() const;
    std::size_t size() const { return m_size; }
    std::size_t wordCount() const { return m_wordCount; }
    bool empty() const;
    bool full() const;
    bool isSubsetOf(const BitSet &other) const;

    std::size_t first() const;

    std::size_t next(std::size_t value) const;

    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

private:
    void checkIndex(std::size_t value) const;
    void checkSameSize(const BitSet &other) const;

    Word *m_words;
    std::size_t m_size;
    std::size_t m_wordCount;
    Word m_tailMask;
};

std::string toString(const BitSet &set, std::size_t limit = 12);

extern std::size_t g_copyWordCount;

#endif
