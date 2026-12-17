#include "LDSwingPole.h"
#include "LDCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/ArrowComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"

ALDSwingPole::ALDSwingPole()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Bar = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bar"));
	Bar->SetupAttachment(Root);
	Bar->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	GrabZone = CreateDefaultSubobject<UCapsuleComponent>(TEXT("GrabZone"));
	GrabZone->SetupAttachment(Root);
	GrabZone->SetCollisionProfileName(TEXT("Trigger"));
	GrabZone->ShapeColor = FColor::Cyan;

	LaunchArrow = CreateDefaultSubobject<UArrowComponent>(TEXT("LaunchArrow"));
	LaunchArrow->SetupAttachment(Root);
	LaunchArrow->ArrowColor = FColor::Orange;
	LaunchArrow->bIsScreenSizeScaled = false;
}

void ALDSwingPole::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (PoleMesh)
	{
		Bar->SetStaticMesh(PoleMesh);
	}
	ComputeBar();

	if (bUseMeshAsIs && PoleMesh)
	{
		// Artist mesh at its own size, long side along Y, centred on the actor.
		Bar->EmptyOverrideMaterials();
		if (PoleMaterial)
		{
			Bar->SetMaterial(0, PoleMaterial);
		}
		Bar->SetRelativeScale3D(FVector::OneVector);
		Bar->SetRelativeRotation(MeshAsIsRotation);
		Bar->SetRelativeLocation(-MeshAsIsRotation.RotateVector(PoleMesh->GetBoundingBox().GetCenter()));
	}
	else
	{
		// Engine cylinder: 100 cm tall along Z, 100 cm wide. Lay it along Y.
		if (PoleMaterial)
		{
			Bar->SetMaterial(0, PoleMaterial);
		}
		Bar->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
		Bar->SetRelativeScale3D(FVector(0.12f, 0.12f, PoleLength / 100.f));
		Bar->SetRelativeLocation(FVector::ZeroVector);
	}

	// Grab zone: a capsule around the bar, reaching down to where the body hangs.
	GrabZone->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
	GrabZone->SetCapsuleSize(GrabRadius + 40.f, BarLength * 0.5f + GrabRadius);
	GrabZone->SetRelativeLocation(FVector(0.f, 0.f, -40.f));

	LaunchArrow->SetRelativeRotation(LaunchVector.Rotation());
	LaunchArrow->ArrowLength = FMath::Clamp(LaunchVector.Size() * 0.15f, 40.f, 300.f);
}

void ALDSwingPole::ComputeBar()
{
	if (bUseMeshAsIs && PoleMesh)
	{
		const FVector Size = PoleMesh->GetBoundingBox().GetSize();
		if (Size.Z >= Size.X && Size.Z >= Size.Y)
		{
			MeshAsIsRotation = FRotator(0.f, 0.f, 90.f); // modelled upright: lay Z along Y
			BarLength = Size.Z;
		}
		else if (Size.X >= Size.Y)
		{
			MeshAsIsRotation = FRotator(0.f, 90.f, 0.f); // modelled along X: turn to Y
			BarLength = Size.X;
		}
		else
		{
			MeshAsIsRotation = FRotator::ZeroRotator;
			BarLength = Size.Y;
		}
	}
	else
	{
		MeshAsIsRotation = FRotator::ZeroRotator;
		BarLength = PoleLength;
	}
}

void ALDSwingPole::BeginPlay()
{
	Super::BeginPlay();
	ComputeBar();
	GrabZone->OnComponentBeginOverlap.AddDynamic(this, &ALDSwingPole::HandleOverlap);
}

void ALDSwingPole::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (ALDCharacter* Character = Cast<ALDCharacter>(OtherActor))
	{
		TryGrab(Character);
	}
}

void ALDSwingPole::TryGrab(ALDCharacter* Character)
{
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	const double Now = GetWorld()->GetTimeSeconds();
	if (Holder.IsValid() || !Character->IsPlayerControlled() || !Move || !Move->IsFalling()
		|| Character->IsHanging() || (Now - LastReleaseTime) < RegrabCooldown)
	{
		return;
	}

	// Hang under the closest point along the bar.
	const FVector Local = GetActorTransform().InverseTransformPositionNoScale(Character->GetActorLocation());
	const float AlongBar = FMath::Clamp(Local.Y, -FMath::Max(BarLength * 0.5f - 30.f, 0.f), FMath::Max(BarLength * 0.5f - 30.f, 0.f));
	HangLocation = GetActorTransform().TransformPositionNoScale(FVector(0.f, AlongBar, -HangOffset));

	Holder = Character;
	HangTime = 0.f;
	Character->StartHang(this, HangLocation, FRotator(0.f, GetActorRotation().Yaw, 0.f));
	SetActorTickEnabled(true);
}

void ALDSwingPole::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ALDCharacter* Character = Holder.Get();
	if (!Character || !Character->IsHanging())
	{
		Holder.Reset();
		SetActorTickEnabled(false);
		return;
	}
	// Placeholder sway: swing gently back and forth along the launch direction.
	HangTime += DeltaSeconds;
	const FVector Sway = GetActorForwardVector() * FMath::Sin(HangTime * SwaySpeed) * SwayAmount;
	Character->SetActorLocation(HangLocation + Sway);
}

void ALDSwingPole::Release(ALDCharacter* Character, bool bLaunch)
{
	if (Holder.Get() != Character)
	{
		return;
	}
	Holder.Reset();
	SetActorTickEnabled(false);
	LastReleaseTime = GetWorld()->GetTimeSeconds();
	Character->StopHang(bLaunch ? GetActorTransform().TransformVectorNoScale(LaunchVector) : FVector::ZeroVector);
}
