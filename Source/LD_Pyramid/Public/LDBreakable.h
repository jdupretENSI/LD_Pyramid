#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LDCheckpointAware.h"
#include "LDBreakable.generated.h"

class UStaticMeshComponent;
class ULDHealthComponent;

/**
 * Parent for crates and rocks: takes hits, shakes, breaks, may drop loot.
 * A broken breakable is hidden rather than destroyed so it can come back on respawn.
 */
UCLASS()
class LD_PYRAMID_API ALDBreakable : public AActor, public ILDCheckpointAware
{
	GENERATED_BODY()

public:
	ALDBreakable();

	/** Crates: true (they come back when the player respawns). Rocks: false. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	bool bRestoreOnRespawn = true;

	/** 0-1 chance to spawn DropClass when broken. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DropChance = 0.f;

	/** What to drop (the health potion, once it exists). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	TSubclassOf<AActor> DropClass;

	/** Shake strength (cm) and duration (s) when hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	float ShakeAmount = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	float ShakeTime = 0.15f;

	UFUNCTION(BlueprintCallable, Category = "Breakable")
	void Break();

	UFUNCTION(BlueprintPure, Category = "Breakable")
	bool IsBroken() const { return bBroken; }

	virtual void OnCheckpointSaved_Implementation() override;
	virtual void OnCheckpointRestored_Implementation() override;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleDamaged(int32 NewHealth, int32 Delta);

	UFUNCTION()
	void HandleDied();

	void TickShake();
	void Restore();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<ULDHealthComponent> Health;

	bool bBroken = false;
	bool bBrokenAtCheckpoint = false;
	FVector MeshRestLocation = FVector::ZeroVector;
	double ShakeEndTime = 0.0;
	FTimerHandle ShakeTimer;
};
