#pragma once

// origin: GameChanger-afk/flat-hash-map
// Origin has no license. File will be removed if autor would ask abuot it.
// Chancellorikseew chages:
// name flat_hash_map -> FlatHashMap
// __builtin_ctz -> std::countr_zero (for MSVC compatibility)

#include <functional>
#include <initializer_list>
#include <utility>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <algorithm>
#include <new>
#include <bit>
#include <emmintrin.h> // SSE2

template <
    class Key,
    class T,
    class Hash = std::hash<Key>,
    class KeyEqual = std::equal_to<Key>
>
class FlatHashMap
{
public:
    using key_type = Key;
    using mapped_type = T;
    using value_type = std::pair<const Key, T>;
    using size_type = std::size_t;
    using hasher = Hash;
    using key_equal = KeyEqual;

    class iterator;
    class const_iterator;

private:
    // ==================== Константы ====================
    
    static constexpr int8_t kEmpty = -128;
    static constexpr int8_t kDeleted = -2;
    static constexpr int8_t kSentinel = -1;
    static constexpr size_type kGroupSize = 16;
    static constexpr size_type kMinCapacity = kGroupSize;
    
    // ==================== Внутренние структуры ====================
    
    struct Slot {
        alignas(value_type) char storage[sizeof(value_type)];
        
        value_type* ptr() { return reinterpret_cast<value_type*>(storage); }
        const value_type* ptr() const { return reinterpret_cast<const value_type*>(storage); }
    };
    
    struct GroupMatch {
        uint16_t mask;
        
        explicit GroupMatch(uint16_t m) : mask(m) {}
        
        bool has_match() const { return mask != 0; }
        int first_match() const { return std::countr_zero(mask); }
        
        class iterator {
            uint16_t mask_;
        public:
            explicit iterator(uint16_t mask) : mask_(mask) {}
            int operator*() const { return std::countr_zero(mask_); }
            iterator& operator++() {
                mask_ &= (mask_ - 1);
                return *this;
            }
            bool operator!=(const iterator& other) const {
                return mask_ != other.mask_;
            }
        };
        
        iterator begin() const { return iterator(mask); }
        iterator end() const { return iterator(0); }
    };
    
    // ==================== Члены класса ====================
    
    int8_t* ctrl_;
    Slot* slots_;
    size_type capacity_;
    size_type size_;
    float max_load_factor_;
    Hash hash_;
    KeyEqual equal_;
    
    // ==================== Вспомогательные методы ====================
    
    GroupMatch match_byte(const int8_t* group, int8_t target) const {
        __m128i ctrl_vec = _mm_loadu_si128(reinterpret_cast<const __m128i*>(group));
        __m128i target_vec = _mm_set1_epi8(target);
        __m128i cmp = _mm_cmpeq_epi8(ctrl_vec, target_vec);
        uint16_t mask = _mm_movemask_epi8(cmp);
        return GroupMatch(mask);
    }
    
    GroupMatch match_empty_or_deleted(const int8_t* group) const {
        __m128i ctrl_vec = _mm_loadu_si128(reinterpret_cast<const __m128i*>(group));
        uint16_t mask = _mm_movemask_epi8(ctrl_vec);
        return GroupMatch(mask);
    }
    
    int8_t h2(size_t hash) const {
        return hash & 0x7F;
    }
    
    size_type group_index(size_t hash) const {
        return (hash >> 7) % (capacity_ / kGroupSize);
    }
    
    size_type next_group(size_type group_idx) const {
        return (group_idx + 1) % (capacity_ / kGroupSize);
    }
    
    void init_ctrl(size_type capacity) {
        ctrl_ = static_cast<int8_t*>(::operator new((capacity + kGroupSize) * sizeof(int8_t)));
        std::fill_n(ctrl_, capacity, kEmpty);
        std::fill_n(ctrl_ + capacity, kGroupSize, kSentinel);
    }
    
