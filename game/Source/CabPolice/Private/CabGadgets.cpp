#include "CabGadgets.h"

#include "CabBuild.h"

TOptional<FCabGadget> FCabGadget::Read(const FCabContent& Content, const FString& Id)
{
	const FCabItem* Item = Content.Find(TEXT("accessories"), Id);
	if (!Item || Item->Text(TEXT("type")) != TEXT("active")) { return {}; }
	FCabGadget Made;
	Made.Id = Item->Id;
	Made.Name = Item->Text(TEXT("name"));
	Made.Uses = FMath::RoundToInt32(Item->Number(TEXT("uses")).Get(0));
	Made.RechargeS = Item->Number(TEXT("recharge_seconds")).Get(0);
	TArray<FString> Effects;
	Item->Text(TEXT("effects")).ParseIntoArray(Effects, TEXT(";"));
	for (const FString& One : Effects)
	{
		FString What, Value;
		if (One.TrimStartAndEnd().Split(TEXT(":"), &What, &Value)) { Made.Does.Add(What, FCString::Atod(*Value)); }
	}
	return Made;
}

TArray<FCabGadget> FCabGadget::Of(const FCabContent& Content, const FCabBuild& Build, const TArray<FCabGadget>& Before)
{
	TArray<FCabGadget> Out;
	for (const FString& Id : Build.Fitted)
	{
		TOptional<FCabGadget> One = Read(Content, Id);
		if (!One) { continue; }
		if (const FCabGadget* Was = Before.FindByPredicate([&](const FCabGadget& Old) { return Old.Id == One->Id; })) { One->Used = Was->Used; One->WaitS = Was->WaitS; }
		Out.Add(MoveTemp(*One));
	}
	return Out;
}
