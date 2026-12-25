#ifndef IMMUTABLE_BITSET_HPP
#define IMMUTABLE_BITSET_HPP

#include <cstddef>
#include <functional>
#include <stdexcept>
#include <string>

class ImmutableBitSet {
public:
    using Word = unsigned long long;
    static constexpr std::size_t kWordBits = 64;
    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

    class Error : public std::runtime_error {
    public:
        explicit Error(const std::string &what) : std::runtime_error(what) {}
    };

    explicit ImmutableBitSet(std::size_t size);
    ImmutableBitSet(const ImmutableBitSet &other);
    ImmutableBitSet &operator=(const ImmutableBitSet &other);
    ImmutableBitSet(ImmutableBitSet &&other) noexcept;
    ImmutableBitSet &operator=(ImmutableBitSet &&other) noexcept;
    ~ImmutableBitSet();

    ImmutableBitSet insert(std::size_t value) const;
    ImmutableBitSet erase(std::size_t value) const;

    ImmutableBitSet unite(const ImmutableBitSet &other) const;
    ImmutableBitSet intersect(const ImmutableBitSet &other) const;
    ImmutableBitSet subtract(const ImmutableBitSet &other) const;
    ImmutableBitSet complement() const;

    bool contains(std::size_t value) const;
    std::size_t count() const;
    std::size_t size() const { return m_size; }
    std::size_t wordCount() const {
        return m_storage != nullptr ? m_storage->wordCount : 0;
    }
    bool empty() const;
    bool full() const;
    bool isSubsetOf(const ImmutableBitSet &other) const;

    ImmutableBitSet filter(const std::function<bool(std::size_t)> &predicate) const;
    int fold(int initial, const std::function<int(int, std::size_t)> &combine) const;

    std::size_t first() const;
    std::size_t next(std::size_t value) const;

    std::size_t useCount() const {
        return m_storage != nullptr ? m_storage->references : 0;
    }
    static std::size_t deepCopies() { return s_deepCopies; }
    static std::size_t sharedCopies() { return s_sharedCopies; }
    static void resetStatistics() {
        s_deepCopies = 0;
        s_sharedCopies = 0;
    }

private:
    struct Storage {
        Word *words;
        std::size_t references;
        std::size_t wordCount;
        Word tailMask;
    };

    ImmutableBitSet(Storage *storage, std::size_t size)
        : m_storage(storage), m_size(size) {}

    static Storage *createStorage(std::size_t wordCount, Word tailMask);
    static void destroyStorage(Storage *storage);
    void release();
    Storage *detach();
    void checkIndex(std::size_t value) const;
    void checkSameSize(const ImmutableBitSet &other) const;

    Storage *m_storage;
    std::size_t m_size;

    static std::size_t s_deepCopies;
    static std::size_t s_sharedCopies;
};

std::string toString(const ImmutableBitSet &set, std::size_t limit = 12);

#endif