    void allocate_table(size_type capacity) {
        if (capacity < kMinCapacity) {
            capacity = kMinCapacity;
        }
        capacity = ((capacity + kGroupSize - 1) / kGroupSize) * kGroupSize;
        
        capacity_ = capacity;
        init_ctrl(capacity);
        slots_ = static_cast<Slot*>(::operator new(capacity * sizeof(Slot)));
    }
    
    void deallocate_table() {
        if (ctrl_) {
            ::operator delete(ctrl_);
            ctrl_ = nullptr;
        }
        if (slots_) {
            ::operator delete(slots_);
            slots_ = nullptr;
        }
    }
    
    void destroy_all() {
        for (size_type i = 0; i < capacity_; ++i) {
            if (ctrl_[i] >= 0) {
                slots_[i].ptr()->~value_type();
            }
        }
    }
    
    size_type find_slot(const key_type& key) const {
        if (capacity_ == 0) return capacity_;
        
        size_t hash_val = hash_(key);
        int8_t h2_val = h2(hash_val);
        size_type group_idx = group_index(hash_val);
        
        for (size_type i = 0; i < capacity_ / kGroupSize; ++i) {
            size_type base = group_idx * kGroupSize;
            const int8_t* group = ctrl_ + base;
            
            auto matches = match_byte(group, h2_val);
            for (int offset : matches) {
                size_t slot_idx = base + offset;
                if (equal_(slots_[slot_idx].ptr()->first, key)) {
                    return slot_idx;
                }
            }
            
            auto empty = match_byte(group, kEmpty);
            if (empty.has_match()) {
                return capacity_;
            }
            
            group_idx = next_group(group_idx);
        }
        
        return capacity_;
    }
    
    size_type find_insert_slot(const key_type& key, size_t hash_val) {
        int8_t h2_val = h2(hash_val);
        size_type group_idx = group_index(hash_val);
        
        for (size_type i = 0; i < capacity_ / kGroupSize; ++i) {
            size_type base = group_idx * kGroupSize;
            const int8_t* group = ctrl_ + base;
            
            auto matches = match_byte(group, h2_val);
            for (int offset : matches) {
                size_t slot_idx = base + offset;
                if (equal_(slots_[slot_idx].ptr()->first, key)) {
                    return slot_idx;
                }
            }
            
            auto empty_or_del = match_empty_or_deleted(group);
            if (empty_or_del.has_match()) {
                return base + empty_or_del.first_match();
            }
            
            group_idx = next_group(group_idx);
        }
        
        return capacity_;
    }
    
    bool needs_rehash() const {
        if (capacity_ == 0) return true;  
        return static_cast<float>(size_ + 1) / capacity_ > max_load_factor_;
    }
    
    void rehash_if_needed() {
        if (capacity_ == 0) {  
            reserve(kMinCapacity);
            return;
        }
        if (needs_rehash()) {
            reserve(capacity_ * 2);
        }
    }
    
    template <typename K, typename V>
    std::pair<iterator, bool> insert_impl(K&& key, V&& value) {
        rehash_if_needed();
        
        size_t hash_val = hash_(key);
        size_type slot_idx = find_insert_slot(key, hash_val);
        
        if (slot_idx == capacity_) {
            reserve(capacity_ * 2);
            return insert_impl(std::forward<K>(key), std::forward<V>(value));
        }
        
        if (ctrl_[slot_idx] >= 0) {
            return {iterator(this, slot_idx), false};
        }
        
        new (slots_[slot_idx].ptr()) value_type(std::forward<K>(key), std::forward<V>(value));
        ctrl_[slot_idx] = h2(hash_val);
        ++size_;
        
        return {iterator(this, slot_idx), true};
    }

public:
    // ==================== Конструкторы и деструктор ====================
    
    FlatHashMap()
        : ctrl_(nullptr), slots_(nullptr), capacity_(0), size_(0),
          max_load_factor_(0.75f), hash_(), equal_() {}
    
