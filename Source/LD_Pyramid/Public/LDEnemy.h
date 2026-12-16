#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "LDEnemy.generated.h"

class ULDHealthComponent;
class UAnimSequenceBase;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class ALDEnemy;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLDEnemyDiedSignature, ALDEnemy*, Enemy);

/**
 * Minion / boss: walks to the player on the navmesh, flashes red as a warning,
 * then hits if the player is still in range. Dies into a ragdoll.
 * Animations are played directly (no anim BP): Idle / Walk loop if set, Attack on each attack.
 */
UCLASS()
class LD_PYRAMID_API ALDEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	ALDEnemy();

	/** Distance at which the enemy stops and attacks (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Attack")
	float AttackRange = 150.f;

	/** Red warning flash before the hit lands (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Attack")
	float WindUpTime = 0.5f;

	/** Pause between attacks (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Attack")
	float AttackInterval = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Attack")
	float AttackDamage = 1.f;

	/** Push given to the player on a hit (horizontal, up). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Attack")
	FVector2D HitKnockback = FVector2D(500.f, 300.f);

	/** Push the enemy takes when punched. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	float KnockbackTaken = 400.f;

	/** Seconds the body stays as a ragdoll before disappearing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	float RagdollTime = 5.f;

	/** Inactive enemies stand still (a pre-placed boss waits for its zone). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning")
	bool bStartActive = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	TObjectPtr<UAnimSequenceBase> IdleAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	TObjectPtr<UAnimSequenceBase> WalkAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	TObjectPtr<UAnimSequenceBase> AttackAnim;

	/** Translucent overlay with a "Color" parameter, used for the red / white flashes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	TObjectPtr<UMaterialInterface> FlashMaterial;

	UPROPERTY(BlueprintAssignable, Category = "Enemy")
	FLDEnemyDiedSignature OnEnemyDied;

	UFUNCTION(BlueprintCallable, Category = "Enemy")
	void SetActive(bool bNewActive);

	UFUNCTION(BlueprintPure, Category = "Enemy")
	bool IsDead() const;

	/** Back to its start point, alive and inactive (boss reset when the player dies mid-fight). */
	void ResetToStart();

	/** Spawned enemies are destroyed after the ragdoll; placed ones (bosses) just hide so they can reset. */
	bool bDestroyAfterDeath = false;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void HandleDamaged(int32 NewHealth, int32 Delta);

	UFUNCTION()
	void HandleDied();

	void Think();
	void StartAttack();
	void FinishAttack();
	void EndFlash();
	void FinishRagdoll();
	void Flash(const FLinearColor& Color, float Duration);
	void UpdateAnimation();
	APawn* GetPlayer() const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<ULDHealthComponent> Health;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> FlashMID;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> PlayingAnim;

	bool bActive = false;
	bool bAttacking = false;
	double NextAttackTime = 0.0;
	FTransform StartTransform;
	FVector MeshRelLocation;
	FRotator MeshRelRotation;
	FTimerHandle ThinkTimer;
	FTimerHandle AttackTimer;
	FTimerHandle FlashTimer;
	FTimerHandle RagdollTimer;
};
