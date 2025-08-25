#pragma once
#include "types.h"

namespace app
{
	template<typename k, typename v>
	struct MapIterator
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
		MapIterator<k, v>& operator++() { ++it; return *this; }
		MapIterator<k, v>  operator++(int32) { MapIterator<k, v> tmp{ *this }; ++it; return tmp; }
		bool operator==(const MapIterator<k, v>& rhs) const { return it == rhs.it; }
		bool operator!=(const MapIterator<k, v>& rhs) const { return it != rhs.it; }

	}; // End of struct MapIterator.

	template<typename k, typename v>
	struct MapRange
	{
		std::map<k, v>* m;
		MapIterator<k, v> begin() { return MapIterator<k, v>{ m->begin() }; }
		MapIterator<k, v> end() { return MapIterator<k, v>{ m->end() }; }

	}; // End of struct MapRange.


	template<typename k, typename v>
	struct ConstMapIterator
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
		ConstMapIterator<k, v>& operator++() { ++it; return *this; }
		ConstMapIterator<k, v>  operator++(int32) { ConstMapIterator<k, v> tmp{ *this }; ++it; return tmp; }
		bool operator==(const ConstMapIterator<k, v>& rhs) const { return it == rhs.it; }
		bool operator!=(const ConstMapIterator<k, v>& rhs) const { return it != rhs.it; }

	}; // End of struct ConstMapIterator.

	template<typename k, typename v>
	struct ConstMapRange
	{
		const std::map<k, v>* m;
		ConstMapIterator<k, v> begin() { return ConstMapIterator<k, v>{ m->begin() }; }
		ConstMapIterator<k, v> end() { return ConstMapIterator<k, v>{ m->end() }; }

	}; // End of struct ConstMapRange.


	template<typename T>
	struct VectorRange
	{
		std::vector<T>* v;
		auto begin() { return v->begin(); }
		auto end() { return v->end(); }

	}; // End of struct VectorRange.

	template<typename T>
	struct ConstVectorRange
	{
		const std::vector<T>* v;
		auto begin() { return v->begin(); }
		auto end() { return v->end(); }

	}; // End of struct VectorRange.


}; // End of namespace app.

