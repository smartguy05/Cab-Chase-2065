#include "CabTestGame.h"

#include "AssetCompilingManager.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "CityLoader.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "ContentStreaming.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "LegacyScreenPercentageDriver.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Paths.h"
#include "PipelineStateCache.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "RHI.h"
#include "Scalability.h"
#include "SceneAssets.h"
#include "ShaderPipelineCache.h"
#include "UnrealClient.h"

#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogCabTest, Log, All);

using namespace CabTest;

namespace
{
	constexpr double WriteTimeout = 120; // Seconds to wait for the recording to reach the drive

	const TCHAR* const ModeNames[] = {TEXT("busy"), TEXT("drop"), TEXT("split")};
	const TCHAR* const QualityNames[] = {TEXT("low"), TEXT("medium"), TEXT("high")};
	const TCHAR* const TrafficNames[] = {TEXT("desktop"), TEXT("deck")};

	template <typename T>
	T* AddPart(AActor* Owner)
	{
		T* Part = NewObject<T>(Owner);
		Part->SetMobility(EComponentMobility::Movable);
		return Part;
	}

	void MakePlain(UStaticMeshComponent* Component)
	{
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCanEverAffectNavigation(false);
		Component->SetGenerateOverlapEvents(false);
	}

	FString CVar(const TCHAR* Name)
	{
		const IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name);
		return Variable ? Variable->GetString() : TEXT("none");
	}

	void SetCVar(const TCHAR* Name, const TCHAR* Value)
	{
		if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			Variable->Set(Value, ECVF_SetByCode);
		}
	}

	FTransform PlaceOf(const FVector& Metres, const FVector& Facing)
	{
		return FTransform(FRotationMatrix::MakeFromXZ(Facing, FVector::UpVector).ToQuat(), Metres * 100);
	}
}

// ---- The game mode ----

ACabTestGameMode::ACabTestGameMode()
{
	DefaultPawnClass = nullptr;
	HUDClass = nullptr;
}

void ACabTestGameMode::BeginPlay()
{
	Super::BeginPlay();
	GetWorld()->SpawnActor<ACabTestRun>();
}

// ---- Setting up ----

ACabTestRun::ACabTestRun()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ACabTestRun::BeginPlay()
{
	Super::BeginPlay();
	const FString File = FPaths::ProjectConfigDir() / TEXT("scene.json");
	FString Error;
	if (!LoadSettings(File, Settings, Error) || !LoadSceneSettings(File, Scene, Error) || !LoadLookSettings(File, Look, Error) || !LoadDressSettings(File, Dress, Error))
	{
		Finish(EExit::BadSetup, TEXT("CabTest error: scene.json: ") + Error);
	}
	else if (!ReadRunOptions(FCommandLine::Get(), Settings, Scene, Options, Error))
	{
		Finish(EExit::BadOptions, TEXT("CabTest error: ") + Error);
	}
	else if (!SetUp(Error))
	{
		Finish(EExit::BadSetup, TEXT("CabTest error: ") + Error);
	}
}

void ACabTestRun::EndPlay(const EEndPlayReason::Type Reason)
{
	FCoreDelegates::OnSyncLoadPackage.Remove(BlockingLoadHandle);
	if (Phase != EPhase::Finished)
	{
		Finish(EExit::ClosedEarly, TEXT("CabTest error: the game was closed before the recording was finished"));
	}
	Super::EndPlay(Reason);
}

