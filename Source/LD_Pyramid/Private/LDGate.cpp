#include "LDGate.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LDEnemyZone.h"
#include "EngineUtils.h"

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

void ALDGate::ComputeHeights()
{
	if (bUseMeshAsIs && WallMesh)
	{
		const FBox Bounds = WallMesh->GetBoundingBox();
		UpZ = -Bounds.Min.Z;   // mesh bottom sits on the floor
		DownZ = -Bounds.Max.Z; // mesh top sits on the floor
	}
	else
	{
		UpZ = WallExtent.Z;
		DownZ = -WallExtent.Z;
	}
}

void ALDGate::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (WallMesh)
	{
		Wall->SetStaticMesh(WallMesh);
	}
	if (bUseMeshAsIs && WallMesh)
	{
		Wall->EmptyOverrideMaterials();
		if (WallMaterial)
		{
			Wall->SetMaterial(0, WallMaterial);
		}
		Wall->SetRelativeScale3D(FVector::OneVector);
	}
	else
	{
		if (WallMaterial)
		{
			Wall->SetMaterial(0, WallMaterial);
		}
		Wall->SetRelativeScale3D(WallExtent / 50.f);
	}
	ComputeHeights();
	// In the editor the wall is shown raised so it can be placed; in play it starts sunk.
	Wall->SetRelativeLocation(FVector(0.f, 0.f, UpZ));
}

void ALDGate::BeginPlay()
{
	Super::BeginPlay();
	ComputeHeights();

	// A gate that belongs to an enemy zone starts sunk and is raised by the zone.
	// A gate no zone uses stays up as a solid wall.
	for (TActorIterator<ALDEnemyZone> It(GetWorld()); It; ++It)
	{
		if (It->Gate == this)
		{
			SnapDown();
			return;
		}
	}
	Target = 1.f;
	Alpha = 1.f;
	Wall->SetRelativeLocation(FVector(0.f, 0.f, UpZ));
	Wall->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Wall->SetVisibility(true);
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
	Wall->SetRelativeLocation(FVector(0.f, 0.f, DownZ));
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
	Wall->SetRelativeLocation(FVector(0.f, 0.f, FMath::Lerp(DownZ, UpZ, Eased)));

	if (FMath::IsNearlyEqual(Alpha, Target))
	{
		SetActorTickEnabled(false);
		if (Target <= 0.f)
		{
			SnapDown();
		}
	}
}