    explicit FlatHashMap(size_type bucket_count,
                          const Hash& hash = Hash(),
                          const KeyEqual& equal = KeyEqual())
        : ctrl_(nullptr), slots_(nullptr), capacity_(0), size_(0),
          max_load_factor_(0.75f), hash_(hash), equal_(equal) {
        if (bucket_count > 0) {
            allocate_table(bucket_count);
        }
    }
    
    template <class InputIt>
    FlatHashMap(InputIt first, InputIt last,
                  size_type bucket_count = 0,
                  const Hash& hash = Hash(),
                  const KeyEqual& equal = KeyEqual())
        : FlatHashMap(bucket_count, hash, equal) {
        insert(first, last);
    }
    
    FlatHashMap(std::initializer_list<value_type> init,
                  size_type bucket_count = 0,
                  const Hash& hash = Hash(),
                  const KeyEqual& equal = KeyEqual())
        : FlatHashMap(bucket_count, hash, equal) {
        insert(init);
    }
    
    FlatHashMap(const FlatHashMap& other)
        : ctrl_(nullptr), slots_(nullptr), capacity_(0), size_(0),
          max_load_factor_(other.max_load_factor_),
          hash_(other.hash_), equal_(other.equal_) {
        if (other.capacity_ > 0) {
            allocate_table(other.capacity_);
            for (size_type i = 0; i < other.capacity_; ++i) {
                if (other.ctrl_[i] >= 0) {
                    new (slots_[i].ptr()) value_type(*other.slots_[i].ptr());
                    ctrl_[i] = other.ctrl_[i];
                    ++size_;
                }
            }
        }
    }
    
    FlatHashMap(FlatHashMap&& other) noexcept
        : ctrl_(other.ctrl_), slots_(other.slots_),
          capacity_(other.capacity_), size_(other.size_),
          max_load_factor_(other.max_load_factor_),
          hash_(std::move(other.hash_)), equal_(std::move(other.equal_)) {
        other.ctrl_ = nullptr;
        other.slots_ = nullptr;
        other.capacity_ = 0;
        other.size_ = 0;
    }
    
    ~FlatHashMap() {
        if (ctrl_) {
            destroy_all();
            deallocate_table();
        }
    }
    
    // ==================== Операторы присваивания ====================
    
    FlatHashMap& operator=(const FlatHashMap& other) {
        if (this != &other) {
            FlatHashMap tmp(other);
            swap(tmp);
        }
        return *this;
    }
    
    FlatHashMap& operator=(FlatHashMap&& other) noexcept {
        if (this != &other) {
            destroy_all();
            deallocate_table();
            
            ctrl_ = other.ctrl_;
            slots_ = other.slots_;
            capacity_ = other.capacity_;
            size_ = other.size_;
            max_load_factor_ = other.max_load_factor_;
            hash_ = std::move(other.hash_);
            equal_ = std::move(other.equal_);
            
            other.ctrl_ = nullptr;
            other.slots_ = nullptr;
            other.capacity_ = 0;
            other.size_ = 0;
        }
        return *this;
    }
    
    FlatHashMap& operator=(std::initializer_list<value_type> init) {
        clear();
        insert(init);
        return *this;
    }
    
    void swap(FlatHashMap& other) noexcept {
        std::swap(ctrl_, other.ctrl_);
        std::swap(slots_, other.slots_);
        std::swap(capacity_, other.capacity_);
        std::swap(size_, other.size_);
        std::swap(max_load_factor_, other.max_load_factor_);
        std::swap(hash_, other.hash_);
        std::swap(equal_, other.equal_);
    }
    
    // ==================== Итераторы ====================
    
    iterator begin() noexcept {
        iterator it(this, 0);
        it.skip_empty();
        return it;
    }
    
    const_iterator begin() const noexcept {
        const_iterator it(this, 0);
        it.skip_empty();
        return it;
    }
    
    const_iterator cbegin() const noexcept { return begin(); }
    