bool ACabTestRun::SetUp(FString& Error)
{
	if (!FApp::CanEverRender())
	{
		Error = TEXT("this needs a graphics card");
		return false;
	}
	UseQuality();
	MakeLights();
	MakePlayers();
	Counts = TrafficCounts(Options.Traffic, Viewers.Num(), Settings);
	City = GetWorld()->SpawnActor<ACityLoader>();
	if (!City->Start(Settings, Scene, Options.bEffects ? &Look : nullptr))
	{
		Error = City->Problem();
		return false;
	}
	if (Options.bEffects)
	{
		Effects = GetWorld()->SpawnActor<ACityLook>();
		if (!Effects->Start(Settings, Look, Dress, FogKindFor(Options.Quality, true), Sun, Sky, Fog, Viewers.Num(), Error))
		{
			return false;
		}
	}
	if (!MakeTraffic(Error))
	{
		return false;
	}
	BlockingLoadHandle = FCoreDelegates::OnSyncLoadPackage.AddLambda([this](const FString& Name)
	{
		if (Phase == EPhase::Recording)
		{
			++BlockingLoads;
			UE_LOG(LogCabTest, Warning, TEXT("CabTest: the game stopped to load %s"), *Name);
		}
	});
	Wait.Emplace(Scene.Settle, Scene.StartTimeout);
	UE_LOG(LogCabTest, Display, TEXT("CabTest: loading"));
	return true;
}

void ACabTestRun::UseQuality() const
{
	// Unreal's own groups, all at one level.
	Scalability::FQualityLevels Levels;
	Levels.SetFromSingleQualityLevel(int32(Options.Quality));
	Scalability::SetQualityLevels(Levels, true);

	// Nothing may hold the frame rate back.
	if (UGameUserSettings* User = GEngine->GetGameUserSettings())
	{
		User->SetVSyncEnabled(false);
		User->SetFrameRateLimit(0);
	}
	SetCVar(TEXT("r.VSync"), TEXT("0"));
	SetCVar(TEXT("t.MaxFPS"), TEXT("0"));

	// The game needs its fog on every level. Unreal's own medium has none that lamps can light, so
	// medium gets the settings that Unreal uses for high. Low has fog that is cheap but hides as much.
	if (Options.bEffects && FogKindFor(Options.Quality, true) == EFogKind::Volumetric)
	{
		SetCVar(TEXT("r.VolumetricFog"), TEXT("1"));
		SetCVar(TEXT("r.VolumetricFog.GridPixelSize"), *FString::FromInt(Dress.FogGridPixels));
		SetCVar(TEXT("r.VolumetricFog.GridSizeZ"), *FString::FromInt(Dress.FogGridSlices));
	}
	GEngine->bSmoothFrameRate = false;
	GEngine->bUseFixedFrameRate = false;
	GAreScreenMessagesEnabled = false;
}

void ACabTestRun::MakeLights()
{
	Sun = AddPart<UDirectionalLightComponent>(this);
	Sun->SetIntensity(7);
	Sun->SetLightColor(FLinearColor(1, 0.72f, 0.48f));
	Sun->SetAtmosphereSunLight(true);
	Sun->SetVolumetricScatteringIntensity(1.5f);
	Sun->RegisterComponent();

	AddPart<USkyAtmosphereComponent>(this)->RegisterComponent();

	Sky = AddPart<USkyLightComponent>(this);
	Sky->bRealTimeCapture = true;
	Sky->SetIntensity(1);
	Sky->RegisterComponent();

	Fog = AddPart<UExponentialHeightFogComponent>(this);
	Fog->SetFogDensity(0.003f);
	Fog->SetFogHeightFalloff(0.0012f);
	Fog->SetVolumetricFog(true);
	Fog->SetVolumetricFogDistance(30000);
	Fog->RegisterComponent();

	APostProcessVolume* Picture = GetWorld()->SpawnActor<APostProcessVolume>();
	Picture->bUnbound = true;
	Picture->Settings.bOverride_AutoExposureMinBrightness = true;
	Picture->Settings.AutoExposureMinBrightness = Options.bEffects ? float(Dress.ExposureLow) : -1;
	Picture->Settings.bOverride_AutoExposureMaxBrightness = true;
	Picture->Settings.AutoExposureMaxBrightness = Options.bEffects ? float(Dress.ExposureHigh) : 3;
	if (Options.bEffects)
	{
		// Less than Unreal's own amount, so that adverts can be read at speed
		Picture->Settings.bOverride_MotionBlurAmount = true;
		Picture->Settings.MotionBlurAmount = float(Dress.MotionBlur);
	}
}

