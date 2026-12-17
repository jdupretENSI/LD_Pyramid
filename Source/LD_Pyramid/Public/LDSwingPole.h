#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LDSwingPole.generated.h"

class UCapsuleComponent;
class UStaticMeshComponent;
class UArrowComponent;
class UStaticMesh;
class UMaterialInterface;
class ALDCharacter;

/**
 * Simplified Jak & Daxter pole: grab it in mid-air, hang, press Jump to launch along LaunchVector.
 * The bar runs along the actor's Y axis; the arrow (X) is the launch/facing direction.
 */
UCLASS()
class LD_PYRAMID_API ALDSwingPole : public AActor
{
	GENERATED_BODY()

public:
	ALDSwingPole();

	/** Launch on release, in the pole's local space (X = arrow direction). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning", meta = (MakeEditWidget = "true"))
	FVector LaunchVector = FVector(900.f, 0.f, 600.f);

	/** Length of the bar (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning", meta = (ClampMin = "50.0"))
	float PoleLength = 300.f;

	/** How far below the bar the character's centre hangs (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	float HangOffset = 115.f;

	/** Grab reach around the bar (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	float GrabRadius = 60.f;

	/** Seconds after letting go before this pole can be grabbed again. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning", meta = (ClampMin = "0.0"))
	float RegrabCooldown = 0.2f;

	/** Placeholder hang sway: amplitude (cm) and speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	float SwayAmount = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	float SwaySpeed = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Look")
	TObjectPtr<UStaticMesh> PoleMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Look")
	TObjectPtr<UMaterialInterface> PoleMaterial;

	/**
	 * On: Pole Mesh keeps its own size (artist meshes such as SM_Pole). Its longest side is laid along the
	 * actor's Y axis and centred, and the grab length follows the mesh. Scale the actor to resize it.
	 * Pole Length is ignored; Pole Material, if set, replaces the mesh's first material.
	 * Off: the mesh is squeezed to a thin bar of Pole Length (made for the engine cylinder).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Look")
	bool bUseMeshAsIs = false;

	/** Called by the character when Jump is pressed while hanging. */
	void Release(ALDCharacter* Character, bool bLaunch);

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void TryGrab(ALDCharacter* Character);

	/** Length of the bar actually used for grabbing: Pole Length, or the mesh's long side with Use Mesh As Is. */
	float BarLength = 300.f;
	FRotator MeshAsIsRotation = FRotator::ZeroRotator;
	void ComputeBar();

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Bar;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UCapsuleComponent> GrabZone;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UArrowComponent> LaunchArrow;

	TWeakObjectPtr<ALDCharacter> Holder;
	FVector HangLocation = FVector::ZeroVector;
	double LastReleaseTime = -1000.0;
	float HangTime = 0.f;
};
