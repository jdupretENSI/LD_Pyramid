#include "LDPotion.h"
#include "LDHealthComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"

ALDPotion::ALDPotion()
{
	PrimaryActorTick.bCanEverTick = true;

	Pickup = CreateDefaultSubobject<USphereComponent>(TEXT("Pickup"));
	Pickup->InitSphereRadius(60.f);
	Pickup->SetCollisionProfileName(TEXT("Trigger"));
	RootComponent = Pickup;

	Visual = CreateDefaultSubobject<USceneComponent>(TEXT("Visual"));
	Visual->SetupAttachment(Pickup);

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Visual);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ALDPotion::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (PotionMesh)
	{
		Body->SetStaticMesh(PotionMesh);
	}
	Body->EmptyOverrideMaterials();
	if (PotionMaterial)
	{
		Body->SetMaterial(0, PotionMaterial);
	}
}

void ALDPotion::BeginPlay()
{
	Super::BeginPlay();
	// Placed in the level vs dropped by a crate at runtime.
	bPlacedInLevel = IsNetStartupActor();
	bExistedAtCheckpoint = bPlacedInLevel;
	RunningTime = FMath::FRand() * 6.f;
	Pickup->OnComponentBeginOverlap.AddDynamic(this, &ALDPotion::HandleOverlap);

	// Dropped right where the player stands: try at once.
	TArray<AActor*> Overlapping;
	Pickup->GetOverlappingActors(Overlapping, APawn::StaticClass());
	for (AActor* Actor : Overlapping)
	{
		if (TryGiveTo(Actor))
		{
			break;
		}
	}
}

void ALDPotion::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bCollected)
	{
		return;
	}
	RunningTime += DeltaSeconds;
	Visual->SetRelativeLocation(FVector(0.f, 0.f, FMath::Sin(RunningTime * BobSpeed) * BobHeight));
	Visual->AddRelativeRotation(FRotator(0.f, SpinSpeed * DeltaSeconds, 0.f));
}

void ALDPotion::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	TryGiveTo(OtherActor);
}

bool ALDPotion::TryGiveTo(AActor* Actor)
{
	const APawn* Pawn = Cast<APawn>(Actor);
	if (bCollected || !Pawn || !Pawn->IsPlayerControlled())
	{
		return false;
	}
	ULDHealthComponent* Health = Pawn->FindComponentByClass<ULDHealthComponent>();
	if (!Health || !Health->Heal(HealAmount))
	{
		return false; // Full health (or dead): leave it on the ground.
	}
	SetCollected(true);
	return true;
}

void ALDPotion::SetCollected(bool bNewCollected)
{
	bCollected = bNewCollected;
	SetActorHiddenInGame(bCollected);
	SetActorEnableCollision(!bCollected);
	SetActorTickEnabled(!bCollected);
}

void ALDPotion::OnCheckpointSaved_Implementation()
{
	bExistedAtCheckpoint = true;
	bCollectedAtCheckpoint = bCollected;
}

void ALDPotion::OnCheckpointRestored_Implementation()
{
	if (!bExistedAtCheckpoint)
	{
		Destroy(); // Dropped after the checkpoint; its crate is coming back.
		return;
	}
	if (bCollected && !bCollectedAtCheckpoint)
	{
		SetCollected(false);
	}
}
