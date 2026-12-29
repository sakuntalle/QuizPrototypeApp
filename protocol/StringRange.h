#pragma once

#include <concepts>
#include <ranges>
#include <string>

namespace quiz
{
	// Any collection of strings that knows its size, such as a vector or an array.
	template <typename Range>
	concept StringRange = std::ranges::sized_range<const Range>
		&& std::same_as<std::ranges::range_value_t<const Range>, std::string>;
}
