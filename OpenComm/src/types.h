#pragma once
#include <cstdint>
#include <string>
#include <memory>

/* Default types. */

typedef int8_t int8;
typedef int16_t int16;
typedef int32_t int32;
typedef int64_t int64;

typedef uint8_t uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef uint64_t uint64;

typedef float float32;
typedef double float64;

typedef std::string string;


/* Rational implementation. */

/*
* Represents a rational value.
* Rational = num / den.
*/
struct Rational
{
	int32 num;
	int32 den;
};

static Rational operator+(const Rational& a, const Rational& b)
{
	// Check if equal denominator. 
	if (a.den == b.den)
		return
	{
		a.num + b.num,
		a.den
	};
	else
		return
	{
		a.num * b.den + b.num * a.den,  // num
		a.den * b.den					// den
	};

};

static Rational operator-(const Rational& a, const Rational& b)
{
	// Check if equal denominator. 
	if (a.den == b.den)
		return
	{
		a.num - b.num,
		a.den
	};
	else
		return
	{
		a.num * b.den - b.num * a.den,  // num
		a.den * b.den					// den
	};

};

static Rational operator*(const Rational& a, const Rational& b)
{
	return
	{
		a.num * b.num,
		a.den * b.den
	};
};

static Rational operator/(const Rational& a, const Rational& b)
{
	return
	{
		a.num * b.den,
		a.den * b.num
	};
};


static Rational operator+(const Rational& a, const int& i)
{
	Rational b = { i , 1 };

	// Check if equal denominator. 
	if (a.den == b.den)
		return
	{
		a.num + b.num,
		a.den
	};
	else
		return
	{
		a.num * b.den + b.num * a.den,  // num
		a.den * b.den					// den
	};

};

static Rational operator-(const Rational& a, const int& i)
{
	Rational b = { i , 1 };

	// Check if equal denominator. 
	if (a.den == b.den)
		return
	{
		a.num - b.num,
		a.den
	};
	else
		return
	{
		a.num * b.den - b.num * a.den,  // num
		a.den * b.den					// den
	};

};

static Rational operator*(const Rational& a, const int& i)
{
	return
	{
		a.num * i,
		a.den
	};
};

static Rational operator/(const Rational& a, const int& i)
{
	return
	{
		a.num,
		a.den * i
	};
};

static Rational operator+(const int& i, const Rational& b)
{
	Rational a = { i , 1 };

	// Check if equal denominator. 
	if (a.den == b.den)
		return
	{
		a.num + b.num,
		a.den
	};
	else
		return
	{
		a.num * b.den + b.num * a.den,  // num
		a.den * b.den					// den
	};


};

static Rational operator-(const int& i, const Rational& b)
{
	Rational a = { i , 1 };

	// Check if equal denominator. 
	if (a.den == b.den)
		return
	{
		a.num - b.num,
		a.den
	};
	else
		return
	{
		a.num * b.den - b.num * a.den,  // num
		a.den * b.den					// den
	};

};

static Rational operator*(const int& i, const Rational& b)
{
	return
	{
		b.num * i,
		b.den
	};
};

static Rational operator/(const int& i, const Rational& b)
{
	return
	{
		i * b.den,
		b.num
	};
};


static bool operator>(const Rational& a, const Rational& b)
{
	return (a.num * b.den) > (b.num * a.den);
}

static bool operator<(const Rational& a, const Rational& b)
{
	return (a.num * b.den) < (b.num * a.den);
}

static bool operator==(const Rational& a, const Rational& b)
{
	return (a.num * b.den) == (b.num * a.den);
}