#include "LDHealthComponent.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"

ULDHealthComponent::ULDHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void ULDHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = MaxHealth;
	if (AActor* Owner = GetOwner())
	{
		Owner->OnTakeAnyDamage.AddDynamic(this, &ULDHealthComponent::HandleAnyDamage);
	}
}

void ULDHealthComponent::HandleAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	if (Damage > 0.f)
	{
		TakeHit(FMath::Max(1, FMath::RoundToInt(Damage)));
	}
}

bool ULDHealthComponent::IsInvulnerable() const
{
	const UWorld* World = GetWorld();
	return World && (World->GetTimeSeconds() - LastHitTime) < InvulnerableTime;
}

bool ULDHealthComponent::TakeHit(int32 Amount)
{
	if (Amount <= 0 || IsDead() || IsInvulnerable())
	{
		return false;
	}

	LastHitTime = GetWorld()->GetTimeSeconds();
	const int32 Old = CurrentHealth;
	CurrentHealth = FMath::Clamp(CurrentHealth - Amount, 0, MaxHealth);
	OnDamaged.Broadcast(CurrentHealth, CurrentHealth - Old);

	if (CurrentHealth <= 0)
	{
		OnDied.Broadcast();
	}
	return true;
}

bool ULDHealthComponent::Heal(int32 Amount)
{
	if (Amount <= 0 || IsDead() || IsFull())
	{
		return false;
	}

	const int32 Old = CurrentHealth;
	CurrentHealth = FMath::Clamp(CurrentHealth + Amount, 0, MaxHealth);
	OnHealed.Broadcast(CurrentHealth, CurrentHealth - Old);
	return true;
}

bool ULDHealthComponent::AddMaxHealth(int32 Amount)
{
	if (Amount <= 0 || IsDead())
	{
		return false;
	}

	MaxHealth += Amount;
	const int32 Old = CurrentHealth;
	CurrentHealth = FMath::Clamp(CurrentHealth + Amount, 0, MaxHealth);
	OnHealed.Broadcast(CurrentHealth, CurrentHealth - Old);
	return true;
}

void ULDHealthComponent::SetHealth(int32 NewHealth)
{
	const int32 Old = CurrentHealth;
	CurrentHealth = FMath::Clamp(NewHealth, 0, MaxHealth);
	OnHealed.Broadcast(CurrentHealth, CurrentHealth - Old);
}
