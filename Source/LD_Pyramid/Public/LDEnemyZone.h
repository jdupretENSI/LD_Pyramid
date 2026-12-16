#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LDCheckpointAware.h"
#include "LDEnemyZone.generated.h"

class UBoxComponent;
class ALDEnemy;
class ALDGate;
class ALDCheckpoint;

/**
 * Entering the box raises the gate and spawns minions in timed waves.
 * Pre-placed enemies (a boss) wake up on entry. Clearing every enemy lowers the gate
 * and saves the zone's checkpoint. Dying mid-fight resets the zone.
 */
UCLASS()
class LD_PYRAMID_API ALDEnemyZone : public AActor, public ILDCheckpointAware
{
	GENERATED_BODY()

public:
	ALDEnemyZone();

	/** Minions spawned over the whole fight. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning", meta = (ClampMin = "0"))
	int32 TotalEnemies = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning", meta = (ClampMin = "1"))
	int32 EnemiesPerWave = 2;

	/** Seconds between one wave and the next. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning", meta = (ClampMin = "0.1"))
	float WaveDelay = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	TSubclassOf<ALDEnemy> MinionClass;

	/** Where minions appear (any actors, e.g. Target Points), used in rotation. Empty = around the zone centre. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Setup")
	TArray<TObjectPtr<AActor>> SpawnPoints;

	/** Enemies already standing in the zone (the boss). They wait until the zone activates. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Setup")
	TArray<TObjectPtr<ALDEnemy>> PreplacedEnemies;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Setup")
	TObjectPtr<ALDGate> Gate;

	/** Saved as the respawn point when the zone is cleared. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Setup")
	TObjectPtr<ALDCheckpoint> CheckpointMarker;

	/** Half-size of the trigger area (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	FVector ZoneExtent = FVector(600.f, 600.f, 200.f);

	virtual void OnCheckpointSaved_Implementation() override;
	virtual void OnCheckpointRestored_Implementation() override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleEnemyDied(ALDEnemy* Enemy);

	void Activate();
	void SpawnWave();
	void CheckCleared();

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> Trigger;

	enum class EZoneState : uint8 { Idle, Active, Cleared };
	EZoneState State = EZoneState::Idle;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ALDEnemy>> Spawned;

	int32 SpawnedCount = 0;
	int32 KilledSpawned = 0;
	int32 NextSpawnPoint = 0;
	FTimerHandle WaveTimer;
};
