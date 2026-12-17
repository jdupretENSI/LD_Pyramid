#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LDSpikes.generated.h"

class UBoxComponent;
class UArrowComponent;
class UInstancedStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;

/**
 * Always-out spikes: 1 damage on touch, then the player is launched along LaunchVector.
 * Resize the area with SpikeAreaExtent; the cones fill it automatically.
 */
UCLASS()
class LD_PYRAMID_API ALDSpikes : public AActor
{
	GENERATED_BODY()

public:
	ALDSpikes();

	/** Push applied to the player, in the spikes' local space (rotate the actor to rotate the push). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning", meta = (MakeEditWidget = "true"))
	FVector LaunchVector = FVector(0.f, 0.f, 700.f);

	/** Replace the player's velocity instead of adding to it, so every launch feels the same. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	bool bOverrideVelocity = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	float Damage = 1.f;

	/** While the player stays on the spikes they are hit again at this interval (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning", meta = (ClampMin = "0.1"))
	float RepeatInterval = 0.5f;

	/** Half-size of the spike area (cm). Z is the spike height. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	FVector SpikeAreaExtent = FVector(100.f, 100.f, 25.f);

	/** Distance between cones (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Look", meta = (ClampMin = "10.0"))
	float SpikeSpacing = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Look")
	TObjectPtr<UStaticMesh> SpikeMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Look")
	TObjectPtr<UMaterialInterface> SpikeMaterial;

	/**
	 * On: Spike Mesh is placed once at its own size and keeps its own materials, and the hurtbox wraps it
	 * (for artist-made spike meshes such as gates or tiles). Spike Area Extent, Spacing and Material are ignored.
	 * Off: the area is tiled with cones scaled to Spike Spacing.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Look")
	bool bUseMeshAsIs = false;

	/** With Use Mesh As Is: how far the hurtbox reaches beyond the mesh on every side (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Look", meta = (EditCondition = "bUseMeshAsIs"))
	float MeshHurtboxPadding = 10.f;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void HitPlayer(APawn* Player);
	void RepeatCheck();

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> Hurtbox;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> Cones;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UArrowComponent> LaunchArrow;

	FTimerHandle RepeatTimer;
};
