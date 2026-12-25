#include "immutable_bitset.hpp"

#include <cstring>
#include <sstream>

namespace {

ImmutableBitSet::Word makeTailMask(std::size_t size) {
    const unsigned tailBits = static_cast<unsigned>(size % ImmutableBitSet::kWordBits);
    if (tailBits == 0) {
        return ~ImmutableBitSet::Word{0};
    }
    return (ImmutableBitSet::Word{1} << tailBits) - 1;
}

std::size_t popcountWord(ImmutableBitSet::Word word) {
    std::size_t total = 0;
    while (word != 0) {
        word &= word - 1;
        ++total;
    }
    return total;
}

unsigned lowestBit(ImmutableBitSet::Word word) {
    unsigned bit = 0;
    while ((word & (ImmutableBitSet::Word{1} << bit)) == 0) {
        ++bit;
    }
    return bit;
}

} // namespace

std::size_t ImmutableBitSet::s_deepCopies = 0;
std::size_t ImmutableBitSet::s_sharedCopies = 0;

ImmutableBitSet::Storage *ImmutableBitSet::createStorage(std::size_t wordCount, Word tailMask) {
    Storage *storage = new Storage;
    storage->words = new Word[wordCount]();
    storage->references = 1;
    storage->wordCount = wordCount;
    storage->tailMask = tailMask;
    return storage;
}

void ImmutableBitSet::destroyStorage(Storage *storage) {
    delete[] storage->words;
    delete storage;
}

ImmutableBitSet::ImmutableBitSet(std::size_t size)
    : m_storage(nullptr), m_size(size) {
    if (size == 0) {
        throw Error("размер диапазона должен быть больше 0");
    }
    const std::size_t wordCount = size / kWordBits + (size % kWordBits != 0 ? 1 : 0);
    m_storage = createStorage(wordCount, makeTailMask(size));
}

ImmutableBitSet::ImmutableBitSet(const ImmutableBitSet &other)
    : m_storage(other.m_storage), m_size(other.m_size) {
    if (m_storage != nullptr) {
        ++m_storage->references;
        ++s_sharedCopies;
    }
}

ImmutableBitSet &ImmutableBitSet::operator=(const ImmutableBitSet &other) {
    if (this != &other) {
        if (other.m_storage != nullptr) {
            ++other.m_storage->references;
            ++s_sharedCopies;
        }
        release();
        m_storage = other.m_storage;
        m_size = other.m_size;
    }
    return *this;
}

ImmutableBitSet::ImmutableBitSet(ImmutableBitSet &&other) noexcept
    : m_storage(other.m_storage), m_size(other.m_size) {
    other.m_storage = nullptr;
    other.m_size = 0;
}

ImmutableBitSet &ImmutableBitSet::operator=(ImmutableBitSet &&other) noexcept {
    if (this != &other) {
        release();
        m_storage = other.m_storage;
        m_size = other.m_size;
        other.m_storage = nullptr;
        other.m_size = 0;
    }
    return *this;
}

ImmutableBitSet::~ImmutableBitSet() {
    release();
}

void ImmutableBitSet::release() {
    if (m_storage == nullptr) {
        return;
    }
    --m_storage->references;
    if (m_storage->references == 0) {
        destroyStorage(m_storage);
    }
    m_storage = nullptr;
}

ImmutableBitSet::Storage *ImmutableBitSet::detach() {
    if (m_storage == nullptr || m_storage->references == 1) {
        return m_storage;
    }
    Storage *fresh = createStorage(m_storage->wordCount, m_storage->tailMask);
    std::memcpy(fresh->words, m_storage->words, m_storage->wordCount * sizeof(Word));
    ++s_deepCopies;
    --m_storage->references;
    m_storage = fresh;
    return m_storage;
}

void ImmutableBitSet::checkIndex(std::size_t value) const {
    if (value >= m_size) {
        throw Error("значение " + std::to_string(value) + " вне диапазона [0, " +
                    std::to_string(m_size) + ")");
    }
}

void ImmutableBitSet::checkSameSize(const ImmutableBitSet &other) const {
    if (m_size != other.m_size) {
        throw Error("разные размеры диапазона: " + std::to_string(m_size) + " и " +
                    std::to_string(other.m_size));
    }
}

ImmutableBitSet ImmutableBitSet::insert(std::size_t value) const {
    checkIndex(value);
    ImmutableBitSet result(*this);
    result.detach();
    result.m_storage->words[value / kWordBits] |= (Word{1} << (value % kWordBits));
    return result;
}

ImmutableBitSet ImmutableBitSet::erase(std::size_t value) const {
    checkIndex(value);
    ImmutableBitSet result(*this);
    result.detach();
    result.m_storage->words[value / kWordBits] &= ~(Word{1} << (value % kWordBits));
    return result;
}

ImmutableBitSet ImmutableBitSet::unite(const ImmutableBitSet &other) const {
    checkSameSize(other);
    Storage *storage = createStorage(m_storage->wordCount, m_storage->tailMask);
    for (std::size_t i = 0; i < m_storage->wordCount; ++i) {
        storage->words[i] = m_storage->words[i] | other.m_storage->words[i];
    }
    storage->words[storage->wordCount - 1] &= storage->tailMask;
    return ImmutableBitSet(storage, m_size);
}

