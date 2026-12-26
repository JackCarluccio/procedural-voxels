#pragma once

#include <cstddef>
#include <memory>
#include <new>
#include <utility>

namespace voxels::util {

    template <typename T, std::size_t Alignment = alignof(T)>
    class SlidingGrid {
        static_assert(Alignment >= alignof(T), "Alignment must be at least the alignment of T");
        static_assert((Alignment & (Alignment - 1)) == 0, "Alignment must be a power of two");

    public:
        using iterator = T*;
        using const_iterator = const T*;
        
        explicit SlidingGrid(std::size_t axis_size)
            : axis_size_(axis_size)
        {
            std::size_t count = axis_size_ * axis_size_;
            buffer_ = static_cast<T*>(::operator new(count * sizeof(T), std::align_val_t(Alignment)));

            try {
                std::uninitialized_default_construct_n(buffer_, count);
            } catch (...) {
                ::operator delete(buffer_, std::align_val_t{Alignment});
                throw;
            }
        }

        explicit SlidingGrid(std::size_t axis_size, const T& default_value)
            : axis_size_(axis_size)
        {
            std::size_t count = axis_size_ * axis_size_;
            buffer_ = static_cast<T*>(::operator new(count * sizeof(T), std::align_val_t(Alignment)));

            try {
                std::uninitialized_fill_n(buffer_, count, default_value);
            } catch (...) {
                ::operator delete(buffer_, std::align_val_t{Alignment});
                throw;
            }
        }
        
        ~SlidingGrid() {
            Release();
        }

        SlidingGrid(const SlidingGrid& other)
            : axis_size_(other.axis_size_)
        {
            std::size_t count = axis_size_ * axis_size_;
            buffer_ = static_cast<T*>(::operator new(count * sizeof(T), std::align_val_t(Alignment)));
            std::uninitialized_copy_n(other.buffer_, count, buffer_);
        }

        SlidingGrid& operator=(const SlidingGrid& other) {
            axis_size_ = other.axis_size_;
            ::operator delete(buffer_, std::align_val_t{Alignment});

            std::size_t count = axis_size_ * axis_size_;
            buffer_ = static_cast<T*>(::operator new(count * sizeof(T), std::align_val_t(Alignment)));

            for (std::size_t i = 0; i < count; i++) {
                buffer_[i] = T(other.buffer_[i]);
            }

            return *this;
        }

        SlidingGrid(SlidingGrid&& other) noexcept
            : axis_size_(other.axis_size_), buffer_(other.buffer_)
        {
            other.axis_size_ = 0;
            other.buffer_ = nullptr;
        }

        SlidingGrid& operator=(SlidingGrid&& other) noexcept {
            if (this == &other) {
                return *this;
            }

            Release();
            axis_size_ = other.axis_size_;
            buffer_ = other.buffer_;
            other.axis_size_ = 0;
            other.buffer_ = nullptr;

            return *this;
        }

        [[nodiscard]] static constexpr std::size_t Wrap(int dimension, std::size_t axis_size) noexcept {
            int mod = dimension % static_cast<int>(axis_size);
            return mod < 0 ? mod + static_cast<int>(axis_size) : mod;
        }

        [[nodiscard]] static constexpr std::size_t Index(int x, int y, std::size_t axis_size) noexcept {
            return Wrap(y, axis_size) * axis_size + Wrap(x, axis_size);
        }

        [[nodiscard]] static constexpr std::size_t GetIndexX(std::size_t index, std::size_t axis_size) noexcept {
            return index % axis_size;
        }
        [[nodiscard]] static constexpr std::size_t GetIndexY(std::size_t index, std::size_t axis_size) noexcept {
            return index / axis_size;
        }

        [[nodiscard]] T& operator[](std::size_t index) noexcept { return buffer_[index]; }
        [[nodiscard]] const T& operator[](std::size_t index) const noexcept { return buffer_[index]; }

        [[nodiscard]] std::size_t Wrap(int dimension) const noexcept { return Wrap(dimension, axis_size_); }

        [[nodiscard]] std::size_t Index(int x, int y) const noexcept { return Index(x, y, axis_size_); }

        [[nodiscard]] std::size_t GetIndexX(std::size_t index) const noexcept { return GetIndexX(index, axis_size_); }
        [[nodiscard]] std::size_t GetIndexY(std::size_t index) const noexcept { return GetIndexY(index, axis_size_); }

        [[nodiscard]] T& Get(std::size_t index) noexcept { return buffer_[index]; }
        [[nodiscard]] T& Get(int x, int y) noexcept { return buffer_[Index(x, y)]; }

        [[nodiscard]] const T& Get(std::size_t index) const noexcept { return buffer_[index]; }
        [[nodiscard]] const T& Get(int x, int y) const noexcept { return buffer_[Index(x, y)]; }

        void Set(std::size_t index, const T& value) noexcept {
            buffer_[index] = value;
        }
        void Set(int x, int y, const T& value) noexcept {
            buffer_[Index(x, y)] = value;
        }

        void Set(std::size_t index, T&& value) noexcept {
            buffer_[index] = std::move(value);
        }
        void Set(int x, int y, T&& value) noexcept {
            buffer_[Index(x, y)] = std::move(value);
        }

        [[nodiscard]] std::size_t GetSize() const noexcept { return axis_size_ * axis_size_; }
        [[nodiscard]] std::size_t GetAxisSize() const noexcept { return axis_size_; }

        [[nodiscard]] iterator begin() noexcept { return buffer_; }
        [[nodiscard]] iterator end() noexcept { return buffer_ + axis_size_ * axis_size_; }

        [[nodiscard]] const_iterator begin() const noexcept { return buffer_; }
        [[nodiscard]] const_iterator end() const noexcept { return buffer_ + axis_size_ * axis_size_; }

        [[nodiscard]] const_iterator cbegin() const noexcept { return buffer_; }
        [[nodiscard]] const_iterator cend() const noexcept { return buffer_ + axis_size_ * axis_size_; }

    private:
        std::size_t axis_size_;
        T* buffer_ = nullptr;

        void Release() noexcept {
            if (buffer_ == nullptr) {
                return;
            }

            std::destroy_n(buffer_, axis_size_ * axis_size_);
            ::operator delete(buffer_, std::align_val_t{Alignment});
            buffer_ = nullptr;
        }
    };
    
}
