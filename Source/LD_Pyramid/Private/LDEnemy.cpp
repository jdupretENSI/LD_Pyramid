#include "LDEnemy.h"
#include "LDHealthComponent.h"
#include "LDCharacter.h"
#include "AIController.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "DrawDebugHelpers.h"
#include "TimerManager.h"

ALDEnemy::ALDEnemy()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f; // only used to pick idle / walk animation

	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 360.f, 0.f);
	Move->MaxWalkSpeed = 300.f;

	GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	GetMesh()->SetCollisionProfileName(TEXT("CharacterMesh"));

	Health = CreateDefaultSubobject<ULDHealthComponent>(TEXT("Health"));
	Health->MaxHealth = 2;
	Health->InvulnerableTime = 0.2f;
}

void ALDEnemy::BeginPlay()
{
	Super::BeginPlay();
	StartTransform = GetActorTransform();
	MeshRelLocation = GetMesh()->GetRelativeLocation();
	MeshRelRotation = GetMesh()->GetRelativeRotation();

	Health->OnDamaged.AddDynamic(this, &ALDEnemy::HandleDamaged);
	Health->OnDied.AddDynamic(this, &ALDEnemy::HandleDied);

	if (FlashMaterial)
	{
		FlashMID = UMaterialInstanceDynamic::Create(FlashMaterial, this);
	}
	SetActive(bStartActive);
	UpdateAnimation();
}

APawn* ALDEnemy::GetPlayer() const
{
	return UGameplayStatics::GetPlayerPawn(this, 0);
}

bool ALDEnemy::IsDead() const
{
	return Health->IsDead();
}

void ALDEnemy::SetActive(bool bNewActive)
{
	bActive = bNewActive && !IsDead();
	if (bActive)
	{
		GetWorldTimerManager().SetTimer(ThinkTimer, this, &ALDEnemy::Think, 0.25f, true, FMath::FRand() * 0.25f);
	}
	else
	{
		GetWorldTimerManager().ClearTimer(ThinkTimer);
		if (AAIController* AI = Cast<AAIController>(GetController()))
		{
			AI->StopMovement();
		}
	}
}

void ALDEnemy::Think()
{
	APawn* Player = GetPlayer();
	AAIController* AI = Cast<AAIController>(GetController());
	if (!bActive || IsDead() || !AI || !Player || bAttacking)
	{
		return;
	}
	const ULDHealthComponent* PlayerHealth = Player->FindComponentByClass<ULDHealthComponent>();
	if (PlayerHealth && PlayerHealth->IsDead())
	{
		AI->StopMovement();
		return;
	}

	const float Dist = FVector::Dist2D(Player->GetActorLocation(), GetActorLocation());
	if (Dist > AttackRange * 0.9f)
	{
		// bStopOnOverlap = false: otherwise both capsule radii are added and it stops out of reach.
		AI->MoveToActor(Player, AttackRange * 0.5f, false);
	}
	else
	{
		AI->StopMovement();
		const FRotator Face = (Player->GetActorLocation() - GetActorLocation()).Rotation();
		SetActorRotation(FRotator(0.f, Face.Yaw, 0.f));
		if (GetWorld()->GetTimeSeconds() >= NextAttackTime)
		{
			StartAttack();
		}
	}
}

void ALDEnemy::StartAttack()
{
	bAttacking = true;
	if (AttackAnim)
	{
		PlayingAnim = AttackAnim;
		GetMesh()->PlayAnimation(AttackAnim, false);
	}
	// Warning: red flash plus an outline of the hurtbox.
	Flash(FLinearColor(1.f, 0.f, 0.f, 1.f), WindUpTime);
	const FVector Center = GetActorLocation() + GetActorForwardVector() * AttackRange * 0.5f;
	DrawDebugBox(GetWorld(), Center, FVector(AttackRange * 0.5f, AttackRange * 0.5f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),
		GetActorQuat(), FColor::Red, false, WindUpTime, 0, 2.f);
	GetWorldTimerManager().SetTimer(AttackTimer, this, &ALDEnemy::FinishAttack, FMath::Max(WindUpTime, 0.01f), false);
}

