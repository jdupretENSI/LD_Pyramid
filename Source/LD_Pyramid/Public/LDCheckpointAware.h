#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "LDCheckpointAware.generated.h"

UINTERFACE(MinimalAPI, BlueprintType)
class ULDCheckpointAware : public UInterface
{
	GENERATED_BODY()
};

/**
 * Implemented by anything that must reset when the player respawns
 * (crates, enemies, zones). The game mode calls these on every actor
 * in the level that implements the interface.
 */
class LD_PYRAMID_API ILDCheckpointAware
{
	GENERATED_BODY()

public:
	/** A new checkpoint was saved: commit the current state as the restore point. */
	UFUNCTION(BlueprintNativeEvent, Category = "Checkpoint")
	void OnCheckpointSaved();

	/** The player respawned: return to the state committed at the last save. */
	UFUNCTION(BlueprintNativeEvent, Category = "Checkpoint")
	void OnCheckpointRestored();
};