void ACabTestRun::MakePlayers()
{
	const int32 Players = Options.Mode == EMode::Split ? 2 : 1;
	if (Players == 2)
	{
		UGameplayStatics::CreatePlayer(this);
	}
	UStaticMesh* Cab = LoadObject<UStaticMesh>(nullptr, Options.bEffects ? *LookPath(TEXT("SM_Hackney")) : *CabPath());
	for (int32 Player = 0; Player < Players; ++Player)
	{
		ACameraActor* Camera = GetWorld()->SpawnActor<ACameraActor>();
		Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
		Cameras.Add(Camera);
		Viewers.AddDefaulted();

		UStaticMeshComponent* Body = AddPart<UStaticMeshComponent>(this);
		MakePlain(Body);
		Body->SetStaticMesh(Cab);
		Body->RegisterComponent();
		Cabs.Add(Body);
		if (Options.bEffects)
		{
			continue; // Its headlights are part of the effects
		}

		USpotLightComponent* Lamp = AddPart<USpotLightComponent>(this);
		Lamp->SetupAttachment(Body);
		Lamp->SetRelativeLocation(FVector(270, 0, -10));
		Lamp->SetIntensityUnits(ELightUnits::Candelas);
		Lamp->SetIntensity(1500);
		Lamp->SetAttenuationRadius(15000);
		Lamp->SetOuterConeAngle(35);
		Lamp->RegisterComponent();
	}
}

bool ACabTestRun::MakeTraffic(FString& Error)
{
	const bool bNew = Options.bEffects;
	UStaticMesh* Car = LoadObject<UStaticMesh>(nullptr, bNew ? *LookPath(TEXT("SM_Van")) : *CabPath());
	UStaticMesh* SimpleCar = LoadObject<UStaticMesh>(nullptr, bNew ? *LookPath(TEXT("SM_VanSimple")) : *SimpleCabPath());
	UStaticMesh* PoliceCar = bNew ? LoadObject<UStaticMesh>(nullptr, *LookPath(TEXT("SM_Police"))) : Car;
	UStaticMesh* GroundMesh = LoadObject<UStaticMesh>(nullptr, *OutlinePath());
	UMaterialInterface* GroundMaterial = LoadObject<UMaterialInterface>(nullptr, *GroundPath());
	UMaterialInterface* Paints[PaintCount];
	bool bGood = Car && SimpleCar && PoliceCar && GroundMesh && GroundMaterial;
	for (int32 I = 0; I < PaintCount; ++I)
	{
		Paints[I] = LoadObject<UMaterialInterface>(nullptr, *PaintPath(I));
		bGood &= Paints[I] != nullptr;
	}
	if (!bGood)
	{
		Error = TEXT("some generated assets are missing. Run generate.sh first");
		return false;
	}

	UStaticMeshComponent* Ground = AddPart<UStaticMeshComponent>(this);
	MakePlain(Ground);
	Ground->SetStaticMesh(GroundMesh);
	Ground->SetMaterial(0, GroundMaterial);
	const FVector GroundSize(4 * Settings.CityHalfWidth, 4 * Settings.CityHalfWidth, 10);
	Ground->SetWorldTransform(FTransform(FQuat::Identity, FVector(0, 0, -GroundSize.Z / 2 * 100), GroundSize / PieceSize));
	Ground->RegisterComponent();

	for (int32 I = 0; I < PaintCount; ++I)
	{
		UInstancedStaticMeshComponent* Group = AddPart<UInstancedStaticMeshComponent>(this);
		MakePlain(Group);
		Group->SetStaticMesh(SimpleCar);
		Group->SetMaterial(0, Paints[I]);
		Group->SetHasPerInstancePrevTransforms(true);
		Group->RegisterComponent();
		SimpleCars.Add(Group);
	}
	SimplePlaces.SetNum(PaintCount);
	SimplePlacesBefore.SetNum(PaintCount);
	for (int32 I = 0; I < Viewers.Num() * Counts.Near; ++I)
	{
		UStaticMeshComponent* Body = AddPart<UStaticMeshComponent>(this);
		MakePlain(Body);
		// The first few cars near each player are police, with searchlights
		const bool bPolice = bNew && I % Counts.Near < ACityLook::PoliceFor(Viewers.Num(), Counts.Near, Look);
		Body->SetStaticMesh(bPolice ? PoliceCar : Car);
		if (!bPolice)
		{
			Body->SetMaterial(0, Paints[I % PaintCount]);
		}
		Body->RegisterComponent();
		NearCars.Add(Body);
	}
	for (int32 I = 0; I < Viewers.Num() * Counts.Simple; ++I)
	{
		SimpleCars[I % PaintCount]->AddInstance(FTransform::Identity, true);
		SimplePlaces[I % PaintCount].Add(FTransform::Identity);
	}
	NearPlaces.SetNum(NearCars.Num());
	Trips.Init(-1, Viewers.Num() * (Counts.Near + Counts.Simple));
	return true;
}

