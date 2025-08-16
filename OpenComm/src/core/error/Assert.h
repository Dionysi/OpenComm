#pragma once
#include <assert.h>
#include "core/error/Message.h"

// Microsoft visual studio compiler.
#if defined(_MSC_VER) 
#define DEBUG_BREAK() __debugbreak()
// GCC and Clang compilers.
#elif defined(__GNUC__) || defined(__clang__)
#define DEBUG_BREAK() __builtin_trap()
// No implementation found.
#else
#error "DEBUG_BREAK() not implemented for this compiler"
#endif
	

// Assertion checks only in debug mode.
#if defined(_DEBUG)
#define ASSERT_DEBUG(expr)\
	if (expr) {} \
	else \
	{\
		core::DisplayWarning("Assertion Failed", "%s \n%s @ line: %d", #expr);\
		DEBUG_BREAK();\
	}
#else
// Evaluates to nothing.
#define ASSERT_DEBUG(expr)
#endif


// Assertion checks in debug and release mode.
#if defined(NDEBUG) || defined(_DEBUG)
#define ASSERT_RELEASE(expr)\
	if (expr) {} \
	else \
	{\
		core::DisplayWarning("Assertion Failed", "%s \n%s @ line: %d", #expr);\
		DEBUG_BREAK();\
	}
#else
// Evaluates to nothing.
#define ASSERT_RELEASE(expr)
#endif



#define STATIC_ASSERT(expr) static_assert(expr)