#include "LDFallingPlatform.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"

ALDFallingPlatform::ALDFallingPlatform()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	Root->SetMobility(EComponentMobility::Movable);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));

	StandTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("StandTrigger"));
	StandTrigger->SetupAttachment(Root);
	StandTrigger->SetCollisionProfileName(TEXT("Trigger"));
	StandTrigger->ShapeColor = FColor::Yellow;
}

void ALDFallingPlatform::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (PlatformMesh)
	{
		Mesh->SetStaticMesh(PlatformMesh);
	}

	if (bUseMeshAsIs && PlatformMesh)
	{
		// Artist mesh at its own size, centred on the actor, top surface at the actor origin.
		Mesh->EmptyOverrideMaterials();
		if (PlatformMaterial)
		{
			Mesh->SetMaterial(0, PlatformMaterial);
		}
		const FBox Bounds = PlatformMesh->GetBoundingBox();
		const FVector Extent = Bounds.GetExtent();
		Mesh->SetRelativeScale3D(FVector::OneVector);
		Mesh->SetRelativeLocation(FVector(-Bounds.GetCenter().X, -Bounds.GetCenter().Y, -Bounds.Max.Z));
		StandTrigger->SetBoxExtent(FVector(FMath::Max(Extent.X - 10.f, 10.f), FMath::Max(Extent.Y - 10.f, 10.f), 20.f));
		StandTrigger->SetRelativeLocation(FVector(0.f, 0.f, 20.f));
		return;
	}

	// Engine cube: 100 cm, pivot at its centre. Top surface at the actor origin.
	if (PlatformMaterial)
	{
		Mesh->SetMaterial(0, PlatformMaterial);
	}
	Mesh->SetRelativeScale3D(PlatformExtent / 50.f);
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, -PlatformExtent.Z));

	// Thin volume just above the top: only someone standing on it is inside.
	StandTrigger->SetBoxExtent(FVector(FMath::Max(PlatformExtent.X - 10.f, 10.f), FMath::Max(PlatformExtent.Y - 10.f, 10.f), 20.f));
	StandTrigger->SetRelativeLocation(FVector(0.f, 0.f, 20.f));
}

void ALDFallingPlatform::BeginPlay()
{
	Super::BeginPlay();
	StartLocation = GetActorLocation();
	MeshRestLocation = Mesh->GetRelativeLocation();
	StandTrigger->OnComponentBeginOverlap.AddDynamic(this, &ALDFallingPlatform::HandleStepOn);
}

void ALDFallingPlatform::HandleStepOn(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (State == EState::Idle && Pawn && Pawn->IsPlayerControlled())
	{
		State = EState::Shaking;
		StateTime = 0.f;
		SetActorTickEnabled(true);
	}
}

void ALDFallingPlatform::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	StateTime += DeltaSeconds;

	switch (State)
	{
	case EState::Shaking:
		if (StateTime < ShakeTime)
		{
			// Shake grows stronger toward the drop.
			const float Strength = ShakeAmount * (0.5f + 0.5f * StateTime / FMath::Max(ShakeTime, 0.01f));
			Mesh->SetRelativeLocation(MeshRestLocation + FVector(FMath::FRandRange(-Strength, Strength), FMath::FRandRange(-Strength, Strength), 0.f));
		}
		else
		{
			Mesh->SetRelativeLocation(MeshRestLocation);
			StandTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			State = EState::Falling;
			StateTime = 0.f;
		}
		break;

	case EState::Falling:
	{
		const float Alpha = FMath::Clamp(StateTime / FallTime, 0.f, 1.f);
		// Ease-in so it accelerates like a real drop; sweep so a standing player rides it down.
		SetActorLocation(StartLocation - FVector(0.f, 0.f, FallDistance * Alpha * Alpha), true);
		if (Alpha >= 1.f)
		{
			State = EState::Gone;
			SetActorHiddenInGame(true);
			SetActorEnableCollision(false);
			SetActorTickEnabled(false);
		}
		break;
	}

	default:
		SetActorTickEnabled(false);
		break;
	}
}