FIntPoint ACabTestRun::WindowSize() const
{
	const FViewport* Viewport = GEngine->GameViewport ? GEngine->GameViewport->Viewport : nullptr;
	return Viewport ? Viewport->GetSizeXY() : FIntPoint(0, 0);
}

// A desktop can make a window smaller to leave room for its title bar. Then this asks once for the
// same size without a title bar.
void ACabTestRun::FixWindow(double Now)
{
	const FIntPoint Size = WindowSize();
	if (bWindowAsked || WindowProblem(Size.X, Size.Y, Options).IsEmpty())
	{
		WindowWrongSince = -1;
		return;
	}
	WindowWrongSince = WindowWrongSince < 0 ? Now : WindowWrongSince;
	if (Now - WindowWrongSince > 1)
	{
		bWindowAsked = true;
		UE_LOG(LogCabTest, Display, TEXT("CabTest: the window is %d x %d, so it is opened again without a title bar"), Size.X, Size.Y);
		FSystemResolution::RequestResolutionChange(Options.WindowX, Options.WindowY, EWindowMode::WindowedFullscreen);
	}
}

void ACabTestRun::PrintSettings() const
{
	const FIntPoint Screen = WindowSize();
	FStaticResolutionFractionHeuristic Resolution;
	Resolution.Settings.PullRunTimeRenderingSettings(EViewStatusForScreenPercentage::Desktop);
	Resolution.TotalDisplayedPixelCount = Screen.X * Screen.Y;
	const float Fraction = Resolution.ResolveResolutionFraction();
	const Scalability::FQualityLevels Q = Scalability::GetQualityLevels();

	const auto Print = [](const FString& Text) { UE_LOG(LogCabTest, Display, TEXT("CabTest settings: %s"), *Text); };
	Print(FString::Printf(TEXT("mode %s, %g seconds, quality %s, %d view(s), traffic %s: %d near and %d simple cars for each view"),
		ModeNames[int32(Options.Mode)], Options.Seconds, QualityNames[int32(Options.Quality)], Viewers.Num(), TrafficNames[int32(Options.Traffic)], Counts.Near, Counts.Simple));
	Print(FString::Printf(TEXT("window %d x %d, drawn at %.0f%% of that (about %d x %d) and scaled up, anti-aliasing method %s"),
		Screen.X, Screen.Y, Fraction * 100, FMath::RoundToInt32(Screen.X * Fraction), FMath::RoundToInt32(Screen.Y * Fraction), *CVar(TEXT("r.AntiAliasingMethod"))));
	Print(FString::Printf(TEXT("quality groups: resolution %g, view distance %d, anti-aliasing %d, shadows %d, global illumination %d, reflections %d, post process %d, textures %d, effects %d, foliage %d, shading %d"),
		Q.ResolutionQuality, Q.ViewDistanceQuality, Q.AntiAliasingQuality, Q.ShadowQuality, Q.GlobalIlluminationQuality, Q.ReflectionQuality, Q.PostProcessQuality, Q.TextureQuality, Q.EffectsQuality, Q.FoliageQuality, Q.ShadingQuality));
	Print(FString::Printf(TEXT("Lumen lighting %s (method %s, gather %s), Lumen reflections %s, ray tracing hardware %s, virtual shadows %s, Nanite %s, volumetric fog %s, texture pool %s MB"),
		*CVar(TEXT("r.Lumen.DiffuseIndirect.Allow")), *CVar(TEXT("r.DynamicGlobalIlluminationMethod")), *CVar(TEXT("r.Lumen.FinalGatherMethod")), *CVar(TEXT("r.Lumen.Reflections.Allow")),
		*CVar(TEXT("r.RayTracing")), *CVar(TEXT("r.Shadow.Virtual.Enable")), *CVar(TEXT("r.Nanite")), *CVar(TEXT("r.VolumetricFog")), *CVar(TEXT("r.Streaming.PoolSize"))));
	Print(FString::Printf(TEXT("%s, r.VolumetricFog.GridPixelSize %s, r.VolumetricFog.GridSizeZ %s"),
		Effects ? *Effects->Summary() : TEXT("effects off, fog plain"), *CVar(TEXT("r.VolumetricFog.GridPixelSize")), *CVar(TEXT("r.VolumetricFog.GridSizeZ"))));
	Print(FString::Printf(TEXT("vertical sync %s, frame limit %s, smoothing %d, fixed rate %d"),
		*CVar(TEXT("r.VSync")), *CVar(TEXT("t.MaxFPS")), GEngine->bSmoothFrameRate, GEngine->bUseFixedFrameRate));
	Print(FString::Printf(TEXT("%s, %s, %s, driver %s, %s build, %s"),
		GDynamicRHI->GetName(), *LexToString(GMaxRHIShaderPlatform), *GRHIAdapterName, *GRHIAdapterUserDriverVersion, LexToString(FApp::GetBuildConfiguration()),
		FPlatformProperties::RequiresCookedData() ? TEXT("packaged") : TEXT("unpackaged (not fair to measure)")));
}

