#include "CabCity.h"

#include "CabContent.h"
#include "CabDrones.h"
#include "CabDust.h"
#include "CabBooths.h"
#include "CabGaps.h"
#include "CabGates.h"
#include "CabGlows.h"
#include "CabEdgeWall.h"
#include "CabHarbor.h"
#include "CabDens.h"
#include "CabDoors.h"
#include "CabLifts.h"
#include "CabCrowds.h"
#include "CabHides.h"
#include "CabFacing.h"
#include "CabLandmarks.h"
#include "CabSights.h"
#include "CabRooms.h"
#include "CabWashing.h"
#include "CabTube.h"
#include "CabLedgeActor.h"
#include "CabPlaceSounds.h"
#include "CabStrollers.h"
#include "CabSigns.h"
#include "CabTrafficActors.h"
#include "CabTrams.h"
#include "CabUnits.h"
#include "Dom/JsonObject.h"
#include "Components/StaticMeshComponent.h"
#include "PipelineStateCache.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabCity, Log, All);

int32 UCabCity::PicturesLeft() { return static_cast<int32>(PipelineStateCache::NumActivePrecacheRequests()); }

UCabCity* UCabCity::Of(const UObject* Anything)
{
	const UWorld* World = Anything ? Anything->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UCabCity>() : nullptr;
}