void ALDEnemy::FinishAttack()
{
	bAttacking = false;
	NextAttackTime = GetWorld()->GetTimeSeconds() + AttackInterval;
	if (IsDead())
	{
		return;
	}

	APawn* Player = GetPlayer();
	if (Player && FVector::Dist2D(Player->GetActorLocation(), GetActorLocation()) <= AttackRange + 30.f)
	{
		UGameplayStatics::ApplyDamage(Player, AttackDamage, GetController(), this, nullptr);
		if (ALDCharacter* Character = Cast<ALDCharacter>(Player))
		{
			const FVector Away = (Player->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
			Character->ApplyKnockback(Away * HitKnockback.X + FVector(0.f, 0.f, HitKnockback.Y));
		}
	}
}

void ALDEnemy::HandleDamaged(int32 NewHealth, int32 Delta)
{
	if (NewHealth <= 0)
	{
		return;
	}
	Flash(FLinearColor(1.f, 1.f, 1.f, 1.f), 0.15f);
	if (APawn* Player = GetPlayer())
	{
		const FVector Away = (GetActorLocation() - Player->GetActorLocation()).GetSafeNormal2D();
		LaunchCharacter(Away * KnockbackTaken + FVector(0.f, 0.f, 150.f), true, true);
	}
	// Getting hit while idle wakes the enemy up.
	if (!bActive)
	{
		SetActive(true);
	}
}

void ALDEnemy::HandleDied()
{
	SetActive(false);
	GetWorldTimerManager().ClearTimer(AttackTimer);
	bAttacking = false;
	EndFlash();

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
	GetMesh()->SetSimulatePhysics(true);
	if (APawn* Player = GetPlayer())
	{
		const FVector Away = (GetActorLocation() - Player->GetActorLocation()).GetSafeNormal2D();
		GetMesh()->AddImpulse(Away * 5000.f + FVector(0.f, 0.f, 2000.f), NAME_None, true);
	}
	GetWorldTimerManager().SetTimer(RagdollTimer, this, &ALDEnemy::FinishRagdoll, FMath::Max(RagdollTime, 0.01f), false);

	OnEnemyDied.Broadcast(this);
}

void ALDEnemy::FinishRagdoll()
{
	if (bDestroyAfterDeath)
	{
		Destroy();
		return;
	}
	GetMesh()->SetSimulatePhysics(false);
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
}

void ALDEnemy::ResetToStart()
{
	GetWorldTimerManager().ClearTimer(RagdollTimer);
	GetWorldTimerManager().ClearTimer(AttackTimer);
	bAttacking = false;
	EndFlash();

	USkeletalMeshComponent* MeshComp = GetMesh();
	MeshComp->SetSimulatePhysics(false);
	MeshComp->SetCollisionProfileName(TEXT("CharacterMesh"));
	MeshComp->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	MeshComp->SetRelativeLocationAndRotation(MeshRelLocation, MeshRelRotation);

	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SetActorTransform(StartTransform, false, nullptr, ETeleportType::ResetPhysics);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	Health->SetHealth(Health->MaxHealth);

	PlayingAnim = nullptr;
	SetActive(false);
	UpdateAnimation();
}

void ALDEnemy::Flash(const FLinearColor& Color, float Duration)
{
	if (!FlashMID)
	{
		return;
	}
	FlashMID->SetVectorParameterValue(TEXT("Color"), Color);
	GetMesh()->SetOverlayMaterial(FlashMID);
	GetWorldTimerManager().SetTimer(FlashTimer, this, &ALDEnemy::EndFlash, FMath::Max(Duration, 0.01f), false);
}

void ALDEnemy::EndFlash()
{
	GetMesh()->SetOverlayMaterial(nullptr);
}

void ALDEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!IsDead())
	{
		UpdateAnimation();
	}
}

void ALDEnemy::UpdateAnimation()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	// Let a running attack finish.
	if (PlayingAnim && PlayingAnim == AttackAnim && MeshComp->IsPlaying())
	{
		return;
	}

	const bool bMoving = GetVelocity().Size2D() > 20.f;
	UAnimSequenceBase* Wanted = bMoving && WalkAnim ? WalkAnim.Get() : IdleAnim.Get();
	if (Wanted)
	{
		if (PlayingAnim != Wanted)
		{
			PlayingAnim = Wanted;
			MeshComp->PlayAnimation(Wanted, true);
		}
	}
	else if (AttackAnim && PlayingAnim != nullptr)
	{
		// No idle / walk clip: hold the first frame of the attack as a stand-in pose.
		PlayingAnim = nullptr;
		MeshComp->PlayAnimation(AttackAnim, false);
		MeshComp->SetPosition(0.f, false);
		MeshComp->Stop();
	}
	else if (AttackAnim && !MeshComp->GetSingleNodeInstance())
	{
		MeshComp->PlayAnimation(AttackAnim, false);
		MeshComp->SetPosition(0.f, false);
		MeshComp->Stop();
	}
}
