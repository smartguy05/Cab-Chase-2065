#pragma once

#include "CabVoices.h"

// What every voice is made with.
namespace CabVoiceTools
{
	constexpr double Tau = 2 * UE_DOUBLE_PI, Step = 1.0 / CabVoices::Rate;

	inline void Wrap(double& Phase, double Hz) { Phase += Hz * Step; Phase -= FMath::FloorToDouble(Phase); }
	// A filter that lets through what is slower than Hz
	inline double Keep(double Hz) { return 1 - FMath::Exp(-Tau * Hz * Step); }
	inline int16 Out16(double Sum) { return int16(FMath::Clamp(FMath::Tanh(Sum) * 26000, -32000.0, 32000.0)); }
}