bool UCabCity::Open(FString& OutProblem)
{
	if (bOpen) { return true; }
	if (!FCabRouteNetwork::Read(*FCabContent::Current(), Routes, OutProblem)) { return false; }
	bOpen = true;
	const double ClearM = FCabContent::Current()->Tuning(TEXT("gps.clear_m")).Get(0);
	Routes.SetAir([Weak = TWeakObjectPtr<const UWorld>(GetWorld()), ClearM](const FVector& From, const FVector& To)
	{
		// Buildings only. Whatever moves will be somewhere else by then
		return !Weak.IsValid() || !Weak->SweepTestByObjectType(CabUnits::ToUnreal(From), CabUnits::ToUnreal(To), FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(ClearM * CabUnits::CmPerM));
	});
	Moving = GetWorld()->SpawnActor<ACabTraffic>();
	Ships = GetWorld()->SpawnActor<ACabGiants>();
	Rail = GetWorld()->SpawnActor<ACabTrains>();
	Trolleys = GetWorld()->SpawnActor<ACabTrams>();
	Markers = GetWorld()->SpawnActor<ACabLaneMarkers>();
	FString Problem;
	// The city can be flown in without them, so a problem with one does not stop the rest
	if (!Moving->Start(Problem)) { UE_LOG(LogCabCity, Error, TEXT("There is no traffic: %s"), *Problem); }
	if (!Ships->Start(Problem)) { UE_LOG(LogCabCity, Error, TEXT("There are no giants: %s"), *Problem); }
	if (!Rail->Start(Problem)) { UE_LOG(LogCabCity, Error, TEXT("There are no trains: %s"), *Problem); }
	if (!Trolleys->Start(Problem)) { UE_LOG(LogCabCity, Error, TEXT("There are no trams: %s"), *Problem); }
	Harbor = GetWorld()->SpawnActor<ACabHarbor>();
	if (!Harbor->Start(Problem)) { UE_LOG(LogCabCity, Error, TEXT("There are no airships: %s"), *Problem); }
	Couriers = GetWorld()->SpawnActor<ACabDrones>();
	if (!Couriers->Start(*Ships, Problem)) { UE_LOG(LogCabCity, Error, TEXT("There are no delivery drones: %s"), *Problem); }
	Around = GetWorld()->SpawnActor<ACabEdgeWall>();
	Around->Build();
	Markers->Build(Routes);
	GetWorld()->SpawnActor<ACabSigns>()->Build(Routes);
	GetWorld()->SpawnActor<ACabGates>()->Build(Routes);
	ACabLedges* Ledges = GetWorld()->SpawnActor<ACabLedges>();
	Ledges->Build(Routes);
	Walkers = GetWorld()->SpawnActor<ACabStrollers>();
	Walkers->Build(*Ledges);
	Painters = GetWorld()->SpawnActor<ACabBooths>();
	Painters->Build();
	GetWorld()->SpawnActor<ACabDust>();
	GetWorld()->SpawnActor<ACabPlaceSounds>()->Build();
	Lights = GetWorld()->SpawnActor<ACabGlows>();
	Lights->Build();
	Sights = GetWorld()->SpawnActor<ACabLandmarks>();
	Sights->Build();
	FString Words;
	TSharedPtr<FJsonObject> Alleys, Rooms, Shelters;
	if (FFileHelper::LoadFileToString(Words, *(FPaths::ProjectDir() / TEXT("Grey/hides.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Words), Shelters) && Shelters)
	{
		GetWorld()->SpawnActor<ACabHides>()->Build(*Shelters);
		GetWorld()->SpawnActor<ACabCrowds>()->Build(*Shelters);
		GetWorld()->SpawnActor<ACabRooms>()->Build(*Shelters);
		Hidden = GetWorld()->SpawnActor<ACabDens>();
		Hidden->Build(*Shelters);
		auto Row = [](const TSharedPtr<FJsonValue>& Value) { TArray<double> Out; for (const TSharedPtr<FJsonValue>& V : Value->AsArray()) { Out.Add(V->AsNumber()); } return Out; };
		for (const auto& One : Shelters->GetObjectField(TEXT("places"))->Values)
		{
			const TArray<double> At = Row(One.Value);
			HideSpots.Add(FString(*One.Key)).Place = FVector(At[0], At[1], At[2]);
		}
		for (const auto& One : Shelters->GetObjectField(TEXT("inside"))->Values)
		{
			const TArray<double> In = Row(One.Value);
			FCabHideSpot& Its = HideSpots.FindOrAdd(FString(*One.Key));
			Its.Middle = FVector(In[0], In[1], In[2]), Its.Half = FVector(In[3], In[4], In[5]), Its.Yaw = In[6];
		}
	}
	else { UE_LOG(LogCabCity, Error, TEXT("The hiding places have no shape: Grey/hides.json is missing")); }
	if (FFileHelper::LoadFileToString(Words, *(FPaths::ProjectDir() / TEXT("Grey/rooms.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Words), Rooms) && Rooms) { GetWorld()->SpawnActor<ACabRooms>()->Build(*Rooms); }
	else { UE_LOG(LogCabCity, Error, TEXT("No alley goes through a room: Grey/rooms.json is missing")); }
	Gateways = GetWorld()->SpawnActor<ACabDoors>();
	Washing = GetWorld()->SpawnActor<ACabWashing>();
	if (FFileHelper::LoadFileToString(Words, *(FPaths::ProjectDir() / TEXT("Grey/alleys.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Words), Alleys) && Alleys)
	{
		// The hedges of the maze stand still like the frames of the slots
		TArray<TSharedPtr<FJsonValue>> Still = Alleys->GetArrayField(TEXT("models"));
		if (Rooms) { Still.Append(Rooms->GetArrayField(TEXT("models"))); }
		// So do the fronts of the side streets
		TSharedPtr<FJsonObject> Streets;
		if (FFileHelper::LoadFileToString(Words, *(FPaths::ProjectDir() / TEXT("Grey/streets.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Words), Streets) && Streets)
		{
			Still.Append(Streets->GetArrayField(TEXT("models")));
			Alleys->SetArrayField(TEXT("solid"), Streets->GetArrayField(TEXT("solid")));
			GetWorld()->SpawnActor<ACabRooms>()->Build(*Streets); // The people of the market
			Statues = GetWorld()->SpawnActor<ACabSights>();
			Statues->Build(*Streets);
			Hoists = GetWorld()->SpawnActor<ACabLifts>();
			Hoists->Build(*Streets);
			for (const TSharedPtr<FJsonValue>& One : Rooms ? Rooms->GetArrayField(TEXT("rooms")) : TArray<TSharedPtr<FJsonValue>>())
			{
				const TSharedPtr<FJsonObject>& Its = One->AsObject();
				const TArray<TSharedPtr<FJsonValue>>& At = Its->GetArrayField(TEXT("at"));
				Statues->Remember(Its->GetStringField(TEXT("model")), CabFacing(FVector(At[0]->AsNumber(), At[1]->AsNumber(), At[2]->AsNumber()), At[3]->AsNumber(), At[4]->AsNumber()));
			}
		}
		else { UE_LOG(LogCabCity, Error, TEXT("The side streets have no fronts: Grey/streets.json is missing")); }
		Alleys->SetArrayField(TEXT("models"), Still);
		Gateways->Build(*Alleys);
		Washing->Build(*Alleys);
	}
	else { UE_LOG(LogCabCity, Error, TEXT("The alleys have no doors: Grey/alleys.json is missing")); }
	const TSharedRef<const FCabContent> Data = FCabContent::Current();
	TubeSmoothM = Data->Tuning(TEXT("tubes.smooth_m")).Get(0);
	TubeNearM = Data->Tuning(TEXT("tubes.near_m")).Get(0);
	TubeClearM = Data->Tuning(TEXT("tubes.clear_m")).Get(0);
	TubeAboveM = Data->Tuning(TEXT("tubes.above_m")).Get(0);
	TubeFunnelM = Data->Tuning(TEXT("tubes.funnel_m")).Get(0);
	TubeLipM = Data->Tuning(TEXT("tubes.lip_m")).Get(0);
	auto Built = [&](const FString& Id, double ShortM, bool bChute)
	{
		const int32 Line = Routes.Lines().IndexOfByPredicate([&](const FCabRouteLine& One) { return One.Id == Id; });
		if (Line != INDEX_NONE) { Tubes.Add({ Line, Routes.Lines()[Line].Path.LengthM() - ShortM, bChute }); }
	};
	if (const TSharedPtr<FJsonValue> Chutes = Data->Value(TEXT("tuning"), TEXT("map.chutes")); Chutes && Chutes->Type == EJson::Array)
	{
		for (const TSharedPtr<FJsonValue>& One : Chutes->AsArray()) { Built(One->AsString(), 0, true); }
	}
	const TSharedPtr<FJsonObject>* Pipes = nullptr;
	if (const TSharedPtr<FJsonValue> All = Data->Value(TEXT("tuning"), TEXT("tubes.pipes")); All && All->TryGetObject(Pipes))
	{
		for (const auto& One : (*Pipes)->Values) { Built(FString(One.Key), One.Value->AsNumber(), false); }
	}
	const FString Mail = Data->TuningText(TEXT("tubes.mail.in")).Get(FString()).TrimQuotes(), Linen = Data->TuningText(TEXT("tubes.linen.in")).Get(FString()).TrimQuotes();
	for (FTube& One : Tubes)
	{
		if (!One.bChute)
		{
			const FVector Mouth = Routes.Lines()[One.Line].Path.Places[0];
			One.bUnderChute = Tubes.ContainsByPredicate([&](const FTube& Its) { return Its.bChute && FVector::Dist(Routes.Lines()[Its.Line].Path.Places.Last(), Mouth) < 1; });
			One.bMail = Routes.Lines()[One.Line].Id == Mail;
			One.bLinen = Routes.Lines()[One.Line].Id == Linen;
			auto Of = [&](const TCHAR* What) { return Data->Tuning(FString::Printf(TEXT("tubes.%s.%s"), What, *Routes.Lines()[One.Line].Id)).Get(0); };
			One.FunnelM = Of(TEXT("funnels"));
			One.BlowsMs = Of(TEXT("blows"));
			One.FirstM = Data->Tuning(TEXT("tubes.mouths.") + Routes.Lines()[One.Line].Id).Get(0);
			continue;
		}
		const FVector Start = Routes.Lines()[One.Line].Path.Places[0], End = Routes.Lines()[One.Line].Path.Places.Last();
		One.Leaves = FVector(End.X - Start.X, End.Y - Start.Y, 0).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
		One.bStops = !Tubes.ContainsByPredicate([&](const FTube& Its) { return !Its.bChute && FVector::Dist(Routes.Lines()[Its.Line].Path.Places[0], End) < 1; });
		// Where no pipe begins, it looks into the alley that leads away. Straight on there may be a wall
		for (const FCabRouteLine& Its : Routes.Lines())
		{
			if (!One.bStops || Its.Id == Routes.Lines()[One.Line].Id) { continue; }
			const bool bFrom = FVector::Dist(Its.Path.Places[0], End) < 1;
			if (!bFrom && FVector::Dist(Its.Path.Places.Last(), End) > 1) { continue; }
			constexpr double LooksM = 30;
			const FVector To = Its.Path.At(bFrom ? LooksM : Its.Path.LengthM() - LooksM) - End;
			One.Leaves = FVector(To.X, To.Y, 0).GetSafeNormal(UE_SMALL_NUMBER, One.Leaves);
			break;
		}
	}
	UE_LOG(LogCabCity, Display, TEXT("The city is open: %d lines, %d giants, %d trains of %d cars, %d lane lights, %d lights far away"), Routes.Lines().Num(), Ships->Count(), Rail->Count(), Rail->Cars(), Markers->Count(), Markers->InStreams());
	return true;
}

TArray<TPair<FString, FVector>> UCabCity::GapMarks() const
{
	TArray<TPair<FString, FVector>> Out;
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const TSharedPtr<FJsonValue> All = Content->Value(TEXT("tuning"), TEXT("gaps.those"));
	const TSharedPtr<FJsonObject>* Those = nullptr;
	if (!All || !All->TryGetObject(Those)) { return Out; }
	for (const auto& One : (*Those)->Values)
	{
		const FString Id(One.Key), Kind = CabGaps::Word(*Content, Id, TEXT("kind"));
		TOptional<FVector> At;
		if (Kind == TEXT("slot") && Sights) { At = Sights->MiddleOf(CabGaps::Word(*Content, Id, TEXT("model")), Content->TuningList(TEXT("gaps.those.") + Id + TEXT(".opening_m"))); }
		if (Kind == TEXT("slot") && Statues && !At) { At = Statues->MiddleOf(CabGaps::Word(*Content, Id, TEXT("model")), Content->TuningList(TEXT("gaps.those.") + Id + TEXT(".opening_m"))); }
		else if (Kind == TEXT("spokes") && Statues) { At = Statues->WheelMark(); }
		else if (Kind == TEXT("wheel") && Lights) { At = Lights->WheelMark(); }
		else if (Kind == TEXT("posts"))
		{
			if (const UStaticMeshComponent* Row = PostsOf(CabGaps::Word(*Content, Id, TEXT("model")))) { At = CabUnits::ToMetres(Row->Bounds.Origin); }
		}
		else if (Kind == TEXT("doors") && Gateways) { At = Gateways->MiddleOf(CabGaps::Word(*Content, Id, TEXT("route"))); }
		else if (Kind == TEXT("trams") && Trolleys) { At = Trolleys->WaitingPlace(); }
		else if (Kind == TEXT("into"))
		{
			// Over the hole where the first way begins. Inside of it nobody would see the mark
			const FString First = CabGaps::Word(*Content, Id, TEXT("from"));
			if (const FCabRouteLine* Line = Routes.Lines().FindByPredicate([&](const FCabRouteLine& Its) { return Its.Id == First; })) { At = Line->Path.Places[0] + FVector(0, 0, Content->Tuning(TEXT("map.chute_above_m")).Get(0)); }
		}
		else if (Kind == TEXT("way"))
		{
			const FString Way = CabGaps::Word(*Content, Id, TEXT("route"));
			const FCabRouteLine* Line = Routes.Lines().FindByPredicate([&](const FCabRouteLine& Its) { return Its.Id == Way; });
			if (!Line) { continue; }
			const double LongM = Line->Path.LengthM(), InM = Content->Tuning(TEXT("gaps.mark_in_m")).Get(0);
			Out.Emplace(Id, Line->Path.At(FMath::Min(InM, LongM / 2)));
			At = Line->Path.At(FMath::Max(LongM - InM, LongM / 2));
		}
		if (At) { Out.Emplace(Id, *At); }
	}
	return Out;
}

bool UCabCity::TubeAt(const FVector& PlaceM, double Ms, bool bOnNose, FCabTube& Out) const
{
	for (const FTube& One : Tubes)
	{
		const FCabPath& Path = Routes.Lines()[One.Line].Path;
		const FVector Start = Path.Places[0], End = Path.Places.Last();
		Out = FCabTube();
		Out.bChute = One.bChute;
		if (One.bChute)
		{
			// Level with the cab, also above the opening
			const double Above = PlaceM.Z - Start.Z;
			if (Above > TubeAboveM || PlaceM.Z < End.Z + (One.bStops ? 1 : -15)) { continue; }
			Out.Way = (End - Start).GetSafeNormal();
			Out.AlongM = Above / Out.Way.Z;
			Out.Middle = Start + Out.Way * FMath::Max(0.0, Out.AlongM);
			Out.LeftM = Path.LengthM() - Out.AlongM;
			// Level and below the opening: beside the chute, unless it is between the walls
			const bool bBetween = (One.bStops || Out.LeftM > TubeLipM) && FVector::DistSquaredXY(Out.Middle, PlaceM) < FMath::Square(Routes.Lines()[One.Line].WidthM / 2);
			if (FVector::DistSquaredXY(Out.Middle, PlaceM) > 60 * 60 || (!bOnNose && Above < -3 && !bBetween)) { continue; }
			Out.Out = One.Leaves;
			Out.bStops = One.bStops;
			Out.FreeM = Sights ? Sights->FreeBelow(PlaceM, Ms) : UE_DOUBLE_BIG_NUMBER;
			return true;
		}
		double Along = 0;
		// A narrow one has a funnel, and reaches out further before it
		const double Before = One.FunnelM > 0 ? TubeFunnelM : TubeClearM;
		const double Away = bOnNose ? UE_DOUBLE_BIG_NUMBER : Path.Nearest(PlaceM, Along);
		if (Away > FMath::Max(TubeNearM, Before) || Along >= One.LongM + TubeClearM) { continue; }
		if (Along <= 0) { Along = FVector::DotProduct(PlaceM - Start, (Path.Places[1] - Start).GetSafeNormal()); }
		if (Along < One.FirstM - Before) { continue; }
		// Beside the pipe is not in it. Under a chute its first metres are open
		constexpr double OpenM = 11, EdgeM = 0.5;
		FVector Way;
		const FVector Off = PlaceM - Path.At(FMath::Max(0.0, Along), &Way) - Way * FMath::Min(0.0, Along);
		const FVector Side = FVector(Way.Y, -Way.X, 0).GetSafeNormal();
		const double Beside = FVector::DotProduct(Off, Side), Over = (Off - Side * Beside).Size();
		const FCabRouteLine& Its = Routes.Lines()[One.Line];
		const double More = EdgeM + One.FunnelM * FMath::Clamp((One.FirstM - Along) / FMath::Max(1.0, TubeClearM), 0.0, 1.0);
		if (Along > (One.bUnderChute ? OpenM : 0) && FMath::Square(Beside / (Its.WidthM / 2 + More)) + FMath::Square(Over / (Its.HeightM / 2 + More)) > 1) { continue; }
		// Between two places on it, so that the bends are round
		const double Mid = FMath::Max(0.0, Along);
		const FVector Behind = Path.At(FMath::Max(0.0, Mid - TubeSmoothM)), After = Path.At(Mid + TubeSmoothM);
		Out.Middle = (Behind + After) / 2 + Way * FMath::Min(0.0, Along);
		Out.Way = (After - Behind).GetSafeNormal();
		Out.AlongM = Along - One.FirstM;
		Out.LeftM = FMath::Max(0.0, One.LongM - Along);
		Out.bUnderChute = One.bUnderChute;
		Out.bMail = One.bMail;
		Out.bLinen = One.bLinen;
		Out.bFunnel = One.FunnelM > 0;
		Out.BlowsMs = One.BlowsMs;
		double At = 0;
		for (int32 i = 1; i + 1 < Path.Places.Num(); ++i)
		{
			const FVector In = Path.Places[i] - Path.Places[i - 1], On = Path.Places[i + 1] - Path.Places[i];
			At += In.Size();
			constexpr double SharpCos = 0.9; // 26 degrees
			if (FVector::DotProduct(In.GetSafeNormal(), On.GetSafeNormal()) < SharpCos) { Out.BendM = FMath::Min(Out.BendM, FMath::Max(0.0, FMath::Abs(At - Along) - TubeSmoothM)); }
		}
		return true;
	}
	return false;
}

bool UCabCity::MeetsPipe(const FVector& FromM, const FVector& ToM, double HalfM) const
{
	for (const FTube& One : Tubes)
	{
		const FCabRouteLine& Its = Routes.Lines()[One.Line];
		const double Near = Its.WidthM / 2 + 1 + HalfM;
		if (One.bChute || !FMath::LineBoxIntersection(FBox(Its.Path.Places).ExpandBy(Near), FromM, ToM, ToM - FromM)) { continue; }
		const int32 Steps = FMath::CeilToInt32(FVector::Dist(FromM, ToM) / Near) + 1;
		for (int32 i = 0; i <= Steps; ++i)
		{
			double Along = 0;
			if (Its.Path.Nearest(FMath::Lerp(FromM, ToM, double(i) / Steps), Along) < Near && Along < One.LongM && Along >= One.FirstM) { return true; }
		}
	}
	return false;
}

const UStaticMeshComponent* UCabCity::PostsOf(const FString& Model) const
{
	if (Posts.IsValid()) { return Posts.Get(); }
	const FString Called = TEXT("SM_") + Model;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		TInlineComponentArray<UStaticMeshComponent*> Parts(*It);
		UStaticMeshComponent** Found = Parts.FindByPredicate([&](const UStaticMeshComponent* One) { return One->GetStaticMesh() && One->GetStaticMesh()->GetName() == Called; });
		if (Found) { Posts = *Found; return *Found; }
	}
	return nullptr;
}

TArray<FString> UCabCity::GapsPassed(const FVector& FromM, const FVector& ToM, double Kmh, double Leaned, CabGaps::FRuns& Runs) const
{
	TArray<FString> Out;
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const TSharedPtr<FJsonValue> All = Content->Value(TEXT("tuning"), TEXT("gaps.those"));
	const TSharedPtr<FJsonObject>* Those = nullptr;
	// Nobody flies this far in a frame, so somebody was put there
	if (!All || !All->TryGetObject(Those) || FVector::Dist(FromM, ToM) > 20)
	{
		Runs.Reset();
		return Out;
	}
	// Whoever creeps through dares nothing. Between trams, it is they who are quick
	const bool bQuick = Kmh >= Content->Tuning(TEXT("gaps.from_kmh")).Get(0);
	for (const auto& One : (*Those)->Values)
	{
		const FString Id(One.Key), Its = TEXT("gaps.those.") + Id + TEXT("."), Kind = CabGaps::Word(*Content, Id, TEXT("kind"));
		if (Kind == TEXT("into"))
		{
			const FString First = CabGaps::Word(*Content, Id, TEXT("from")), Second = CabGaps::Word(*Content, Id, TEXT("route"));
			const FCabLaneSpot Spot = Routes.Nearest(ToM, [&](int32 Line) { return Routes.Lines()[Line].Id == First || Routes.Lines()[Line].Id == Second; }, 30);
			CabGaps::FRun& Run = Runs.FindOrAdd(Id);
			const FCabRouteLine* Line = Spot.IsSet() ? &Routes.Lines()[Spot.Line] : nullptr;
			if (!Line || FVector::Dist(ToM, Line->Path.At(Spot.AlongM)) > Line->WidthM / 2 + 3) { Run.Leave(); continue; }
			const double EachM = Content->Tuning(Its + TEXT("each_m")).Get(1);
			const bool bSecond = Line->Id == Second;
			if (Run.Step(CabGaps::Joined(bSecond, Spot.AlongM, Line->Path.LengthM(), EachM), EachM * 2, 1, bQuick) && bSecond) { Out.Add(Id); }
			continue;
		}
		if (Kind == TEXT("way"))
		{
			const FString Way = CabGaps::Word(*Content, Id, TEXT("route"));
			const FCabLaneSpot Spot = Routes.Nearest(ToM, [&](int32 Line) { return Routes.Lines()[Line].Id == Way; }, 40);
			CabGaps::FRun& Run = Runs.FindOrAdd(Id);
			// Streets are often taller than the way that is drawn in them
			const FVector Off = Spot.IsSet() ? ToM - Routes.Lines()[Spot.Line].Path.At(Spot.AlongM) : FVector::ZeroVector;
			if (!Spot.IsSet() || Off.Size2D() > Routes.Lines()[Spot.Line].WidthM / 2 + 2 || FMath::Abs(Off.Z) > Content->Tuning(Its + TEXT("high_m")).Get(Content->Tuning(TEXT("gaps.way_high_m")).Get(0))
				// Without touching any washing, where that is the point of it
				|| (Content->Tuning(Its + TEXT("untouched")).Get(0) > 0 && Washing && Washing->IsTouched(ToM))) { Run.Leave(); }
			else if (Run.Step(Spot.AlongM, Routes.Lines()[Spot.Line].Path.LengthM(), Content->Tuning(TEXT("gaps.way_share")).Get(1), Kmh >= Content->Tuning(Its + TEXT("from_kmh")).Get(0))) { Out.Add(Id); }
			continue;
		}
		if (Kind == TEXT("posts"))
		{
			CabGaps::FWeave& Weave = Runs.FindOrAdd(Id).Weave;
			const UStaticMeshComponent* Row = PostsOf(CabGaps::Word(*Content, Id, TEXT("model")));
			if (!Row || Kmh < Content->Tuning(Its + TEXT("from_kmh")).Get(0)) { Weave.Leave(); continue; }
			// The row stands along its own X
			const FVector A = Row->GetComponentTransform().InverseTransformPosition(CabUnits::ToUnreal(FromM)) / CabUnits::CmPerM, B = Row->GetComponentTransform().InverseTransformPosition(CabUnits::ToUnreal(ToM)) / CabUnits::CmPerM;
			if ((A.Y < 0) == (B.Y < 0)) { continue; }
			const FVector At = FMath::Lerp(A, B, A.Y / (A.Y - B.Y));
			const double EachM = Content->Tuning(Its + TEXT("each_m")).Get(1);
			const int32 Count = FMath::RoundToInt32(Content->Tuning(Its + TEXT("posts")).Get(0)), Opening = FMath::FloorToInt32(At.X / EachM + (Count - 1) / 2.0);
			if (At.Z < 0 || At.Z > Content->Tuning(Its + TEXT("high_m")).Get(0) || Opening < 0 || Opening > Count - 2) { Weave.Leave(); continue; }
			if (Weave.Step(Opening, B.Y > 0, Count - 1, FMath::RoundToInt32(Content->Tuning(Its + TEXT("ends")).Get(0)), FMath::RoundToInt32(Content->Tuning(Its + TEXT("skip")).Get(0)))) { Out.Add(Id); }
			continue;
		}
		if (Kind == TEXT("doors"))
		{
			// In at one and out at the other, before they shut
			int64 Turn = 0;
			const int32 Door = Gateways ? Gateways->Through(CabGaps::Word(*Content, Id, TEXT("route")), FromM, ToM, Turn) : INDEX_NONE;
			if (Door == INDEX_NONE) { continue; }
			CabGaps::FRun& Run = Runs.FindOrAdd(Id);
			if (bQuick && Run.Door != INDEX_NONE && Run.Door != Door && Run.Turn == Turn) { Out.Add(Id); }
			Run.Door = Door, Run.Turn = Turn;
			continue;
		}
		const FString Model = CabGaps::Word(*Content, Id, TEXT("model"));
		const TArray<double> Slot = Content->TuningList(Its + TEXT("opening_m"));
		const bool bDone = Kind == TEXT("slot") ? bQuick && Leaned >= Content->Tuning(Its + TEXT("leaned")).Get(0) && ((Sights && Sights->Through(Model, FromM, ToM, Slot)) || (Statues && Statues->Through(Model, FromM, ToM, Slot)))
			: Kind == TEXT("spokes") ? bQuick && Statues && Statues->ThroughWheel(FromM, ToM, Content->Tuning(Its + TEXT("clear_m")).Get(1))
			: Kind == TEXT("wheel") ? bQuick && Lights && Lights->ThroughWheel(FromM, ToM, Content->Tuning(Its + TEXT("clear_m")).Get(1))
			: Kind == TEXT("trams") && Trolleys && Trolleys->IsBetween(ToM);
		if (bDone) { Out.Add(Id); }
	}
	return Out;
}

void UCabCity::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bOpen) { return; }
	ClockS += DeltaSeconds;
	if (Ships) { QUICK_SCOPE_CYCLE_COUNTER(STAT_CabGiants); Ships->Fly(ClockS); }
	if (Ships && Couriers) { QUICK_SCOPE_CYCLE_COUNTER(STAT_CabCouriers); Couriers->Fly(*Ships, DeltaSeconds); }
	if (Rail) { QUICK_SCOPE_CYCLE_COUNTER(STAT_CabTrains); Rail->Fly(ClockS); }
	if (Trolleys) { QUICK_SCOPE_CYCLE_COUNTER(STAT_CabTrams); Trolleys->Fly(ClockS); }
	if (Harbor) { QUICK_SCOPE_CYCLE_COUNTER(STAT_CabAirships); Harbor->Fly(ClockS); }
	if (Around) { QUICK_SCOPE_CYCLE_COUNTER(STAT_CabAround); Around->Fly(ClockS, DeltaSeconds); }
	if (Walkers) { QUICK_SCOPE_CYCLE_COUNTER(STAT_CabStrollers); Walkers->Walk(ClockS); }
	if (Moving) { QUICK_SCOPE_CYCLE_COUNTER(STAT_CabTraffic); Moving->Fly(Routes, DeltaSeconds); }
}
