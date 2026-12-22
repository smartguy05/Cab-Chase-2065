#pragma once

#include "Templates/TypeHash.h"

// Repeatable chance for the rules. The same numbers always give the same answers.
namespace CabTest
{
	inline uint32 Hash(std::initializer_list<int32> Values)
	{
		uint32 Result = 0;
		for (const int32 Value : Values)
		{
			Result = UE::Private::MurmurFinalize32(Result * 31 + uint32(Value) + 0x9e3779b9u);
		}
		return Result;
	}

	// A series of numbers. The same start always gives the same series.
	struct FChance
	{
		uint32 State;

		explicit FChance(std::initializer_list<int32> Values) : State(Hash(Values)) {}

		// From 0 up to, but not including, 1.
		double Next()
		{
			State += 0x9e3779b9u;
			return UE::Private::MurmurFinalize32(State) / 4294967296.0;
		}

		double Between(double Low, double High) { return Low + (High - Low) * Next(); }
	};
}
