#include "CabWashing.h"

#include "CabContent.h"
#include "CabGreyDistrict.h"
#include "CabMoving.h"
#include "CabPawn.h"
#include "CabUnits.h"
#include "CabVoices.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabWashing, Log, All);

ACabWashing::ACabWashing()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ACabWashing::Build(const FJsonObject& Alleys)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto P = [&](const TCHAR* Name) { return Content->Tuning(FString(TEXT("washing.")) + Name).Get(0); };
	Spring = P(TEXT("spring")), Damp = P(TEXT("damp")), Push = P(TEXT("push")), Most = P(TEXT("most_deg"));
	CabHalfM = FVector(P(TEXT("cab_wide_m")), P(TEXT("cab_long_m")), P(TEXT("cab_high_m"))) / 2;
	const double FarM = P(TEXT("far_m"));
	TArray<FTransform> Sights; // Boxes that stop a look, and nothing else
	auto Hang = [&](const TCHAR* Rows, std::initializer_list<const TCHAR*> Soft, const TCHAR* Firm)
	{
		TArray<FTransform> Where;
		for (const TSharedPtr<FJsonValue>& One : Alleys.GetArrayField(Rows))
		{
			const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
			auto N = [&](int32 i) { return Row[i]->AsNumber(); };
			constexpr double ModelHalfM = 3.99; // From its middle to the walls that it is made for
			Where.Add(FTransform(FRotator(0, 90 - N(3), 0), CabUnits::ToUnreal(FVector(N(0), N(1), N(2))), FVector(N(4) / ModelHalfM, 1, 1)));
		}
		auto Many = [&](const FString& Name, bool bMoves) -> UInstancedStaticMeshComponent*
		{
			UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/%s/SM_%s.SM_%s"), *Name, *Name, *Name));
			if (!Mesh) { UE_LOG(LogCabWashing, Error, TEXT("The model of %s was not found"), *Name); return nullptr; }
			UInstancedStaticMeshComponent* All = NewObject<UInstancedStaticMeshComponent>(this, *Name);
			All->SetStaticMesh(Mesh);
			All->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			All->SetCanEverAffectNavigation(false);
			if (bMoves) { CabMoves(*All); }
			All->SetCullDistances(FarM * 0.85 * CabUnits::CmPerM, FarM * CabUnits::CmPerM);
			All->SetupAttachment(RootComponent);
			All->RegisterComponent();
			All->AddInstances(Where, false, true);
			return All;
		};
		Many(Firm, false);
		for (const TCHAR* Name : Soft)
		{
			UInstancedStaticMeshComponent* All = Many(Name, true);
			if (!All) { continue; }
			const int32 Kind = Kinds.Add(All);
			const FBox Its = All->GetStaticMesh()->GetBoundingBox();
			for (int32 i = 0; i < Where.Num(); ++i)
			{
				Pieces.Add({ Kind, i, Where[i] });
				Sights.Add(FTransform(FQuat::Identity, Its.GetCenter(), Its.GetSize() / CabUnits::CmPerM) * Where[i]);
			}
		}
	};
	Hang(TEXT("washing"), { TEXT("washing_1"), TEXT("washing_2"), TEXT("washing_3"), TEXT("washing_4"), TEXT("washing_5") }, TEXT("washing_line"));
	Hang(TEXT("awnings"), { TEXT("canvas_left"), TEXT("canvas_right") }, TEXT("festoon"));
	UInstancedStaticMeshComponent* Cover = NewObject<UInstancedStaticMeshComponent>(this, TEXT("Cover"));
	Cover->ComponentTags.Add(CabGreyTags::Crown); // Like the crowns of trees, for whoever asks whether a cab is hidden
	Cover->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Cover->SetVisibility(false);
	Cover->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Cover->SetCollisionObjectType(ECC_Destructible);
	Cover->SetCollisionResponseToAllChannels(ECR_Ignore);
	Cover->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Cover->SetCanEverAffectNavigation(false);
	Cover->SetupAttachment(RootComponent);
	Cover->RegisterComponent();
	Cover->AddInstances(Sights, false, true);
	UE_LOG(LogCabWashing, Display, TEXT("%d sheets and awnings hang in the alleys"), Pieces.Num());
}

bool ACabWashing::Touches(const FPiece& Piece, const FVector& PlaceM) const
{
	const FVector At = Piece.At.InverseTransformPosition(CabUnits::ToUnreal(PlaceM));
	// A cab flies along the alley, so its length is along their Y
	return Kinds[Piece.Kind]->GetStaticMesh()->GetBoundingBox().ExpandBy(CabHalfM * CabUnits::CmPerM).IsInside(At);
}

bool ACabWashing::IsTouched(const FVector& PlaceM) const
{
	const FVector At = CabUnits::ToUnreal(PlaceM);
	return Pieces.ContainsByPredicate([&](const FPiece& One) { return FVector::DistSquared(One.At.GetLocation(), At) < FMath::Square(1200.) && Touches(One, PlaceM); });
}

void ACabWashing::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TArray<ACabPawn*, TInlineAllocator<4>> Cabs;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		ACabPawn* Who = It->IsValid() ? Cast<ACabPawn>((*It)->GetPawn()) : nullptr;
		if (Who && Who->Flight()) { Cabs.Add(Who); }
	}
	TSet<int32> Changed;
	for (FPiece& One : Pieces)
	{
		bool bIn = false;
		for (ACabPawn* Who : Cabs)
		{
			if (FVector::DistSquared(One.At.GetLocation(), Who->GetActorLocation()) > FMath::Square(1200.) || !Touches(One, Who->Flight()->State.Place)) { continue; }
			bIn = true;
			if (One.bIn) { continue; }
			const FVector V = Who->Flight()->State.Velocity();
			const double Along = One.At.InverseTransformVectorNoScale(FVector(V.X, -V.Y, V.Z)).Y, Share = FMath::Clamp(FMath::Abs(Along) / 30, 0.15, 1.0);
			One.Speed += FMath::Sign(Along) * Push * Share;
			One.bStill = false;
			CabVoices::Flap(this, One.At.GetLocation(), Share);
			Who->Rumble().Tap("scrape", 0.3 * Share);
		}
		One.bIn = bIn;
		if (One.bStill) { continue; }
		// It hangs from its line: a pendulum that loses its swing
		const double Step = FMath::Min(DeltaSeconds, 0.05f);
		One.Speed += (-Spring * One.Turn - Damp * One.Speed) * Step;
		One.Turn = FMath::Clamp(One.Turn + One.Speed * Step, -Most, Most);
		if (FMath::Abs(One.Turn) >= Most) { One.Speed = 0; }
		if (FMath::Abs(One.Turn) < 0.3 && FMath::Abs(One.Speed) < 2) { One.Turn = One.Speed = 0; One.bStill = true; }
		Kinds[One.Kind]->UpdateInstanceTransform(One.Index, FTransform(FQuat(FVector::ForwardVector, FMath::DegreesToRadians(One.Turn))) * One.At, true, false, true);
		Changed.Add(One.Kind);
	}
	for (const int32 Kind : Changed) { Kinds[Kind]->MarkRenderStateDirty(); }
}
