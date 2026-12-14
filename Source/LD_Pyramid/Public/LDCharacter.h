#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "LDCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class ULDHealthComponent;
struct FInputActionValue;

/**
 * Player character for the feature test level: fixed high-angle camera,
 * 3 hearts, hit-stun and checkpoint respawn.
 */
UCLASS()
class LD_PYRAMID_API ALDCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ALDCharacter();

	/** Pushes the character, e.g. from spikes or enemy hits. */
	UFUNCTION(BlueprintCallable, Category = "Player")
	void ApplyKnockback(FVector LaunchVelocity, bool bOverrideXY = true, bool bOverrideZ = true);

	UFUNCTION(BlueprintPure, Category = "Player")
	bool IsInputLocked() const { return bInputLocked; }

	UFUNCTION(BlueprintPure, Category = "Player")
	ULDHealthComponent* GetHealth() const { return Health; }

	// Console helpers for testing: LDDamage 1, LDHeal 1, LDKill
	UFUNCTION(Exec)
	void LDDamage(int32 Amount = 1);

	UFUNCTION(Exec)
	void LDHeal(int32 Amount = 1);

	UFUNCTION(Exec)
	void LDKill();

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyControllerChanged() override;

	void Move(const FInputActionValue& Value);
	void JumpPressed();
	void JumpReleased();

	UFUNCTION()
	void HandleDamaged(int32 NewHealth, int32 Delta);

	UFUNCTION()
	void HandleDied();

	void EndHitStun();
	void TickFlash();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<ULDHealthComponent> Health;

	/** Optional: added on possession. The template player controller also adds IMC_Default. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	/** Seconds between visibility toggles while flashing after a hit. */
	UPROPERTY(EditDefaultsOnly, Category = "Tuning")
	float FlashInterval = 0.05f;

	bool bInputLocked = false;
	FTimerHandle HitStunTimer;
	FTimerHandle FlashTimer;
};
