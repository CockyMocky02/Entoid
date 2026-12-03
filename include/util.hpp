#pragma once

#include <vector>
#include <optional>

template <typename T>
std::optional<std::size_t> linear_search(const std::vector<T> &in_vec, const T &target);