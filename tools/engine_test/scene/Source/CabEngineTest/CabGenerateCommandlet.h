#pragma once

#include "Commandlets/Commandlet.h"
#include "CabGenerateCommandlet.generated.h"

// Writes the scene's meshes, textures and materials to /Game/Generated. Run by generate.sh.
UCLASS()
class UCabGenerateCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	virtual int32 Main(const FString& Params) override;
};
