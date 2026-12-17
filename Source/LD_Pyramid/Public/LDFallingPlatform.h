#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LDFallingPlatform.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;

/**
 * Platform that shakes for ShakeTime once the player stands on it, then drops FallDistance into the ground.
 * It never comes back. Stepping off during the shake does not cancel it.
 */
UCLASS()
class LD_PYRAMID_API ALDFallingPlatform : public AActor
{
	GENERATED_BODY()

public:
	ALDFallingPlatform();

	/** Half-size of the platform (cm). The top surface sits at the actor's origin. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	FVector PlatformExtent = FVector(150.f, 150.f, 20.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning", meta = (ClampMin = "0.0"))
	float ShakeTime = 1.f;

	/** Shake strength (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	float ShakeAmount = 4.f;

	/** How far it drops (cm) before disappearing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning", meta = (ClampMin = "0.0"))
	float FallDistance = 800.f;

	/** Seconds to cover FallDistance (accelerating). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning", meta = (ClampMin = "0.05"))
	float FallTime = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Look")
	TObjectPtr<UStaticMesh> PlatformMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Look")
	TObjectPtr<UMaterialInterface> PlatformMaterial;

	/**
	 * On: Platform Mesh keeps its own size (artist meshes such as scaffolding), its top sits at the actor origin
	 * and the stand trigger covers its top. Scale the actor to resize it. Platform Extent is ignored;
	 * Platform Material, if set, replaces the mesh's first material.
	 * Off: the mesh is stretched to Platform Extent (made for the engine cube).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Look")
	bool bUseMeshAsIs = false;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void HandleStepOn(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	enum class EState : uint8 { Idle, Shaking, Falling, Gone };

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> StandTrigger;

	EState State = EState::Idle;
	float StateTime = 0.f;
	FVector StartLocation = FVector::ZeroVector;
	FVector MeshRestLocation = FVector::ZeroVector;
};
