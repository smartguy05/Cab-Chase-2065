#include "Modules/ModuleManager.h"

#include "Misc/CommandLine.h"
#include "SceneRules.h"

class FCabEngineTestModule : public FDefaultGameModuleImpl
{
	virtual void StartupModule() override
	{
		// This is before the engine looks for -Seconds= itself.
		FCommandLine::Set(*CabTest::HideSeconds(FCommandLine::Get()));
	}
};

IMPLEMENT_PRIMARY_GAME_MODULE(FCabEngineTestModule, CabEngineTest, "CabEngineTest");
