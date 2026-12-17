#include "LDSpikes.h"
#include "LDCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/ArrowComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ALDSpikes::ALDSpikes()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Hurtbox = CreateDefaultSubobject<UBoxComponent>(TEXT("Hurtbox"));
	Hurtbox->SetupAttachment(Root);
	Hurtbox->SetCollisionProfileName(TEXT("Trigger"));
	Hurtbox->ShapeColor = FColor::Red;

	Cones = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Cones"));
	Cones->SetupAttachment(Root);
	Cones->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	LaunchArrow = CreateDefaultSubobject<UArrowComponent>(TEXT("LaunchArrow"));
	LaunchArrow->SetupAttachment(Root);
	LaunchArrow->ArrowColor = FColor::Orange;
	LaunchArrow->bIsScreenSizeScaled = false;
}

void ALDSpikes::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	Cones->ClearInstances();

	// Artist mesh placed once at its real size; the hurtbox wraps its bounds.
	if (bUseMeshAsIs && SpikeMesh)
	{
		Cones->SetStaticMesh(SpikeMesh);
		Cones->EmptyOverrideMaterials();
		Cones->AddInstance(FTransform::Identity);

		const FBox Bounds = SpikeMesh->GetBoundingBox();
		Hurtbox->SetBoxExtent(Bounds.GetExtent() + FVector(MeshHurtboxPadding));
		Hurtbox->SetRelativeLocation(Bounds.GetCenter());

		if (!LaunchVector.IsNearlyZero())
		{
			LaunchArrow->SetRelativeLocation(FVector(Bounds.GetCenter().X, Bounds.GetCenter().Y, Bounds.Max.Z));
			LaunchArrow->SetRelativeRotation(LaunchVector.Rotation());
			LaunchArrow->ArrowLength = FMath::Clamp(LaunchVector.Size() * 0.15f, 40.f, 300.f);
		}
		return;
	}

	// Hurtbox sits on the floor and reaches a little above the spike tips.
	const FVector BoxExtent(SpikeAreaExtent.X, SpikeAreaExtent.Y, SpikeAreaExtent.Z + 10.f);
	Hurtbox->SetBoxExtent(BoxExtent);
	Hurtbox->SetRelativeLocation(FVector(0.f, 0.f, BoxExtent.Z));

	// Arrow shows the launch direction; length scales with strength.
	if (!LaunchVector.IsNearlyZero())
	{
		LaunchArrow->SetRelativeLocation(FVector(0.f, 0.f, SpikeAreaExtent.Z * 2.f));
		LaunchArrow->SetRelativeRotation(LaunchVector.Rotation());
		LaunchArrow->ArrowLength = FMath::Clamp(LaunchVector.Size() * 0.15f, 40.f, 300.f);
	}

	// Fill the area with cones (engine cone: 100 cm, pivot at its centre).
	if (SpikeMesh)
	{
		Cones->SetStaticMesh(SpikeMesh);
		if (SpikeMaterial)
		{
			Cones->SetMaterial(0, SpikeMaterial);
		}
		const float ConeScaleXY = SpikeSpacing * 0.9f / 100.f;
		const float ConeScaleZ = SpikeAreaExtent.Z * 2.f / 100.f;
		const int32 NumX = FMath::Max(1, FMath::FloorToInt(SpikeAreaExtent.X * 2.f / SpikeSpacing));
		const int32 NumY = FMath::Max(1, FMath::FloorToInt(SpikeAreaExtent.Y * 2.f / SpikeSpacing));
		const float StartX = -(NumX - 1) * SpikeSpacing * 0.5f;
		const float StartY = -(NumY - 1) * SpikeSpacing * 0.5f;
		for (int32 ix = 0; ix < NumX; ++ix)
		{
			for (int32 iy = 0; iy < NumY; ++iy)
			{
				const FVector Pos(StartX + ix * SpikeSpacing, StartY + iy * SpikeSpacing, SpikeAreaExtent.Z);
				Cones->AddInstance(FTransform(FRotator::ZeroRotator, Pos, FVector(ConeScaleXY, ConeScaleXY, ConeScaleZ)));
			}
		}
	}
}

void ALDSpikes::BeginPlay()
{
	Super::BeginPlay();
	Hurtbox->OnComponentBeginOverlap.AddDynamic(this, &ALDSpikes::HandleBeginOverlap);
}

void ALDSpikes::HandleBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (APawn* Pawn = Cast<APawn>(OtherActor))
	{
		if (Pawn->IsPlayerControlled())
		{
			HitPlayer(Pawn);
			GetWorldTimerManager().SetTimer(RepeatTimer, this, &ALDSpikes::RepeatCheck, RepeatInterval, true);
		}
	}
}

void ALDSpikes::RepeatCheck()
{
	TArray<AActor*> Overlapping;
	Hurtbox->GetOverlappingActors(Overlapping, APawn::StaticClass());
	bool bAny = false;
	for (AActor* Actor : Overlapping)
	{
		APawn* Pawn = Cast<APawn>(Actor);
		if (Pawn && Pawn->IsPlayerControlled())
		{
			HitPlayer(Pawn);
			bAny = true;
		}
	}
	if (!bAny)
	{
		GetWorldTimerManager().ClearTimer(RepeatTimer);
	}
}

void ALDSpikes::HitPlayer(APawn* Player)
{
	UGameplayStatics::ApplyDamage(Player, Damage, nullptr, this, nullptr);

	if (ALDCharacter* Character = Cast<ALDCharacter>(Player))
	{
		const FVector WorldLaunch = GetActorTransform().TransformVectorNoScale(LaunchVector);
		Character->ApplyKnockback(WorldLaunch, bOverrideVelocity, bOverrideVelocity);
	}
}
