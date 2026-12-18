#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LDStar.generated.h"

class USphereComponent;
class UStaticMeshComponent;

/**
 * Star collectible: on touch, gives the player one extra heart (max health +1, and that heart is filled).
 * Bobs in place and does a quick full turn every few seconds. Collected once, for good.
 */
UCLASS()
class LD_PYRAMID_API ALDStar : public AActor
{
	GENERATED_BODY()

public:
	ALDStar();

	/** Hearts added to the player's max health (and filled). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning", meta = (ClampMin = "1"))
	int32 HealthBonus = 1;

	/** Up-and-down distance, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Animation")
	float BobHeight = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Animation")
	float BobSpeed = 2.f;

	/** Seconds of rest between two spins. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Animation", meta = (ClampMin = "0.0"))
	float SpinInterval = 2.5f;

	/** How long one full turn takes, in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Animation", meta = (ClampMin = "0.05"))
	float SpinDuration = 0.7f;

	/** The star's mesh, shown at its own size (scale the Body component to resize). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Look")
	TObjectPtr<UStaticMesh> StarMesh;

	/** Optional: replaces the mesh's first material. Leave empty to keep the mesh's own materials. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Look")
	TObjectPtr<UMaterialInterface> StarMaterial;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	bool TryGiveTo(AActor* Actor);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USphereComponent> Pickup;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Visual;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Body;

	bool bCollected = false;
	float RunningTime = 0.f;
	float SpinClock = 0.f;
};
