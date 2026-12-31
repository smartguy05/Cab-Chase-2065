#include "CabLedges.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabLedges, Log, All);

const TArray<FCabLedge>& CabLedges::All()
{
	static const TArray<FCabLedge> Known = []
	{
		TArray<FCabLedge> Made;
		FString Text;
		TSharedPtr<FJsonObject> Root;
		if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Grey/ledges.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root)
		{
			UE_LOG(LogCabLedges, Error, TEXT("Grey/ledges.json does not read, so no building has a drop-off place"));
			return Made;
		}
		for (const TCHAR* Kind : { TEXT("ledges"), TEXT("piers") })
		{
			const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
			if (!Root->TryGetArrayField(Kind, List)) { continue; }
			for (const TSharedPtr<FJsonValue>& One : *List)
			{
				const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
				if (Row.Num() < 4) { continue; }
				const double Turn = FMath::DegreesToRadians(Row[3]->AsNumber());
				FCabLedge& Its = Made.Add_GetRef({ FVector(Row[0]->AsNumber(), Row[1]->AsNumber(), Row[2]->AsNumber()), FVector(FMath::Cos(Turn), FMath::Sin(Turn), 0), Row[3]->AsNumber() });
				if (Row.Num() > 5) { Its.WalkM = Row[4]->AsNumber(); Its.Stop = Row[5]->AsString(); }
			}
		}
		return Made;
	}();
	return Known;
}

const FCabLedge* CabLedges::OfStop(const FString& PlaceId)
{
	return PlaceId.IsEmpty() ? nullptr : All().FindByPredicate([&](const FCabLedge& One) { return One.Stop == PlaceId; });
}