    iterator end() noexcept { return iterator(this, capacity_); }
    const_iterator end() const noexcept { return const_iterator(this, capacity_); }
    const_iterator cend() const noexcept { return end(); }
    
    // ==================== Размер и состояние ====================
    
    bool empty() const noexcept { return size_ == 0; }
    size_type size() const noexcept { return size_; }
    
    void clear() noexcept {
        destroy_all();
        if (ctrl_) {
            std::fill_n(ctrl_, capacity_, kEmpty);
        }
        size_ = 0;
    }
    
    // ==================== Вставка ====================
    
    std::pair<iterator, bool> insert(const value_type& value) {
        return insert_impl(value.first, value.second);
    }
    
    std::pair<iterator, bool> insert(value_type&& value) {
        return insert_impl(std::move(const_cast<Key&>(value.first)),
                          std::move(value.second));
    }
    
    template <class InputIt>
    void insert(InputIt first, InputIt last) {
        for (; first != last; ++first) {
            insert(*first);
        }
    }
    
    void insert(std::initializer_list<value_type> init) {
        insert(init.begin(), init.end());
    }
    
    template <class... Args>
    std::pair<iterator, bool> emplace(Args&&... args) {
        value_type temp(std::forward<Args>(args)...);
        return insert(std::move(temp));
    }
    
    // ==================== Удаление ====================
    
    size_type erase(const key_type& key) {
        size_type slot_idx = find_slot(key);
        if (slot_idx == capacity_) {
            return 0;
        }
        
        slots_[slot_idx].ptr()->~value_type();
        ctrl_[slot_idx] = kDeleted;
        --size_;
        return 1;
    }
    
    iterator erase(iterator pos) {
        size_type idx = pos.index_;
        slots_[idx].ptr()->~value_type();
        ctrl_[idx] = kDeleted;
        --size_;
        
        ++pos;
        return pos;
    }
    
    // ==================== Ёмкость ====================
    
    void reserve(size_type new_capacity) {
        if (new_capacity <= capacity_) return;
        
        FlatHashMap new_map(new_capacity, hash_, equal_);
        new_map.max_load_factor_ = max_load_factor_;
        
        for (size_type i = 0; i < capacity_; ++i) {
            if (ctrl_[i] >= 0) {
                new_map.insert(std::move(*slots_[i].ptr()));
            }
        }
        
        swap(new_map);
    }
    
    size_type capacity() const noexcept { return capacity_; }
    
    float load_factor() const noexcept {
        return capacity_ == 0 ? 0.0f : static_cast<float>(size_) / capacity_;
    }
    
    void max_load_factor(float ml) { max_load_factor_ = ml; }
    float max_load_factor() const noexcept { return max_load_factor_; }
    
    // ==================== Доступ к элементам ====================
    
    mapped_type& operator[](const key_type& key) {
        rehash_if_needed();
        
        size_t hash_val = hash_(key);
        size_type slot_idx = find_insert_slot(key, hash_val);
        
        if (slot_idx == capacity_) {
            reserve(capacity_ * 2);
            return (*this)[key];
        }
        
        if (ctrl_[slot_idx] < 0) {
            new (slots_[slot_idx].ptr()) value_type(key, mapped_type());
            ctrl_[slot_idx] = h2(hash_val);
            ++size_;
        }
        
        return slots_[slot_idx].ptr()->second;
    }
    
    mapped_type& operator[](key_type&& key) {
        rehash_if_needed();
        
        size_t hash_val = hash_(key);
        size_type slot_idx = find_insert_slot(key, hash_val);
        
        if (slot_idx == capacity_) {
            reserve(capacity_ * 2);
            return (*this)[std::move(key)];
        }
        
        if (ctrl_[slot_idx] < 0) {
            new (slots_[slot_idx].ptr()) value_type(std::move(key), mapped_type());
            ctrl_[slot_idx] = h2(hash_val);
            ++size_;
        }
        
        return slots_[slot_idx].ptr()->second;
    }
    
