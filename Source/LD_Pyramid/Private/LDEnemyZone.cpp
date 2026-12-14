#include "LDEnemyZone.h"
#include "LD_Pyramid.h"
#include "LDEnemy.h"
#include "LDGate.h"
#include "LDCheckpoint.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

ALDEnemyZone::ALDEnemyZone()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->ShapeColor = FColor(255, 120, 0);
	RootComponent = Trigger;
}

void ALDEnemyZone::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Trigger->SetBoxExtent(ZoneExtent);
}

void ALDEnemyZone::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ALDEnemyZone::HandleOverlap);

	for (ALDEnemy* Enemy : PreplacedEnemies)
	{
		if (Enemy)
		{
			Enemy->bStartActive = false;
			Enemy->SetActive(false);
			Enemy->OnEnemyDied.AddDynamic(this, &ALDEnemyZone::HandleEnemyDied);
		}
	}
	if (CheckpointMarker)
	{
		CheckpointMarker->bActivateOnTouch = false;
	}
}

void ALDEnemyZone::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (State == EZoneState::Idle && Pawn && Pawn->IsPlayerControlled())
	{
		Activate();
	}
}

void ALDEnemyZone::Activate()
{
	State = EZoneState::Active;
	SpawnedCount = 0;
	KilledSpawned = 0;
	UE_LOG(LogLD, Log, TEXT("Zone %s activated"), *GetName());

	if (Gate)
	{
		Gate->Raise();
	}
	for (ALDEnemy* Enemy : PreplacedEnemies)
	{
		if (Enemy && !Enemy->IsDead())
		{
			Enemy->SetActive(true);
		}
	}

	SpawnWave();
	if (SpawnedCount < TotalEnemies)
	{
		GetWorldTimerManager().SetTimer(WaveTimer, this, &ALDEnemyZone::SpawnWave, WaveDelay, true);
	}
	CheckCleared(); // a zone with nothing to fight clears at once
}

void ALDEnemyZone::SpawnWave()
{
	if (State != EZoneState::Active)
	{
		return;
	}
	const int32 Count = FMath::Min(EnemiesPerWave, TotalEnemies - SpawnedCount);
	for (int32 i = 0; i < Count && MinionClass; ++i)
	{
		FVector Location;
		FRotator Rotation = FRotator::ZeroRotator;
		if (SpawnPoints.Num() > 0 && SpawnPoints[NextSpawnPoint % SpawnPoints.Num()])
		{
			const AActor* Point = SpawnPoints[NextSpawnPoint % SpawnPoints.Num()];
			Location = Point->GetActorLocation();
			Rotation = Point->GetActorRotation();
		}
		else
		{
			const FVector2D Rand = FVector2D(FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f)) * 0.6f;
			Location = GetActorLocation() + FVector(Rand.X * ZoneExtent.X, Rand.Y * ZoneExtent.Y, 0.f);
		}
		++NextSpawnPoint;

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		if (ALDEnemy* Enemy = GetWorld()->SpawnActor<ALDEnemy>(MinionClass, Location + FVector(0.f, 0.f, 100.f), Rotation, Params))
		{
			Enemy->bDestroyAfterDeath = true;
			Enemy->OnEnemyDied.AddDynamic(this, &ALDEnemyZone::HandleEnemyDied);
			Enemy->SetActive(true);
			Spawned.Add(Enemy);
		}
		++SpawnedCount;
	}
	if (SpawnedCount >= TotalEnemies)
	{
		GetWorldTimerManager().ClearTimer(WaveTimer);
	}
}

void ALDEnemyZone::HandleEnemyDied(ALDEnemy* Enemy)
{
	if (Spawned.Contains(Enemy))
	{
		++KilledSpawned;
	}
	CheckCleared();
}

void ALDEnemyZone::CheckCleared()
{
	if (State != EZoneState::Active || KilledSpawned < TotalEnemies)
	{
		return;
	}
	for (const ALDEnemy* Enemy : PreplacedEnemies)
	{
		if (Enemy && !Enemy->IsDead())
		{
			return; // the boss is still standing
		}
	}

	State = EZoneState::Cleared;
	UE_LOG(LogLD, Log, TEXT("Zone %s cleared"), *GetName());
	if (Gate)
	{
		Gate->Lower();
	}
	if (CheckpointMarker)
	{
		CheckpointMarker->Activate();
	}
}

void ALDEnemyZone::OnCheckpointSaved_Implementation()
{
	// Nothing to commit: a cleared zone stays cleared, an active one resets on death.
}

void ALDEnemyZone::OnCheckpointRestored_Implementation()
{
	if (State != EZoneState::Active)
	{
		return;
	}
	GetWorldTimerManager().ClearTimer(WaveTimer);
	for (ALDEnemy* Enemy : Spawned)
	{
		if (IsValid(Enemy))
		{
			Enemy->Destroy();
		}
	}
	Spawned.Reset();
	for (ALDEnemy* Enemy : PreplacedEnemies)
	{
		if (Enemy)
		{
			Enemy->ResetToStart();
		}
	}
	if (Gate)
	{
		Gate->SnapDown();
	}
	SpawnedCount = 0;
	KilledSpawned = 0;
	State = EZoneState::Idle;
	UE_LOG(LogLD, Log, TEXT("Zone %s reset"), *GetName());
}