// ---- Running ----

void ACabTestRun::Show(double Time)
{
	for (int32 Player = 0; Player < Viewers.Num(); ++Player)
	{
		const FCamera Camera = CameraAt(Options.Mode, Time, Player, Settings);
		Viewers[Player] = {Camera.Position, Camera.Velocity};
		const FTransform Place = PlaceOf(Camera.Position, Camera.Direction);
		Cameras[Player]->SetActorTransform(Place);
		Cameras[Player]->GetCameraComponent()->SetFieldOfView(float(Camera.Fov));
		if (APlayerController* Controller = UGameplayStatics::GetPlayerController(this, Player))
		{
			if (Controller->GetViewTarget() != Cameras[Player])
			{
				Controller->SetViewTarget(Cameras[Player]);
			}
		}

		Cabs[Player]->SetWorldTransform(CabAt(Player, Time).Place);
	}
	Sun->SetWorldRotation(FRotator(Options.bEffects ? -Dress.SunHeight : -24, 35 + Scene.SunTurn * Time, 0));
	ShowTraffic(Time);
	City->Update(Viewers);
	if (Effects)
	{
		Effects->Update(Time, Viewers, [this](int32 Player, double Then) { return CabAt(Player, Then); }, NearPlaces);
	}
}

// The rules give the camera. The cab is ahead of it, and in a drop the camera is further back.
ACityLook::FMover ACabTestRun::CabAt(int32 Player, double Time) const
{
	const FCamera Camera = CameraAt(Options.Mode, Time, Player, Settings);
	const bool bDrop = Options.Mode == EMode::Drop;
	const FVector Up = PlaceOf(Camera.Position, Camera.Direction).GetUnitAxis(EAxis::Z);
	const FVector At = Camera.Position + Camera.Direction * (bDrop ? Settings.CameraDropBack : Settings.CameraBack) - Up * Settings.CameraUp;
	return {PlaceOf(At, bDrop ? FVector(0.8, 0, -0.6) : Camera.Direction), At, Camera.Velocity};
}

