#include "LDSwingPole.h"
#include "LDCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/ArrowComponent.h"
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

	// Engine cylinder: 100 cm tall along Z, 100 cm wide. Lay it along Y.
	if (PoleMesh)
	{
		Bar->SetStaticMesh(PoleMesh);
	}
	if (PoleMaterial)
	{
		Bar->SetMaterial(0, PoleMaterial);
	}
	Bar->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
	Bar->SetRelativeScale3D(FVector(0.12f, 0.12f, PoleLength / 100.f));

	// Grab zone: a capsule around the bar, reaching down to where the body hangs.
	GrabZone->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
	GrabZone->SetCapsuleSize(GrabRadius + 40.f, PoleLength * 0.5f + GrabRadius);
	GrabZone->SetRelativeLocation(FVector(0.f, 0.f, -40.f));

	LaunchArrow->SetRelativeRotation(LaunchVector.Rotation());
	LaunchArrow->ArrowLength = FMath::Clamp(LaunchVector.Size() * 0.15f, 40.f, 300.f);
}

void ALDSwingPole::BeginPlay()
{
	Super::BeginPlay();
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
	const float AlongBar = FMath::Clamp(Local.Y, -PoleLength * 0.5f + 30.f, PoleLength * 0.5f - 30.f);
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
