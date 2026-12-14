#include "LDBreakable.h"
#include "LDHealthComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

ALDBreakable::ALDBreakable()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));

	Health = CreateDefaultSubobject<ULDHealthComponent>(TEXT("Health"));
	Health->MaxHealth = 1;
	Health->InvulnerableTime = 0.1f;
}

void ALDBreakable::BeginPlay()
{
	Super::BeginPlay();
	MeshRestLocation = Mesh->GetRelativeLocation();
	Health->OnDamaged.AddDynamic(this, &ALDBreakable::HandleDamaged);
	Health->OnDied.AddDynamic(this, &ALDBreakable::HandleDied);
}

void ALDBreakable::HandleDamaged(int32 NewHealth, int32 Delta)
{
	if (NewHealth > 0)
	{
		ShakeEndTime = GetWorld()->GetTimeSeconds() + ShakeTime;
		GetWorldTimerManager().SetTimer(ShakeTimer, this, &ALDBreakable::TickShake, 0.02f, true);
	}
}

void ALDBreakable::TickShake()
{
	if (GetWorld()->GetTimeSeconds() >= ShakeEndTime)
	{
		GetWorldTimerManager().ClearTimer(ShakeTimer);
		Mesh->SetRelativeLocation(MeshRestLocation);
		return;
	}
	const FVector Offset(FMath::FRandRange(-ShakeAmount, ShakeAmount), FMath::FRandRange(-ShakeAmount, ShakeAmount), 0.f);
	Mesh->SetRelativeLocation(MeshRestLocation + Offset);
}

void ALDBreakable::HandleDied()
{
	Break();
}

void ALDBreakable::Break()
{
	if (bBroken)
	{
		return;
	}
	bBroken = true;

	GetWorldTimerManager().ClearTimer(ShakeTimer);
	Mesh->SetRelativeLocation(MeshRestLocation);
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);

	if (DropClass && FMath::FRand() < DropChance)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		GetWorld()->SpawnActor<AActor>(DropClass, GetActorLocation() + FVector(0.f, 0.f, 50.f), FRotator::ZeroRotator, Params);
	}
}

void ALDBreakable::Restore()
{
	bBroken = false;
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	Health->SetHealth(Health->MaxHealth);
}

void ALDBreakable::OnCheckpointSaved_Implementation()
{
	bBrokenAtCheckpoint = bBroken;
}

void ALDBreakable::OnCheckpointRestored_Implementation()
{
	if (bRestoreOnRespawn && bBroken && !bBrokenAtCheckpoint)
	{
		Restore();
	}
}
