#include "LDCheckpoint.h"
#include "LDGameMode.h"
#include "Components/BoxComponent.h"
#include "Components/ArrowComponent.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"

ALDCheckpoint::ALDCheckpoint()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetBoxExtent(FVector(100.f, 100.f, 100.f));
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->ShapeColor = FColor(0, 200, 255);
	RootComponent = Trigger;

	Facing = CreateDefaultSubobject<UArrowComponent>(TEXT("Facing"));
	Facing->SetupAttachment(Trigger);
	Facing->ArrowColor = FColor(0, 200, 255);
}

void ALDCheckpoint::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ALDCheckpoint::HandleOverlap);
}

void ALDCheckpoint::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (bActivateOnTouch && Pawn && Pawn->IsPlayerControlled())
	{
		Activate();
	}
}

void ALDCheckpoint::Activate()
{
	if (bActivated)
	{
		return;
	}
	bActivated = true;

	if (ALDGameMode* GM = GetWorld()->GetAuthGameMode<ALDGameMode>())
	{
		// Respawn slightly above the marker so the capsule doesn't start in the floor.
		FTransform SpawnAt = GetActorTransform();
		SpawnAt.SetScale3D(FVector::OneVector);
		SpawnAt.AddToTranslation(FVector(0.f, 0.f, 100.f));
		GM->SaveCheckpoint(SpawnAt);
	}
}
