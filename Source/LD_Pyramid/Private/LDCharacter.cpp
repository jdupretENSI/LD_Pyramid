#include "LDCharacter.h"
#include "LDHealthComponent.h"
#include "LDGameMode.h"
#include "LDSwingPole.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Engine/LocalPlayer.h"
#include "TimerManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Animation/AnimMontage.h"
#include "DrawDebugHelpers.h"

ALDCharacter::ALDCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -96.f), FRotator(0.f, -90.f, 0.f));

	// Normal locomotion along a fixed level direction (MovementYaw); the character faces where it walks.
	// The camera never rotates with it.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->bUseControllerDesiredRotation = false;
	Move->RotationRate = FRotator(0.f, 500.f, 0.f);
	Move->JumpZVelocity = 700.f;
	Move->GravityScale = 1.75f;
	Move->AirControl = 0.35f;
	Move->MaxWalkSpeed = 500.f;
	Move->MinAnalogWalkSpeed = 20.f;
	Move->BrakingDecelerationWalking = 2000.f;
	Move->BrakingDecelerationFalling = 1500.f;

	// Fixed high-angle camera: constant distance, constant pitch,
	// yaw follows the (never-changing) control rotation so stick-forward = screen-up.
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 1600.f;
	CameraBoom->SetRelativeRotation(FRotator(-55.f, 0.f, 0.f));
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritYaw = true;
	CameraBoom->bInheritRoll = false;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	Health = CreateDefaultSubobject<ULDHealthComponent>(TEXT("Health"));
	Health->MaxHealth = 3;
	Health->InvulnerableTime = 0.2f;
}

void ALDCharacter::BeginPlay()
{
	Super::BeginPlay();
	// Blueprints saved during the tank-control version may have this off.
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->bUseControllerDesiredRotation = false;
	Health->OnDamaged.AddDynamic(this, &ALDCharacter::HandleDamaged);
	Health->OnDied.AddDynamic(this, &ALDCharacter::HandleDied);
}

void ALDCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	if (const APlayerController* PC = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
			if (GameplayMappingContext)
			{
				Subsystem->AddMappingContext(GameplayMappingContext, 1);
			}
		}
	}
}

void ALDCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (MoveAction)
		{
			Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ALDCharacter::Move);
		}
		if (JumpAction)
		{
			Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ALDCharacter::JumpPressed);
			Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ALDCharacter::JumpReleased);
		}
		if (PunchAction)
		{
			Input->BindAction(PunchAction, ETriggerEvent::Started, this, &ALDCharacter::PunchPressed);
		}
	}
}

void ALDCharacter::Move(const FInputActionValue& Value)
{
	if (bInputLocked || !Controller || IsHanging())
	{
		return;
	}

	// Default third-person movement: relative to the camera's view (W = away from the camera).
	const FVector2D Axis = Value.Get<FVector2D>();
	const FRotator Basis(0.f, FollowCamera->GetComponentRotation().Yaw, 0.f);
	AddMovementInput(FRotationMatrix(Basis).GetUnitAxis(EAxis::X), Axis.Y);
	AddMovementInput(FRotationMatrix(Basis).GetUnitAxis(EAxis::Y), Axis.X);
}

void ALDCharacter::JumpPressed()
{
	if (ALDSwingPole* Pole = CurrentPole.Get())
	{
		Pole->Release(this, true);
		return;
	}
	if (!bInputLocked)
	{
		Jump();
	}
}

void ALDCharacter::JumpReleased()
{
	StopJumping();
}

void ALDCharacter::PunchPressed()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (bInputLocked || IsHanging() || Health->IsDead() || (Now - LastPunchTime) < PunchCooldown)
	{
		return;
	}
	LastPunchTime = Now;

	if (PunchMontage)
	{
		PlayAnimMontage(PunchMontage);
	}

	const FVector Center = GetActorLocation() + GetActorForwardVector() * PunchReach;

	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldStatic));
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldDynamic));
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_PhysicsBody));

	TArray<AActor*> Ignore;
	Ignore.Add(this);
	TArray<AActor*> Overlapped;
	UKismetSystemLibrary::SphereOverlapActors(this, Center, PunchRadius, ObjectTypes, nullptr, Ignore, Overlapped);

	bool bHitSomething = false;
	for (AActor* Target : Overlapped)
	{
		if (IsValid(Target) && Target->FindComponentByClass<ULDHealthComponent>())
		{
			UGameplayStatics::ApplyDamage(Target, PunchDamage, GetController(), this, nullptr);
			bHitSomething = true;
		}
	}

	if (bShowPunchDebug)
	{
		DrawDebugSphere(GetWorld(), Center, PunchRadius, 12, bHitSomething ? FColor::Red : FColor::Yellow, false, 0.25f);
	}
}

void ALDCharacter::StartHang(ALDSwingPole* Pole, const FVector& HangLocation, const FRotator& Facing)
{
	CurrentPole = Pole;
	StopJumping();
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	MoveComp->StopMovementImmediately();
	MoveComp->SetMovementMode(MOVE_Flying);
	SetActorLocationAndRotation(HangLocation, Facing, false, nullptr, ETeleportType::TeleportPhysics);
}

void ALDCharacter::StopHang(const FVector& LaunchVelocity)
{
	CurrentPole.Reset();
	GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	// Count the launch as the first jump, so the double jump is still available.
	ResetJumpState();
	if (!LaunchVelocity.IsNearlyZero())
	{
		LaunchCharacter(LaunchVelocity, true, true);
	}
}

void ALDCharacter::ApplyKnockback(FVector LaunchVelocity, bool bOverrideXY, bool bOverrideZ)
{
	LaunchCharacter(LaunchVelocity, bOverrideXY, bOverrideZ);
}

void ALDCharacter::HandleDamaged(int32 NewHealth, int32 Delta)
{
	if (NewHealth <= 0)
	{
		return; // HandleDied takes over.
	}

	// Hit-stun: no movement or jumping for the invulnerability window.
	bInputLocked = true;
	StopJumping();
	GetWorldTimerManager().SetTimer(HitStunTimer, this, &ALDCharacter::EndHitStun, FMath::Max(Health->InvulnerableTime, 0.01f), false);
	GetWorldTimerManager().SetTimer(FlashTimer, this, &ALDCharacter::TickFlash, FlashInterval, true);
}

void ALDCharacter::EndHitStun()
{
	bInputLocked = false;
	GetWorldTimerManager().ClearTimer(FlashTimer);
	GetMesh()->SetVisibility(true, true);
}

void ALDCharacter::TickFlash()
{
	GetMesh()->ToggleVisibility(true);
}

void ALDCharacter::HandleDied()
{
	if (ALDSwingPole* Pole = CurrentPole.Get())
	{
		Pole->Release(this, false);
	}
	bInputLocked = true;
	GetWorldTimerManager().ClearTimer(FlashTimer);
	GetWorldTimerManager().ClearTimer(HitStunTimer);

	// Placeholder death: ragdoll the mesh and stop moving.
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetVisibility(true, true);
	GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
	GetMesh()->SetSimulatePhysics(true);

	if (ALDGameMode* GM = GetWorld()->GetAuthGameMode<ALDGameMode>())
	{
		GM->HandlePlayerDeath(Controller);
	}
}

void ALDCharacter::LDDamage(int32 Amount)
{
	Health->TakeHit(Amount);
}

void ALDCharacter::LDHeal(int32 Amount)
{
	Health->Heal(Amount);
}

void ALDCharacter::LDKill()
{
	Health->InvulnerableTime = 0.f;
	Health->TakeHit(Health->GetHealth());
	Health->InvulnerableTime = 0.2f;
}
