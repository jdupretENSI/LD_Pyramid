#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LDCheckpoint.generated.h"

class UBoxComponent;
class UArrowComponent;
class UBillboardComponent;

/**
 * A respawn point. Enemy zones activate it when cleared.
 * With bActivateOnTouch it also saves when the player walks through it.
 */
UCLASS()
class LD_PYRAMID_API ALDCheckpoint : public AActor
{
	GENERATED_BODY()

public:
	ALDCheckpoint();

	/** Save this checkpoint when the player overlaps it. Off for checkpoints owned by an enemy zone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	bool bActivateOnTouch = true;

	UFUNCTION(BlueprintCallable, Category = "Checkpoint")
	void Activate();

	UFUNCTION(BlueprintPure, Category = "Checkpoint")
	bool IsActivated() const { return bActivated; }

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> Trigger;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UArrowComponent> Facing;

	bool bActivated = false;
};
