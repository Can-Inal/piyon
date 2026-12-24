#pragma once

#include <array>
#include <cassert>
#include <cstddef>
#include <stdexcept>
#include <utility>

namespace piyon
{

    template <typename T, std::size_t N>
    class list
    {
        static_assert(N > 0, "List capacity must be greater than zero");

    public:
        constexpr list() noexcept = default;

        constexpr void push_back(const T& value)
        {
            if (m_size == N)
                throw std::length_error("List capacity exceeded");

            m_data[m_size] = value;
            ++m_size;
        }

        constexpr void push_back(T&& value)
        {
            if (m_size == N)
                throw std::length_error("List capacity exceeded");

            m_data[m_size] = std::move(value);
            ++m_size;
        }

        template <typename... Args>
        constexpr T& emplace_back(Args&&... args)
        {
            if (m_size == N)
                throw std::length_error("List capacity exceeded");

            m_data[m_size] = T(std::forward<Args>(args)...);

            return m_data[m_size++];
        }

        constexpr void pop_back() noexcept
        {
            assert(m_size > 0 && "Cannot pop from an empty list");
            --m_size;
        }

        constexpr void clear() noexcept
        {
            m_size = 0;
        }

        [[nodiscard]] constexpr std::size_t size() const noexcept
        {
            return m_size;
        }

        [[nodiscard]] constexpr std::size_t capacity() const noexcept
        {
            return N;
        }

        [[nodiscard]] constexpr bool empty() const noexcept
        {
            return m_size == 0;
        }

        [[nodiscard]] constexpr bool full() const noexcept
        {
            return m_size == N;
        }

        [[nodiscard]] constexpr T& operator[](std::size_t index) noexcept
        {
            assert(index < m_size && "List index out of bounds");
            return m_data[index];
        }

        [[nodiscard]] constexpr const T& operator[](std::size_t index) const noexcept
        {
            assert(index < m_size && "List index out of bounds");
            return m_data[index];
        }

        [[nodiscard]] constexpr T& front() noexcept
        {
            assert(m_size > 0 && "List is empty");
            return m_data[0];
        }

        [[nodiscard]] constexpr const T& front() const noexcept
        {
            assert(m_size > 0 && "List is empty");
            return m_data[0];
        }

        [[nodiscard]] constexpr T& back() noexcept
        {
            assert(m_size > 0 && "List is empty");
            return m_data[m_size - 1];
        }

        [[nodiscard]] constexpr const T& back() const noexcept
        {
            assert(m_size > 0 && "List is empty");
            return m_data[m_size - 1];
        }

        [[nodiscard]] constexpr T* begin() noexcept
        {
            return m_data.data();
        }

        [[nodiscard]] constexpr const T* begin() const noexcept
        {
            return m_data.data();
        }

        [[nodiscard]] constexpr T* end() noexcept
        {
            return m_data.data() + m_size;
        }

        [[nodiscard]] constexpr const T* end() const noexcept
        {
            return m_data.data() + m_size;
        }

    private:
        std::array<T, N> m_data{};
        std::size_t m_size{0};
    };

} // namespace piyon
