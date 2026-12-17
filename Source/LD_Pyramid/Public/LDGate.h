#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LDGate.generated.h"

class UStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;

/** Wall that rises out of the ground to block the way forward, and sinks back when its zone is cleared. */
UCLASS()
class LD_PYRAMID_API ALDGate : public AActor
{
	GENERATED_BODY()

public:
	ALDGate();

	/** Half-size of the wall (cm). Its base sits at the actor's origin when raised. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	FVector WallExtent = FVector(25.f, 300.f, 200.f);

	/** Seconds to rise or sink. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning", meta = (ClampMin = "0.05"))
	float MoveTime = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Look")
	TObjectPtr<UStaticMesh> WallMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Look")
	TObjectPtr<UMaterialInterface> WallMaterial;

	/**
	 * On: Wall Mesh keeps its own size (artist meshes such as a spike gate) and rises by its own height.
	 * Scale the actor to resize it. Wall Extent is ignored; Wall Material, if set, replaces the mesh's first material.
	 * Off: the mesh is stretched to Wall Extent (made for the engine cube).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Look")
	bool bUseMeshAsIs = false;

	UFUNCTION(BlueprintCallable, Category = "Gate")
	void Raise();

	UFUNCTION(BlueprintCallable, Category = "Gate")
	void Lower();

	/** Instantly down, no animation (used when a zone resets). */
	void SnapDown();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Wall Z offsets when fully up (base at floor) and fully down (top at floor). */
	float UpZ = 200.f;
	float DownZ = -200.f;
	void ComputeHeights();

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Wall;

	float Alpha = 0.f;   // 0 = sunk, 1 = up
	float Target = 0.f;
};
