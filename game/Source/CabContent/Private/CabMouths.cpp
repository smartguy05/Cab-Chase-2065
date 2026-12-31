#include "CabMouths.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabMouths, Log, All);

const TArray<FCabMouth>& CabMouths::All()
{
	static const TArray<FCabMouth> Known = []
	{
		TArray<FCabMouth> Made;
		FString Text;
		TSharedPtr<FJsonObject> Root;
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Grey/garages.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root || !Root->TryGetArrayField(TEXT("garages"), List))
		{
			UE_LOG(LogCabMouths, Error, TEXT("Grey/garages.json does not read, so no building has a parking garage"));
			return Made;
		}
		for (const TSharedPtr<FJsonValue>& One : *List)
		{
			const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
			if (Row.Num() < 4) { continue; }
			const double Turn = FMath::DegreesToRadians(Row[3]->AsNumber());
			Made.Add({ FVector(Row[0]->AsNumber(), Row[1]->AsNumber(), Row[2]->AsNumber()), FVector(FMath::Cos(Turn), FMath::Sin(Turn), 0), Row[3]->AsNumber(), Row.Num() > 4 });
		}
		return Made;
	}();
	return Known;
}

const FCabMouth* CabMouths::Within(const FVector& Place, const FVector& RoomM)
{
	return All().FindByPredicate([&](const FCabMouth& One)
	{
		const FVector Off = Place - One.Place;
		const double In = -FVector::DotProduct(Off, One.Out);
		return One.bOpen && In > 0 && In < RoomM.Z && FMath::Abs(Off.Z) < RoomM.Y / 2 && FMath::Abs(FVector::DotProduct(Off, FVector(-One.Out.Y, One.Out.X, 0))) < RoomM.X / 2;
	});
}
