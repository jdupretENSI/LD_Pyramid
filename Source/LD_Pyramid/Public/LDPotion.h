#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LDCheckpointAware.h"
#include "LDPotion.generated.h"

class USphereComponent;
class UStaticMeshComponent;

/**
 * Health potion: heals HealAmount on touch. Left on the ground if the player is at full health.
 * Resets with checkpoints: placed potions come back, potions dropped after the checkpoint disappear.
 */
UCLASS()
class LD_PYRAMID_API ALDPotion : public AActor, public ILDCheckpointAware
{
	GENERATED_BODY()

public:
	ALDPotion();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning", meta = (ClampMin = "1"))
	int32 HealAmount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	float BobHeight = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	float BobSpeed = 2.f;

	/** Degrees per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	float SpinSpeed = 90.f;

	virtual void OnCheckpointSaved_Implementation() override;
	virtual void OnCheckpointRestored_Implementation() override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	bool TryGiveTo(AActor* Actor);
	void SetCollected(bool bNewCollected);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USphereComponent> Pickup;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Visual;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Neck;

	bool bCollected = false;
	bool bCollectedAtCheckpoint = false;
	bool bPlacedInLevel = true;
	bool bExistedAtCheckpoint = false;
	float RunningTime = 0.f;
};