    mapped_type& at(const key_type& key) {
        size_type slot_idx = find_slot(key);
        if (slot_idx == capacity_) {
            throw std::out_of_range("flat_hash_map::at: key not found");
        }
        return slots_[slot_idx].ptr()->second;
    }
    
    const mapped_type& at(const key_type& key) const {
        size_type slot_idx = find_slot(key);
        if (slot_idx == capacity_) {
            throw std::out_of_range("flat_hash_map::at: key not found");
        }
        return slots_[slot_idx].ptr()->second;
    }
    
    // ==================== Поиск ====================
    
    iterator find(const key_type& key) {
        size_type slot_idx = find_slot(key);
        if (slot_idx == capacity_) {
            return end();
        }
        return iterator(this, slot_idx);
    }
    
    const_iterator find(const key_type& key) const {
        size_type slot_idx = find_slot(key);
        if (slot_idx == capacity_) {
            return end();
        }
        return const_iterator(this, slot_idx);
    }
    
    bool contains(const key_type& key) const {
        return find_slot(key) != capacity_;
    }
    
    size_type count(const key_type& key) const {
        return contains(key) ? 1 : 0;
    }
};

// ==================== Итератор ====================

template <class Key, class T, class Hash, class KeyEqual>
class FlatHashMap<Key, T, Hash, KeyEqual>::iterator {
    friend class FlatHashMap;
    friend class const_iterator;
    
    FlatHashMap* map_;
    size_type index_;
    
    iterator(FlatHashMap* map, size_type index) : map_(map), index_(index) {}
    
    void skip_empty() {
        while (index_ < map_->capacity_ && map_->ctrl_[index_] < 0) {
            ++index_;
        }
    }
    
public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = FlatHashMap::value_type;
    using difference_type = std::ptrdiff_t;
    using pointer = value_type*;
    using reference = value_type&;
    
    iterator() : map_(nullptr), index_(0) {}
    
    reference operator*() const { return *map_->slots_[index_].ptr(); }
    pointer operator->() const { return map_->slots_[index_].ptr(); }
    
    iterator& operator++() {
        ++index_;
        skip_empty();
        return *this;
    }
    
    iterator operator++(int) {
        iterator tmp = *this;
        ++(*this);
        return tmp;
    }
    
    bool operator==(const iterator& other) const {
        return map_ == other.map_ && index_ == other.index_;
    }
    
    bool operator!=(const iterator& other) const {
        return !(*this == other);
    }
};

// ==================== Константный итератор ====================

template <class Key, class T, class Hash, class KeyEqual>
class FlatHashMap<Key, T, Hash, KeyEqual>::const_iterator {
    friend class FlatHashMap;
    
    const FlatHashMap* map_;
    size_type index_;
    
    const_iterator(const FlatHashMap* map, size_type index) : map_(map), index_(index) {}
    
    void skip_empty() {
        while (index_ < map_->capacity_ && map_->ctrl_[index_] < 0) {
            ++index_;
        }
    }
    
public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = FlatHashMap::value_type;
    using difference_type = std::ptrdiff_t;
    using pointer = const value_type*;
    using reference = const value_type&;
    
    const_iterator() : map_(nullptr), index_(0) {}
    const_iterator(const iterator& it) : map_(it.map_), index_(it.index_) {}
    
    reference operator*() const { return *map_->slots_[index_].ptr(); }
    pointer operator->() const { return map_->slots_[index_].ptr(); }
    
    const_iterator& operator++() {
        ++index_;
        skip_empty();
        return *this;
    }
    
    const_iterator operator++(int) {
        const_iterator tmp = *this;
        ++(*this);
        return tmp;
    }
    
    bool operator==(const const_iterator& other) const {
        return map_ == other.map_ && index_ == other.index_;
    }
    
    bool operator!=(const const_iterator& other) const {
        return !(*this == other);
    }
};
