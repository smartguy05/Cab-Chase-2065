#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabContent.h"
#include "CabAir.h"
#include "CabChimes.h"
#include "CabHorn.h"
#include "CabSightVoice.h"
#include "CabVoices.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	struct FHeard
	{
		TArray<int16> Samples;
		double Loud(double FromS = 0, double ToS = 1e9) const
		{
			double Sum = 0;
			int32 Count = 0;
			for (int32 i = FMath::Max(0, int32(FromS * CabVoices::Rate)); i < Samples.Num() && i < ToS * CabVoices::Rate; ++i) { Sum += FMath::Square(double(Samples[i])); ++Count; }
			return FMath::Sqrt(Sum / FMath::Max(1, Count));
		}
		int32 Most() const { int32 Out = 0; for (const int16 One : Samples) { Out = FMath::Max(Out, FMath::Abs(int32(One))); } return Out; }
		// To listen to it: 24,000 numbers of 16 bits in a second
		void Keep(const TCHAR* Name) const { FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16)), *(FPaths::ProjectSavedDir() / TEXT("Sounds") / Name + TEXT(".raw"))); }
	};

	FHeard Engine(FCabEngineVoice& Voice, const FCabEngineAsk& Ask, double Seconds)
	{
		FHeard Out;
		int16 Part[480];
		for (int32 i = 0; i < Seconds * 50; ++i) { Voice.Make(Part, Ask); Out.Samples.Append(Part, 480); }
		return Out;
	}
}

// radio-voice-and-sound.md, Sound effects. The files are in Saved/Sounds.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabVoicesTest, "CabChase.CabFlight.Sound.EnginesAndSirens", Flags)
bool FCabVoicesTest::RunTest(const FString&)
{
	for (const TCHAR* Cab : { TEXT("hackney"), TEXT("wasp"), TEXT("brick") })
	{
		FCabEngineVoice Voice;
		Voice.Numbers = FCabEngineNumbers::Read(*FCabContent::Current(), Cab);
		const FHeard Idle = Engine(Voice, {}, 3), Fast = Engine(Voice, { 1, 1 }, 3), Boost = Engine(Voice, { 1.3, 1, true }, 3), Dark = Engine(Voice, { 0, 0, false, true }, 3);
		TestTrue(FString(Cab) + TEXT(" can be heard standing still"), Idle.Loud(1) > 300);
		TestTrue(FString(Cab) + TEXT(" is louder when it flies, and louder still in a boost"), Fast.Loud(1) > Idle.Loud(1) * 1.2 && Boost.Loud(1) > Fast.Loud(1) * 1.1);
		TestTrue(FString(Cab) + TEXT(" is silent when it is dark and stands still"), Dark.Loud(2.5) < Idle.Loud(1) * 0.05);
		TestTrue(FString(Cab) + TEXT(" never crackles"), Boost.Most() < 30000);
		FHeard All = Idle;
		All.Samples.Append(Fast.Samples);
		All.Samples.Append(Boost.Samples);
		All.Samples.Append(Dark.Samples);
		All.Keep(Cab);
	}
	{
		FCabEngineVoice Voice;
		Voice.Numbers = FCabEngineNumbers::Read(*FCabContent::Current(), TEXT("hackney"));
		FCabEngineAsk Ask{ 0.8, 0.6 };
		Ask.Health = 60;
		FHeard All = Engine(Voice, Ask, 4);
		TestEqual("A cab that is only scratched does not cough", Voice.Coughs(), 0);
		Ask.Health = 40;
		All.Samples.Append(Engine(Voice, Ask, 4).Samples);
		TestEqual("Nor one that rattles", Voice.Coughs(), 0);
		Ask.Health = 20;
		All.Samples.Append(Engine(Voice, Ask, 8).Samples);
		TestTrue("A smoking one does", Voice.Coughs() >= 3 && Voice.Coughs() <= 14);
		Ask.Health = 5;
		All.Samples.Append(Engine(Voice, Ask, 6).Samples);
		All.Keep(TEXT("damage"));
	}
	for (const TCHAR* Kind : { TEXT("wrench"), TEXT("snake"), TEXT("drip") })
	{
		FCabSirenVoice Voice;
		FHeard All;
		int16 Part[480];
		for (int32 i = 0; i < 250; ++i) { Voice.Make(Part, Kind, i / 250.0); All.Samples.Append(Part, 480); }
		TestTrue(FString(Kind) + TEXT(" can be heard, and does not crackle"), All.Loud() > 500 && All.Most() < 30000);
		All.Keep(Kind);
	}
	return true;
}

