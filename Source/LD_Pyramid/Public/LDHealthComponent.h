#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LDHealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLDHealthChangedSignature, int32, NewHealth, int32, Delta);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLDDiedSignature);

/**
 * Shared health for the player, enemies, crates and rocks.
 * Listens to the owner's Apply Damage events, so any damage source works.
 */
UCLASS(ClassGroup = (LD), meta = (BlueprintSpawnableComponent))
class LD_PYRAMID_API ULDHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULDHealthComponent();

	/** Player 3, enemy 2, crate 1, rock 3. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning", meta = (ClampMin = "1"))
	int32 MaxHealth = 3;

	/** Seconds after a hit during which further damage is ignored. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning", meta = (ClampMin = "0.0"))
	float InvulnerableTime = 0.2f;

	UPROPERTY(BlueprintAssignable, Category = "Health")
	FLDHealthChangedSignature OnDamaged;

	UPROPERTY(BlueprintAssignable, Category = "Health")
	FLDHealthChangedSignature OnHealed;

	UPROPERTY(BlueprintAssignable, Category = "Health")
	FLDDiedSignature OnDied;

	/** Returns true if the hit landed (not dead, not invulnerable). */
	UFUNCTION(BlueprintCallable, Category = "Health")
	bool TakeHit(int32 Amount = 1);

	/** Returns true if any health was restored. */
	UFUNCTION(BlueprintCallable, Category = "Health")
	bool Heal(int32 Amount = 1);

	/** Raises max health by Amount and fills the new hearts. Returns false if dead. */
	UFUNCTION(BlueprintCallable, Category = "Health")
	bool AddMaxHealth(int32 Amount = 1);

	/** Sets health directly (used on respawn). Does not fire events except OnHealed for UI refresh. */
	UFUNCTION(BlueprintCallable, Category = "Health")
	void SetHealth(int32 NewHealth);

	UFUNCTION(BlueprintPure, Category = "Health")
	int32 GetHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category = "Health")
	bool IsFull() const { return CurrentHealth >= MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "Health")
	bool IsDead() const { return CurrentHealth <= 0; }

	UFUNCTION(BlueprintPure, Category = "Health")
	bool IsInvulnerable() const;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser);

	UPROPERTY(VisibleInstanceOnly, Category = "Health")
	int32 CurrentHealth = 0;

	double LastHitTime = -1000.0;
};
