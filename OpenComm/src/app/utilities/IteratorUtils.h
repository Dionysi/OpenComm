#pragma once
#include "types.h"

namespace app
{

	/* Value iterators for std::map. */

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
		ConstMapIterator<k, v> begin() { return ConstMapIterator<k, v>{ m->cbegin() }; }
		ConstMapIterator<k, v> end() { return ConstMapIterator<k, v>{ m->cend() }; }

	}; // End of struct ConstMapRange.


	/* Value iterators for std::map where value is std::unique_ptr. */

	template<class k, class v>
	struct MapUniquePtrIterator
	{
		using Base = typename std::map<k, std::unique_ptr<v>>::const_iterator;
		Base it;

		using iterator_category = std::forward_iterator_tag;
		using value_type = v;            // non-const per iterator_traits convention
		using difference_type = std::ptrdiff_t;
		using pointer = v*;
		using reference = v&;

		reference operator*()  const { return *it->second; }      // const v&
		pointer   operator->() const { return it->second.logs(); } // const v*
		MapUniquePtrIterator& operator++() { ++it; return *this; }
		MapUniquePtrIterator  operator++(int) { auto tmp = *this; ++it; return tmp; }

		friend bool operator==(const MapUniquePtrIterator& a, const MapUniquePtrIterator& b) { return a.it == b.it; }
		friend bool operator!=(const MapUniquePtrIterator& a, const MapUniquePtrIterator& b) { return a.it != b.it; }
	};

	template<class k, class v>
	struct MapUniquePtrRange
	{
		const std::map<k, std::unique_ptr<v>>* m{};
		MapUniquePtrIterator<k, v> begin() const { return { m->begin() }; }
		MapUniquePtrIterator<k, v> end()   const { return { m->end() }; }
	};


	template<class k, class v>
	struct ConstMapUniquePtrIterator 
	{
		using Base = typename std::map<k, std::unique_ptr<v>>::const_iterator;
		Base it;

		using iterator_category = std::forward_iterator_tag;
		using value_type = v;            // non-const per iterator_traits convention
		using difference_type = std::ptrdiff_t;
		using pointer = const v*;
		using reference = const v&;

		reference operator*()  const { return *it->second; }      // const v&
		pointer   operator->() const { return it->second.logs(); } // const v*
		ConstMapUniquePtrIterator& operator++() { ++it; return *this; }
		ConstMapUniquePtrIterator  operator++(int) { auto tmp = *this; ++it; return tmp; }

		friend bool operator==(const ConstMapUniquePtrIterator& a, const ConstMapUniquePtrIterator& b) { return a.it == b.it; }
		friend bool operator!=(const ConstMapUniquePtrIterator& a, const ConstMapUniquePtrIterator& b) { return a.it != b.it; }
	};

	template<class k, class v>
	struct ConstMapUniquePtrRange 
	{
		const std::map<k, std::unique_ptr<v>>* m;
		ConstMapUniquePtrIterator<k, v> begin() const { return { m->cbegin() }; }
		ConstMapUniquePtrIterator<k, v> end()   const { return { m->cend() }; }
	};


	/* Key-iterators for std::map. */

	template<class k, class v>
	struct ConstMapKeyIterator
	{
		using Base = typename std::map<k, v>::const_iterator; // note: const_iterator
		Base it;

		using iterator_category = std::forward_iterator_tag;
		using value_type = k;
		using difference_type = std::ptrdiff_t;
		using pointer = const k*;
		using reference = const k&;

		reference operator*()  const { return it->first; }
		pointer   operator->() const { return std::addressof(it->first); }

		ConstMapKeyIterator& operator++() { ++it; return *this; }
		ConstMapKeyIterator  operator++(int) { auto tmp = *this; ++it; return tmp; }

		friend bool operator==(const ConstMapKeyIterator& a, const ConstMapKeyIterator& b) { return a.it == b.it; }
		friend bool operator!=(const ConstMapKeyIterator& a, const ConstMapKeyIterator& b) { return a.it != b.it; }
	};

	// Range wrapper to iterate keys.
	template<class k, class v>
	struct ConstMapKeyRange 
	{
		const std::map<k, v>* m;
		ConstMapKeyIterator<k, v> begin() const { return { m->cbegin() }; } // construct from iterator, not pointer
		ConstMapKeyIterator<k, v> end()   const { return { m->cend() }; }
	};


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