void ACabTestRun::ShowTraffic(double Time)
{
	SimplePlacesBefore = SimplePlaces;
	int32 Near = 0;
	int32 Simple = 0;
	int32 Trip = 0;
	for (const FViewer& Viewer : Viewers)
	{
		for (int32 I = 0; I < Counts.Near + Counts.Simple; ++I, ++Trip)
		{
			const FTrafficCar Car = TrafficAt(I, Time, Viewer, Counts, Settings);
			const FTransform Place = PlaceOf(Car.Position, Car.Velocity);
			const bool bNewTrip = Trips[Trip] != Car.Trip; // It is somewhere else now, so it must not blur
			Trips[Trip] = Car.Trip;
			if (I < Counts.Near)
			{
				NearPlaces[Near] = {Place, Car.Position, Car.Velocity};
				UStaticMeshComponent* Body = NearCars[Near++];
				Body->SetWorldTransform(Place);
				if (bNewTrip)
				{
					Body->ResetSceneVelocity();
				}
				continue;
			}
			const int32 Group = Simple % PaintCount;
			const int32 Index = Simple++ / PaintCount;
			SimplePlaces[Group][Index] = Place;
			if (bNewTrip)
			{
				SimplePlacesBefore[Group][Index] = Place;
			}
		}
	}
	for (int32 Group = 0; Group < PaintCount; ++Group)
	{
		SimpleCars[Group]->BatchUpdateInstancesTransforms(0, SimplePlaces[Group], SimplePlacesBefore[Group], true, true);
	}
}

int32 ACabTestRun::NotReady(FString& What) const
{
	int32 Shaders = PipelineStateCache::NumActivePrecacheRequests() + FShaderPipelineCache::NumPrecompilesRemaining();
	int32 Building = 0;
#if WITH_EDITOR
	Shaders += GShaderCompilingManager ? GShaderCompilingManager->GetNumRemainingJobs() : 0;
	Building = FAssetCompilingManager::Get().GetNumRemainingAssets();
#endif
	const int32 Textures = FMath::Max(0, IStreamingManager::Get().GetNumWantingResources());
	const int32 Blocks = City->Unfinished() + (Effects ? Effects->Unfinished() : 0);
	What = FString::Printf(TEXT("%d blocks, %d shaders, %d assets to build and %d textures are not ready"), Blocks, Shaders, Building, Textures);
	return Blocks + Shaders + Building + Textures;
}

void ACabTestRun::WarnAboutWindow() const
{
	const FIntPoint Size = WindowSize();
	const FString Problem = WindowProblem(Size.X, Size.Y, Options);
	if (!Problem.IsEmpty())
	{
		UE_LOG(LogCabTest, Warning, TEXT("%s"), *Problem);
	}
}

void ACabTestRun::Finish(EExit Exit, const FString& Line)
{
	Phase = EPhase::Finished;
	if (Exit == EExit::Good)
	{
		UE_LOG(LogCabTest, Display, TEXT("%s"), *Line);
	}
	else
	{
		UE_LOG(LogCabTest, Error, TEXT("%s"), *Line);
	}
	FPlatformMisc::RequestExitWithStatus(false, uint8(Exit));
}

