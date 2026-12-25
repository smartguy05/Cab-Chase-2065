#include "TestGame.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

using namespace CabDebugTest;

// The debug menu is not in Shipping builds. CabDebug.Build.cs and CabDebugSources.h stop such a build
// if the module gets in. This checks that nothing asks for it, so that the build also works.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDebugShippingTest, "CabChase.CabDebug.Shipping.LeavesItOut", Flags)
bool FCabDebugShippingTest::RunTest(const FString&)
{
	FString Text;
	TSharedPtr<FJsonObject> Project;
	TestTrue("The project file can be read", FFileHelper::LoadFileToString(Text, *FPaths::GetProjectFilePath()));
	if (!TestTrue("It is JSON", FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Project) && Project.IsValid())) { return false; }
	bool bDenied = false;
	const TArray<TSharedPtr<FJsonValue>>* Modules = nullptr;
	if (Project->TryGetArrayField(TEXT("Modules"), Modules))
	{
		for (const TSharedPtr<FJsonValue>& Module : *Modules)
		{
			TArray<FString> Denied;
			if (Module->AsObject()->GetStringField(TEXT("Name")) == TEXT("CabDebug"))
			{
				Module->AsObject()->TryGetStringArrayField(TEXT("TargetConfigurationDenyList"), Denied);
				bDenied = Denied.Contains(TEXT("Shipping"));
			}
		}
	}
	TestTrue("CabChase.uproject has CabDebug, with Shipping in its TargetConfigurationDenyList", bDenied);

	const FString Source = FPaths::ProjectDir() / TEXT("Source");
	TArray<FString> Lines, Files;
	TestTrue("The target can be read", FFileHelper::LoadFileToStringArray(Lines, *(Source / TEXT("CabChase.Target.cs"))));
	for (const FString& Line : Lines)
	{
		if (Line.Contains(TEXT("\"CabDebug\""))) { TestTrue("CabChase.Target.cs adds it on one line that begins with if (Configuration != UnrealTargetConfiguration.Shipping)", Line.TrimStart().StartsWith(TEXT("if (Configuration != UnrealTargetConfiguration.Shipping)"))); }
	}
	IFileManager::Get().FindFilesRecursive(Files, *Source, TEXT("*.Build.cs"), true, false);
	TestTrue("The modules were found", Files.Num() >= 2);
	for (const FString& File : Files)
	{
		if (FPaths::GetCleanFilename(File) == TEXT("CabDebug.Build.cs")) { continue; }
		TestTrue(File, FFileHelper::LoadFileToString(Text, *File));
		TestFalse(File + TEXT(" does not need CabDebug"), Text.Contains(TEXT("\"CabDebug\"")));
	}
	return true;
}

#endif
