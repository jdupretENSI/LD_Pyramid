#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "LDGameMode.generated.h"

/**
 * Stores the current checkpoint and respawns the player there on death.
 * Respawning also tells every ILDCheckpointAware actor to restore its state.
 */
UCLASS()
class LD_PYRAMID_API ALDGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ALDGameMode();

	/** Hearts the player has after respawning. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Tuning", meta = (ClampMin = "1"))
	int32 RespawnHealth = 1;

	/** Seconds between dying and respawning. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Tuning", meta = (ClampMin = "0.0"))
	float RespawnDelay = 1.0f;

	UFUNCTION(BlueprintCallable, Category = "Checkpoint")
	void SaveCheckpoint(const FTransform& NewCheckpoint);

	UFUNCTION(BlueprintCallable, Category = "Checkpoint")
	void HandlePlayerDeath(AController* Controller);

	UFUNCTION(BlueprintPure, Category = "Checkpoint")
	FTransform GetCheckpoint() const { return CheckpointTransform; }

protected:
	virtual void StartPlay() override;

	void RespawnPlayer(AController* Controller);
	void BroadcastCheckpointEvent(bool bRestored);

	FTransform CheckpointTransform;
	bool bRespawnPending = false;
};