void ACabTestRun::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = FApp::GetCurrentTime();
	const double Since = Now - PhaseStarted;
	if (Phase != EPhase::Finished && !City->Problem().IsEmpty())
	{
		Finish(EExit::BadSetup, TEXT("CabTest error: ") + City->Problem());
	}

	switch (Phase)
	{
	case EPhase::Loading:
	{
		Show(0);
		FixWindow(Now);
		FString What;
		const FStartWait::EState State = Wait->Update(Now, NotReady(What));
		if (State == FStartWait::EState::TimedOut)
		{
			Finish(EExit::NotReady, FString::Printf(TEXT("CabTest error: not ready after %g seconds: %s"), Scene.StartTimeout, *What));
		}
		else if (State == FStartWait::EState::Ready)
		{
			PrintSettings();
			WarnAboutWindow();
			const FString Folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("CabTest"));
			const FString Name = FString::Printf(TEXT("%s-%s-%s-%s.csv"), ModeNames[int32(Options.Mode)], QualityNames[int32(Options.Quality)], TrafficNames[int32(Options.Traffic)], *FDateTime::Now().ToString());
			RecordingPath = Folder / Name;
			FCsvProfiler::Get()->BeginCapture(-1, Folder, Name);
			Phase = EPhase::Starting;
			PhaseStarted = Now;
		}
		else if (Now - LastReport > 5)
		{
			LastReport = Now;
			UE_LOG(LogCabTest, Display, TEXT("CabTest: waiting. %s"), *What);
		}
		break;
	}
	case EPhase::Starting:
		// The profiler starts at the beginning of a frame. The clock starts with it.
		if (FCsvProfiler::IsCapturing())
		{
			UE_LOG(LogCabTest, Display, TEXT("CabTest: recording, with %d blocks at full detail"), City->FullShown());
			PiecesReadBefore = City->PiecesRead();
			Phase = EPhase::Recording;
			NextShot = Options.ShotAt;
			PhaseStarted = Now;
		}
		else if (Since > 5)
		{
			Finish(EExit::RecordingFailed, TEXT("CabTest error: the profiler did not start"));
		}
		Show(0);
		break;
	case EPhase::Recording:
		if (Since >= Options.Seconds)
		{
			Written = FCsvProfiler::Get()->EndCapture();
			Phase = EPhase::Writing;
			PhaseStarted = Now;
			break;
		}
		Show(Since);
		Late.Update(Since, City->LateBlocks(Viewers));
		if (Effects)
		{
			LateAdverts.Update(Since, Effects->LateAdverts());
			LateDetail.Update(Since, Effects->LateDetail());
		}
		if (NextShot >= 0 && Since >= NextShot)
		{
			NextShot = Options.ShotEvery > 0 ? NextShot + Options.ShotEvery : -1;
			UE_LOG(LogCabTest, Display, TEXT("CabTest: picture at %.2f seconds"), Since);
			GEngine->GameViewport->ConsoleCommand(TEXT("Shot"));
		}
		break;
	case EPhase::Writing:
		if (Written.IsValid() && !Written.IsReady() && Since < WriteTimeout)
		{
			break;
		}
		if (Written.IsValid() && Written.IsReady() && !Written.Get().IsEmpty())
		{
			RecordingPath = FPaths::ConvertRelativePathToFull(Written.Get());
		}
		UE_LOG(LogCabTest, Display, TEXT("%s"), *Late.Summary());
		WarnAboutWindow();
		if (Effects)
		{
			UE_LOG(LogCabTest, Display, TEXT("%s"), *LateAdverts.Summary(TEXT("adverts")));
			UE_LOG(LogCabTest, Display, TEXT("%s"), *LateDetail.Summary(TEXT("detail")));
		}
		UE_LOG(LogCabTest, Display, TEXT("CabTest loading: detailed tower pieces read during the recording: %d"), City->PiecesRead() - PiecesReadBefore);
		{
			const FOutcome Outcome = RecordingOutcome(RecordingPath, IFileManager::Get().FileSize(*RecordingPath), BlockingLoads);
			Finish(Outcome.Exit, Outcome.Line);
		}
		break;
	case EPhase::Finished:
		break;
	}
}
