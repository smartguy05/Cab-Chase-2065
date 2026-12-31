#include "CabBooths.h"
#include "CabCity.h"
#include "CabContent.h"
#include "CabHorn.h"
#include "CabJobs.h"
#include "CabPawn.h"
#include "CabUnits.h"
#include "CabVoices.h"
#include "CabWanted.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabPaint, Log, All);

namespace
{
	FString BoothWord(const TCHAR* Id) { return FCabContent::Current()->Text(Id).Get(FString()); }
}

// Respray booths: once for each job, unseen, and only while somebody in the back is wanted. docs/gameplay/gameplay-systems.md, Passenger ID.
void UCabJobs::PaintInBooth(double Seconds)
{
	const UCabCity* City = UCabCity::Of(this);
	ACabBooths* Booths = City ? City->Booths() : nullptr;
	UCabWanted* Police = Wanted();
	if (!Booths || !Police || !Police->Heat()) { return; }
	const FCabFlightState& State = Cab()->Flight()->State;
	const int32 In = Booths->Within(State.Place);
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto N = [&](const TCHAR* Name) { return Content->Tuning(FString(TEXT("booths.")) + Name).Get(0); };
	auto Stop = [&]
	{
		if (PaintS > 0) { Booths->Show(InBooth, 0); }
		PaintS = 0;
	};
	if (In != InBooth)
	{
		Stop();
		InBooth = In;
		BoothSaid.Reset();
	}
	if (In == INDEX_NONE || PaintS < 0) { return; } // Below 0 when it has just done its work
	FCabHeat& Heat = *Police->Heat();
	const TCHAR* Why = nullptr;
	if (bPainted) { Why = TEXT("flight.booth_used"); }
	else if (Police->IsSeen()) { Why = TEXT("flight.booth_seen"); }
	else if (!Heat.bTracksId) { Why = TEXT("flight.booth_nobody"); }
	else if (Heat.Id() <= 0) { Why = TEXT("flight.booth_unknown"); }
	if (Why)
	{
		Stop();
		if (BoothSaid != Why) { BoothSaid = Why; Tell(BoothWord(Why)); }
		return;
	}
	if (State.Velocity().Size() * 3.6 > N(TEXT("below_kmh"))) { Stop(); return; }
	const double Whole = FMath::Max(0.1, N(TEXT("seconds")));
	if (PaintS <= 0) { Tell(BoothWord(TEXT("flight.booth_open"))); }
	// A hiss for every coat
	const double Before = PaintS;
	PaintS += Seconds;
	if (Before <= 0 || FMath::FloorToInt32(Before / 0.8) != FMath::FloorToInt32(PaintS / 0.8)) { CabVoices::Whoosh(GetWorld(), CabUnits::ToUnreal(State.Place)); }
	if (PaintS < Whole) { Booths->Show(In, PaintS / Whole); return; }
	Booths->Show(In, 0);
	PaintS = -1;
	bPainted = true;
	Heat.AddId(Content->Tuning(TEXT("id.respray")).Get(0));
	CabHorn::Chime(this, CabUnits::ToUnreal(State.Place), true);
	UE_LOG(LogCabPaint, Log, TEXT("Painted in booth %d, ID %.0f"), In, Heat.Id());
	Tell(BoothWord(TEXT("flight.booth_done")));
}
