#include "CabLedges.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabLedges, Log, All);

namespace
{
	struct FKnown
	{
		TArray<FCabLedge> Ledges, Booths;
		TArray<FCabPlatform> Platforms;
	};

	const FKnown& Read()
	{
		static const FKnown Known = []
		{
			FKnown Made;
			FString Text;
			TSharedPtr<FJsonObject> Root;
			if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Grey/ledges.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root)
			{
				UE_LOG(LogCabLedges, Error, TEXT("Grey/ledges.json does not read, so no building has a drop-off place"));
				return Made;
			}
			auto Each = [&](const TCHAR* Kind, TFunctionRef<void(const FCabLedge&, const TArray<TSharedPtr<FJsonValue>>&)> Take)
			{
				const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
				if (!Root->TryGetArrayField(Kind, List)) { return; }
				for (const TSharedPtr<FJsonValue>& One : *List)
				{
					const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
					if (Row.Num() < 4) { continue; }
					const double Turn = FMath::DegreesToRadians(Row[3]->AsNumber());
					Take({ FVector(Row[0]->AsNumber(), Row[1]->AsNumber(), Row[2]->AsNumber()), FVector(FMath::Cos(Turn), FMath::Sin(Turn), 0), Row[3]->AsNumber() }, Row);
				}
			};
			for (const TCHAR* Kind : { TEXT("ledges"), TEXT("piers"), TEXT("booths") })
			{
				TArray<FCabLedge>& Into = FCString::Strcmp(Kind, TEXT("booths")) == 0 ? Made.Booths : Made.Ledges;
				Each(Kind, [&](const FCabLedge& Edge, const TArray<TSharedPtr<FJsonValue>>& Row)
				{
					FCabLedge& Its = Into.Add_GetRef(Edge);
					if (Row.Num() > 5) { Its.WalkM = Row[4]->AsNumber(); Its.Stop = Row[5]->AsString(); Its.bFloats = Row.Num() > 6 && Row[6]->AsNumber() != 0; }
					for (const TSharedPtr<FJsonValue>& Step : Row.Num() > 7 ? Row[7]->AsArray() : TArray<TSharedPtr<FJsonValue>>())
					{
						const TArray<TSharedPtr<FJsonValue>>& At = Step->AsArray();
						Its.Way.Add(FVector(At[0]->AsNumber(), At[1]->AsNumber(), At[2]->AsNumber()));
					}
				});
			}
			Each(TEXT("platforms"), [&](const FCabLedge& Edge, const TArray<TSharedPtr<FJsonValue>>& Row)
			{
				if (Row.Num() < 9) { return; }
				FCabPlatform& Its = Made.Platforms.Add_GetRef({ Edge, Row[4]->AsNumber(), Row[6]->AsString(), Row[7]->AsString(), Row[8]->AsString() });
				Its.Edge.WalkM = Row[5]->AsNumber();
			});
			return Made;
		}();
		return Known;
	}
}

const TArray<FCabLedge>& CabLedges::All() { return Read().Ledges; }
const TArray<FCabLedge>& CabLedges::Booths() { return Read().Booths; }
const TArray<FCabPlatform>& CabLedges::Platforms() { return Read().Platforms; }

const FCabLedge* CabLedges::OfStop(const FString& PlaceId)
{
	return PlaceId.IsEmpty() ? nullptr : All().FindByPredicate([&](const FCabLedge& One) { return One.Stop == PlaceId; });
}
