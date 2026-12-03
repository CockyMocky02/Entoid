#include "util.hpp"

template<typename T>
std::optional<std::size_t> linear_search(
    const std::vector<T>& in_vec,
    const T& target)
{
    for (std::size_t i = 0; i < in_vec.size(); i++)
    {
        if (in_vec[i] == target)
        {
            return i;
        }
    }

    return std::nullopt;
}