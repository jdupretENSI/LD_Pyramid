#include "LDStar.h"
#include "LDHealthComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"

ALDStar::ALDStar()
{
	PrimaryActorTick.bCanEverTick = true;

	Pickup = CreateDefaultSubobject<USphereComponent>(TEXT("Pickup"));
	Pickup->InitSphereRadius(70.f);
	Pickup->SetCollisionProfileName(TEXT("Trigger"));
	RootComponent = Pickup;

	Visual = CreateDefaultSubobject<USceneComponent>(TEXT("Visual"));
	Visual->SetupAttachment(Pickup);

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Visual);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ALDStar::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (StarMesh)
	{
		Body->SetStaticMesh(StarMesh);
	}
	Body->EmptyOverrideMaterials();
	if (StarMaterial)
	{
		Body->SetMaterial(0, StarMaterial);
	}
}

void ALDStar::BeginPlay()
{
	Super::BeginPlay();
	// Offset so several stars don't move in sync.
	RunningTime = FMath::FRand() * 6.f;
	SpinClock = FMath::FRand() * SpinInterval;
	Pickup->OnComponentBeginOverlap.AddDynamic(this, &ALDStar::HandleOverlap);
}

void ALDStar::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bCollected)
	{
		return;
	}
	RunningTime += DeltaSeconds;
	const float Bob = FMath::Sin(RunningTime * BobSpeed) * BobHeight;

	// Rest for SpinInterval, then one eased 360 turn over SpinDuration.
	SpinClock += DeltaSeconds;
	const float Cycle = SpinInterval + SpinDuration;
	if (SpinClock >= Cycle)
	{
		SpinClock -= Cycle;
	}
	float Yaw = 0.f;
	if (SpinClock > SpinInterval)
	{
		const float Alpha = (SpinClock - SpinInterval) / SpinDuration;
		Yaw = 360.f * FMath::InterpEaseInOut(0.f, 1.f, Alpha, 2.f);
	}

	Visual->SetRelativeLocationAndRotation(FVector(0.f, 0.f, Bob), FRotator(0.f, Yaw, 0.f));
}

void ALDStar::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	TryGiveTo(OtherActor);
}

bool ALDStar::TryGiveTo(AActor* Actor)
{
	const APawn* Pawn = Cast<APawn>(Actor);
	if (bCollected || !Pawn || !Pawn->IsPlayerControlled())
	{
		return false;
	}
	ULDHealthComponent* Health = Pawn->FindComponentByClass<ULDHealthComponent>();
	if (!Health || !Health->AddMaxHealth(HealthBonus))
	{
		return false;
	}
	bCollected = true;
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	SetActorTickEnabled(false);
	return true;
}
