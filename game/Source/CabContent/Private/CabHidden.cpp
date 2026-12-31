#include "CabHidden.h"

#include "CabContent.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabHidden, Log, All);

const TArray<FCabHidden>& CabHidden::All()
{
	static const TArray<FCabHidden> Known = []
	{
		TArray<FCabHidden> Made;
		FString Text;
		TSharedPtr<FJsonObject> Root;
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Grey/finds.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root || !Root->TryGetArrayField(TEXT("finds"), List))
		{
			UE_LOG(LogCabHidden, Error, TEXT("Grey/finds.json does not read, so only the murals can be found"));
			return Made;
		}
		for (const TSharedPtr<FJsonValue>& One : *List)
		{
			const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
			const FCabItem* Item = Row.Num() == 5 ? FCabContent::Current()->Find(TEXT("map/places/places"), Row[0]->AsString()) : nullptr;
			if (!Item) { continue; }
			const double Turn = FMath::DegreesToRadians(Row[4]->AsNumber());
			Made.Add({ Item->Id, Item->Text(TEXT("set")), FVector(Row[1]->AsNumber(), Row[2]->AsNumber(), Row[3]->AsNumber()), FVector(FMath::Cos(Turn), FMath::Sin(Turn), 0), Row[4]->AsNumber() });
		}
		return Made;
	}();
	return Known;
}
