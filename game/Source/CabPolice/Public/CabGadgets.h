#pragma once

#include "CabContent.h"

struct FCabBuild;

// One accessory with a button, as accessories.csv describes it, and how much of it is left. docs/gameplay/cabs-and-garage.md.
struct CABPOLICE_API FCabGadget
{
	FString Id, Name;
	int32 Uses = 0;       // For one job. 0 for no limit
	double RechargeS = 0;
	TMap<FString, double> Does;

	int32 Used = 0;
	double WaitS = 0;     // Until it is ready again

	bool Has(const TCHAR* Effect) const { return Does.Contains(Effect); }
	double Get(const TCHAR* Effect) const { return Does.FindRef(Effect); }
	bool IsReady() const { return WaitS <= 0 && (Uses <= 0 || Used < Uses); }
	// From 0 to 1, when it can be used again.
	double Share() const { return WaitS > 0 && RechargeS > 0 ? 1 - WaitS / RechargeS : IsReady() ? 1 : 0; }
	void Use() { ++Used; WaitS = RechargeS; }

	// Those of a cab, in the order of their buttons. Before keeps what was used of the ones that are still there.
	static TArray<FCabGadget> Of(const FCabContent& Content, const FCabBuild& Build, const TArray<FCabGadget>& Before = {});
	static TOptional<FCabGadget> Read(const FCabContent& Content, const FString& Id);
};