// The same, for the city round the cab and for whoever passes.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabAirTest, "CabChase.CabFlight.Sound.EachLayerHasItsOwn", Flags)
bool FCabAirTest::RunTest(const FString&)
{
	const double Tops[] = { 100, 200, 300, 400 };
	double Shares[CabAir::Layers];
	CabAir::Mix(50, Tops, 40, Shares);
	TestTrue("Deep down only the Sump is heard", Shares[CabAir::Sump] == 1 && Shares[CabAir::Shade] == 0 && Shares[CabAir::Halo] == 0);
	CabAir::Mix(900, Tops, 40, Shares);
	TestTrue("and at the top only the Halo", Shares[CabAir::Halo] == 1 && Shares[CabAir::Glassline] == 0);
	CabAir::Mix(300, Tops, 40, Shares);
	TestTrue("On the border there are two, as loud together as one", FMath::IsNearlyEqual(FMath::Square(Shares[CabAir::Middles]) + FMath::Square(Shares[CabAir::Glassline]), 1.0, 0.001));
	const TCHAR* Names[] = { TEXT("air_sump"), TEXT("air_shade"), TEXT("air_middles"), TEXT("air_glassline"), TEXT("air_halo") };
	int16 Part[480];
	for (int32 Layer = 0; Layer < CabAir::Layers; ++Layer)
	{
		for (int32 i = 0; i < CabAir::Layers; ++i) { Shares[i] = i == Layer ? 1 : 0; }
		FCabAirVoice Voice;
		FHeard All;
		for (int32 i = 0; i < 1500; ++i) { Voice.Make(Part, Shares); All.Samples.Append(Part, 480); }
		TestTrue(FString(Names[Layer]) + TEXT(" can be heard, and does not crackle"), All.Loud(2) > 60 && All.Most() < 20000);
		All.Keep(Names[Layer]);
	}
	{
		FHeard Rings, Brakes;
		CabVoices::MakeBell(Rings.Samples, 2, 1);
		TestTrue("A bell rings, and does not crackle", Rings.Loud(0, 0.6) > 1500 && Rings.Most() < 30000);
		TestTrue("and dies away", Rings.Loud(1.4) < Rings.Loud(0, 0.6) * 0.2);
		Rings.Keep(TEXT("tram_bell"));
		FCabBrakeVoice Voice;
		for (int32 i = 0; i < 200; ++i) { Voice.Make(Part, i < 150 ? 1 : 0); Brakes.Samples.Append(Part, 480); }
		TestTrue("Brakes squeal, and stop it", Brakes.Loud(1, 3) > 1000 && Brakes.Most() < 30000 && Brakes.Loud(3.7) < Brakes.Loud(1, 3) * 0.05);
		Brakes.Keep(TEXT("tram_brake"));
	}
	for (const TCHAR* Kind : { TEXT("heart"), TEXT("organ"), TEXT("bins"), TEXT("rubbish") })
	{
		FCabPlaceVoice Voice;
		FHeard All;
		for (int32 i = 0; i < 1200; ++i) { Voice.Make(Part, Kind); All.Samples.Append(Part, 480); }
		TestTrue(FString(Kind) + TEXT(" can be heard, and does not crackle"), All.Loud(1) > 400 && All.Most() < 30000);
		if (FString(Kind) == TEXT("heart")) { TestTrue("The Heart beats, and rests in between", All.Loud(4, 4.4) > All.Loud(7.2, 7.9) * 8); }
		All.Keep(Kind);
	}
	for (const TCHAR* Kind : { TEXT("scale"), TEXT("wheel"), TEXT("slant"), TEXT("neon"), TEXT("ticker"), TEXT("soap"), TEXT("birds"), TEXT("peacock"), TEXT("terminal"), TEXT("needle"), TEXT("glass"), TEXT("old_radio") })
	{
		FCabSightVoice Voice;
		FHeard All;
		for (int32 i = 0; i < 1000; ++i) { Voice.Make(Part, Kind); All.Samples.Append(Part, 480); }
		TestTrue(FString(Kind) + TEXT(" can be heard, and does not crackle"), All.Loud() > 150 && All.Most() < 30000);
		All.Keep(Kind);
	}
	for (const TCHAR* Set : { TEXT("dogs"), TEXT("cats"), TEXT("signs"), TEXT("boosters") })
	{
		FHeard All;
		CabHorn::MakeHint(All.Samples, Set);
		TestTrue(FString(Set) + TEXT(" give a hint, and it does not crackle"), All.Loud(0.4, 1) > 150 && All.Most() < 28000);
		All.Keep(*(FString(TEXT("hint_")) + Set));
	}
	for (const bool bRails : { false, true })
	{
		FCabPassVoice Voice;
		FHeard All;
		for (int32 i = 0; i < 250; ++i)
		{
			FCabPassAsk Ask{ 5, 30, i < 125 ? 50.0 : -50.0 };
			Ask.bRails = bRails;
			Voice.Make(Part, Ask);
			All.Samples.Append(Part, 480);
		}
		TestTrue("Whoever passes is heard", All.Loud() > 300 && All.Most() < 30000);
		All.Keep(bRails ? TEXT("train") : TEXT("pass"));
	}
	return true;
}

// Menus, money and doors, and the crowds that a cab can hide in.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabChimesTest, "CabChase.CabFlight.Sound.ChimesAndCrowds", Flags)
bool FCabChimesTest::RunTest(const FString&)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	for (const FName Kind : CabChimes::Kinds())
	{
		const double Loud = Content->Tuning(TEXT("sounds.chimes.") + Kind.ToString().ToLower()).Get(0);
		TestTrue(Kind.ToString() + TEXT(" has its loudness in tuning.json"), Loud > 0);
		FHeard All;
		CabChimes::Make(Kind, All.Samples, Loud);
		TestTrue(Kind.ToString() + TEXT(" can be heard, and does not crackle"), All.Most() > 1500 && All.Most() < 26000);
		TestTrue(Kind.ToString() + TEXT(" ends without a click"), FMath::Abs(int32(All.Samples.Last())) < 60);
		All.Keep(*(TEXT("chime_") + Kind.ToString().ToLower()));
	}
	FHeard Nothing;
	CabChimes::Make("no such chime", Nothing.Samples, 1);
	TestEqual("Nobody else makes a sound", Nothing.Samples.Num(), 0);
	FCabCrowdVoice Voice;
	FHeard Crowd;
	int16 Part[480];
	for (int32 i = 0; i < 800; ++i) { Voice.Make(Part, i < 500 ? 0 : 1); Crowd.Samples.Append(Part, 480); }
	TestTrue("A crowd talks, and does not crackle", Crowd.Loud(1, 9) > 400 && Crowd.Most() < 30000);
	TestTrue("and is louder when it runs", Crowd.Loud(12, 16) > Crowd.Loud(1, 9) * 1.3);
	Crowd.Keep(TEXT("crowd"));
	return true;
}

#endif
