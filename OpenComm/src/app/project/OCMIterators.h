#pragma once
#include "types.h"
#include "OCMProjectData.h"

namespace app
{
	template<typename k, typename v>
	struct OCMMapIterator
	{
		using Base = typename std::map<k, v>::iterator;
		Base it;

		using iterator_category = std::forward_iterator_tag;
		using value_type = v;
		using difference_type = std::ptrdiff_t;
		using pointer = v*;
		using reference = v&;

		reference operator*()  const { return it->second; }
		pointer   operator->() const { return &it->second; }
		OCMMapIterator<k, v>& operator++() { ++it; return *this; }
		OCMMapIterator<k, v>  operator++(int32) { OCMMapIterator<k, v> tmp{ *this }; ++it; return tmp; }
		bool operator==(const OCMMapIterator<k, v>& rhs) const { return it == rhs.it; }
		bool operator!=(const OCMMapIterator<k, v>& rhs) const { return it != rhs.it; }

	}; // End of struct OCMMapIterator.

	template<typename k, typename v>
	struct OCMMapRange
	{
		std::map<k, v>* m;
		OCMMapIterator<k, v> begin() { return OCMMapIterator<k, v>{ m->begin() }; }
		OCMMapIterator<k, v> end() { return OCMMapIterator<k, v>{ m->end() }; }

	}; // End of struct OCMMapRange.
	

	template<typename k, typename v>
	struct OCMConstMapIterator
	{
		using Base = typename std::map<k, v>::const_iterator;
		Base it;

		using iterator_category = std::forward_iterator_tag;
		using value_type = const v;
		using difference_type = std::ptrdiff_t;
		using pointer = const v*;
		using reference = const v&;

		reference operator*()  const { return it->second; }
		pointer   operator->() const { return &it->second; }
		OCMConstMapIterator<k, v>& operator++() { ++it; return *this; }
		OCMConstMapIterator<k, v>  operator++(int32) { OCMConstMapIterator<k, v> tmp{ *this }; ++it; return tmp; }
		bool operator==(const OCMConstMapIterator<k, v>& rhs) const { return it == rhs.it; }
		bool operator!=(const OCMConstMapIterator<k, v>& rhs) const { return it != rhs.it; }

	}; // End of struct OCMConstMapIterator.

	template<typename k, typename v>
	struct OCMConstMapRange
	{
		const std::map<k, v>* m;
		OCMConstMapIterator<k, v> begin() { return OCMConstMapIterator<k, v>{ m->begin() }; }
		OCMConstMapIterator<k, v> end() { return OCMConstMapIterator<k, v>{ m->end() }; }

	}; // End of struct OCMConstMapRange.
	

	template<typename T>
	struct OCMVectorRange
	{
		std::vector<T>* v;
		auto begin() { return v->begin(); }
		auto end() { return v->end(); }

	}; // End of struct OCMVectorRange.

	template<typename T>
	struct OCMConstVectorRange
	{
		const std::vector<T>* v;
		auto begin() { return v->begin(); }
		auto end() { return v->end(); }

	}; // End of struct OCMVectorRange.


}; // End of namespace app.

