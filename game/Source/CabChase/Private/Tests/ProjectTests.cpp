#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerInput.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabProjectStartsTest, "CabChase.Project.StartsWithItsDefaults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabProjectStartsTest::RunTest(const FString&)
{
	FString Map;
	TestTrue("A first map is set", GConfig->GetString(TEXT("/Script/EngineSettings.GameMapsSettings"), TEXT("GameDefaultMap"), Map, GEngineIni));
	TestTrue("The first map exists", FPackageName::DoesPackageExist(Map));

	// Unreal's own keys for testing, such as F5 for a shader view, would answer beside whatever a player puts there
	TestEqual("No keys of Unreal's own", GetDefault<UPlayerInput>()->DebugExecBindings.Num(), 0);

	// Only the project's own file counts here, not what somebody has saved on this computer.
	UGameUserSettings* Settings = NewObject<UGameUserSettings>();
	Settings->SetToDefaults();
	Settings->LoadConfig(UGameUserSettings::StaticClass(), *FConfigCacheIni::NormalizeConfigIniPath(FPaths::ProjectConfigDir() / TEXT("DefaultGameUserSettings.ini")));
	Settings->ValidateSettings(); // Throws everything away if the version is not the engine's
	TestEqual("Frames a second at most", Settings->GetFrameRateLimit(), 60.f);
	TestEqual("Window size", Settings->GetScreenResolution(), FIntPoint(1920, 1080));
	TestEqual("In a window", (int32)Settings->GetFullscreenMode(), (int32)EWindowMode::Windowed);
	return true;
}

#endif
