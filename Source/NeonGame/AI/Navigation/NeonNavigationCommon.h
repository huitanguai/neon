// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Detour/DetourLargeWorldCoordinates.h"
#include "HAL/PlatformMath.h"

//#include "NeonNavigationCommon.generated.h"

// 定义边缘标志位（第12位）
#define POLYFLAGS_EDGE_EXTRA_COST 0x0800 

namespace NeonNavigationCommon
{
	inline double dtRealSqrt(double x)
	{
		return sqrt(x);
	}

	/// Performs a vector addition. (@p v1 + @p v2)
	///  @param[out]	dest	The result vector. [(x, y, z)]
	///  @param[in]		v1		The base vector. [(x, y, z)]
	///  @param[in]		v2		The vector to add to @p v1. [(x, y, z)]
	inline void dtRealAdd(dtReal* dest, const dtReal* v1, const dtReal* v2)
	{
		dest[0] = v1[0] + v2[0];
		dest[1] = v1[1] + v2[1];
		dest[2] = v1[2] + v2[2];
	}

	/// Performs a vector subtraction. (@p v1 - @p v2)
	///  @param[out]	dest	The result vector. [(x, y, z)]
	///  @param[in]		v1		The base vector. [(x, y, z)]
	///  @param[in]		v2		The vector to subtract from @p v1. [(x, y, z)]
	inline void dtRealSub(dtReal* dest, const dtReal* v1, const dtReal* v2)
	{
		dest[0] = v1[0] - v2[0];
		dest[1] = v1[1] - v2[1];
		dest[2] = v1[2] - v2[2];
	}

	/// Performs a vector copy.
	///  @param[out]	dest	The result. [(x, y, z)]
	///  @param[in]		a		The vector to copy. [(x, y, z)]
	inline void dtRealCopy(dtReal* dest, const dtReal* a)
	{
		dest[0] = a[0];
		dest[1] = a[1];
		dest[2] = a[2];
	}

	/// Derives the square of the scalar length of the vector. (len * len)
	///  @param[in]		v The vector. [(x, y, z)]
	/// @return The square of the scalar length of the vector.
	inline dtReal dtRealLenSqr(const dtReal* v)
	{
		return v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
	}

	/// Derives the dot product of two vectors. (@p v1 . @p v2)
	///  @param[in]		v1	A Vector [(x, y, z)]
	///  @param[in]		v2	A vector [(x, y, z)]
	/// @return The dot product.
	inline dtReal dtRealdot(const dtReal* v1, const dtReal* v2)
	{
		return v1[0] * v2[0] + v1[1] * v2[1] + v1[2] * v2[2];
	}

	/// Performs a scaled vector addition. (@p v1 + (@p v2 * @p s))
	///  @param[out]	dest	The result vector. [(x, y, z)]
	///  @param[in]		v1		The base vector. [(x, y, z)]
	///  @param[in]		v2		The vector to scale and add to @p v1. [(x, y, z)]
	///  @param[in]		s		The amount to scale @p v2 by before adding to @p v1.
	inline void dtRealMad(dtReal* dest, const dtReal* v1, const dtReal* v2, const dtReal s)
	{
		dest[0] = v1[0] + v2[0] * s;
		dest[1] = v1[1] + v2[1] * s;
		dest[2] = v1[2] + v2[2] * s;
	}

	/// Calculates the square of the minimal distance from a point to a line segment.
	///  @param[in]		pt	The point to calculate distance from. [(x, y, z)]
	///  @param[in]		p	The start point of the line segment. [(x, y, z)]
	///  @param[in]		q	The end point of the line segment. [(x, y, z)]
	/// @return The square of the minimal distance from point @p pt to line segment @p p-@p q.
	/// @remarks This function is more efficient than computing the actual distance
	///          as it avoids the expensive square root operation. Useful for
	///          distance comparisons where only relative distances matter.
	/// @see dtVdot, dtVlenSqr
	dtReal dtRealDistancePtSegSqr(const dtReal* pt, const dtReal* p, const dtReal* q);
}