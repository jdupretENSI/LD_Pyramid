#include "LDGate.h"
#include "Components/StaticMeshComponent.h"

ALDGate::ALDGate()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Wall = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Wall"));
	Wall->SetupAttachment(Root);
	Wall->SetCollisionProfileName(TEXT("BlockAll"));
}

void ALDGate::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (WallMesh)
	{
		Wall->SetStaticMesh(WallMesh);
	}
	if (WallMaterial)
	{
		Wall->SetMaterial(0, WallMaterial);
	}
	Wall->SetRelativeScale3D(WallExtent / 50.f);
	// In the editor the wall is shown raised so it can be placed; in play it starts sunk.
	Wall->SetRelativeLocation(FVector(0.f, 0.f, WallExtent.Z));
}

void ALDGate::BeginPlay()
{
	Super::BeginPlay();
	SnapDown();
}

void ALDGate::Raise()
{
	Target = 1.f;
	Wall->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Wall->SetVisibility(true);
	SetActorTickEnabled(true);
}

void ALDGate::Lower()
{
	Target = 0.f;
	SetActorTickEnabled(true);
}

void ALDGate::SnapDown()
{
	Target = 0.f;
	Alpha = 0.f;
	Wall->SetRelativeLocation(FVector(0.f, 0.f, -WallExtent.Z));
	Wall->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Wall->SetVisibility(false);
	SetActorTickEnabled(false);
}

void ALDGate::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Alpha = FMath::FInterpConstantTo(Alpha, Target, DeltaSeconds, 1.f / MoveTime);
	const float Eased = FMath::InterpEaseInOut(0.f, 1.f, Alpha, 2.f);
	// From fully underground (top at floor) to fully up (base at floor).
	Wall->SetRelativeLocation(FVector(0.f, 0.f, FMath::Lerp(-WallExtent.Z, WallExtent.Z, Eased)));

	if (FMath::IsNearlyEqual(Alpha, Target))
	{
		SetActorTickEnabled(false);
		if (Target <= 0.f)
		{
			SnapDown();
		}
	}
}