ImmutableBitSet ImmutableBitSet::intersect(const ImmutableBitSet &other) const {
    checkSameSize(other);
    if (isSubsetOf(other)) {
        return *this;
    }
    if (other.isSubsetOf(*this)) {
        return other;
    }
    Storage *storage = createStorage(m_storage->wordCount, m_storage->tailMask);
    for (std::size_t i = 0; i < m_storage->wordCount; ++i) {
        storage->words[i] = m_storage->words[i] & other.m_storage->words[i];
    }
    return ImmutableBitSet(storage, m_size);
}

ImmutableBitSet ImmutableBitSet::subtract(const ImmutableBitSet &other) const {
    checkSameSize(other);
    bool overlaps = false;
    for (std::size_t i = 0; i < m_storage->wordCount && !overlaps; ++i) {
        overlaps = (m_storage->words[i] & other.m_storage->words[i]) != 0;
    }
    if (!overlaps) {
        return *this;
    }
    Storage *storage = createStorage(m_storage->wordCount, m_storage->tailMask);
    for (std::size_t i = 0; i < m_storage->wordCount; ++i) {
        storage->words[i] = m_storage->words[i] & ~other.m_storage->words[i];
    }
    return ImmutableBitSet(storage, m_size);
}

ImmutableBitSet ImmutableBitSet::complement() const {
    Storage *storage = createStorage(m_storage->wordCount, m_storage->tailMask);
    for (std::size_t i = 0; i < m_storage->wordCount; ++i) {
        storage->words[i] = ~m_storage->words[i];
    }
    storage->words[storage->wordCount - 1] &= storage->tailMask;
    return ImmutableBitSet(storage, m_size);
}

bool ImmutableBitSet::contains(std::size_t value) const {
    checkIndex(value);
    return (m_storage->words[value / kWordBits] &
            (Word{1} << (value % kWordBits))) != 0;
}

std::size_t ImmutableBitSet::count() const {
    std::size_t total = 0;
    for (std::size_t i = 0; i < m_storage->wordCount; ++i) {
        total += popcountWord(m_storage->words[i]);
    }
    return total;
}

bool ImmutableBitSet::empty() const {
    for (std::size_t i = 0; i < m_storage->wordCount; ++i) {
        if (m_storage->words[i] != 0) {
            return false;
        }
    }
    return true;
}

bool ImmutableBitSet::full() const {
    for (std::size_t i = 0; i + 1 < m_storage->wordCount; ++i) {
        if (m_storage->words[i] != ~Word{0}) {
            return false;
        }
    }
    return m_storage->words[m_storage->wordCount - 1] == m_storage->tailMask;
}

bool ImmutableBitSet::isSubsetOf(const ImmutableBitSet &other) const {
    checkSameSize(other);
    for (std::size_t i = 0; i < m_storage->wordCount; ++i) {
        if ((m_storage->words[i] & ~other.m_storage->words[i]) != 0) {
            return false;
        }
    }
    return true;
}

ImmutableBitSet ImmutableBitSet::filter(
    const std::function<bool(std::size_t)> &predicate) const {
    Storage *storage = createStorage(m_storage->wordCount, m_storage->tailMask);
    for (std::size_t value = first(); value != npos; value = next(value)) {
        if (predicate(value)) {
            storage->words[value / kWordBits] |= (Word{1} << (value % kWordBits));
        }
    }
    return ImmutableBitSet(storage, m_size);
}

int ImmutableBitSet::fold(int initial,
                          const std::function<int(int, std::size_t)> &combine) const {
    int result = initial;
    for (std::size_t value = first(); value != npos; value = next(value)) {
        result = combine(result, value);
    }
    return result;
}

std::size_t ImmutableBitSet::first() const {
    for (std::size_t i = 0; i < m_storage->wordCount; ++i) {
        if (m_storage->words[i] != 0) {
            return i * kWordBits + lowestBit(m_storage->words[i]);
        }
    }
    return npos;
}

std::size_t ImmutableBitSet::next(std::size_t value) const {
    if (value >= m_size) {
        return npos;
    }
    const std::size_t word = value / kWordBits;
    const unsigned bit = static_cast<unsigned>(value % kWordBits) + 1u;
    if (bit < kWordBits) {
        const Word rest = m_storage->words[word] & (~Word{0} << bit);
        if (rest != 0) {
            return word * kWordBits + lowestBit(rest);
        }
    }
    for (std::size_t i = word + 1; i < m_storage->wordCount; ++i) {
        if (m_storage->words[i] != 0) {
            return i * kWordBits + lowestBit(m_storage->words[i]);
        }
    }
    return npos;
}

std::string toString(const ImmutableBitSet &set, std::size_t limit) {
    std::ostringstream out;
    out << "{ ";
    std::size_t value = set.first();
    std::size_t shown = 0;
    bool first = true;
    while (value != ImmutableBitSet::npos) {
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
