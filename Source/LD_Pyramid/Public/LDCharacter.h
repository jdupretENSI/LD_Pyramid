#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "LDCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UAnimMontage;
class ULDHealthComponent;
class ALDSwingPole;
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

	/** Swing pole support: hang still at a point until Jump is pressed. */
	void StartHang(ALDSwingPole* Pole, const FVector& HangLocation, const FRotator& Facing);
	void StopHang(const FVector& LaunchVelocity);

	UFUNCTION(BlueprintPure, Category = "Player")
	bool IsHanging() const { return CurrentPole.IsValid(); }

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
	void PunchPressed();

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

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> PunchAction;

	/** Feature-test mappings (punch, etc.), added on top of the template contexts. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> GameplayMappingContext;

	/** Degrees per second that A/D (Q/D, or the stick's left/right) turn the character. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Movement")
	float TurnRate = 220.f;

	/** Speed when backing up, as a fraction of forward speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning|Movement", meta = (ClampMin = "0", ClampMax = "1"))
	float BackwardSpeedScale = 0.6f;

	/** Distance in front of the character where the punch lands (cm). */
	UPROPERTY(EditDefaultsOnly, Category = "Tuning|Punch")
	float PunchReach = 120.f;

	UPROPERTY(EditDefaultsOnly, Category = "Tuning|Punch")
	float PunchRadius = 50.f;

	UPROPERTY(EditDefaultsOnly, Category = "Tuning|Punch")
	float PunchDamage = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "Tuning|Punch")
	float PunchCooldown = 0.4f;

	/** Draws the punch sphere: yellow on a miss, red on a hit. */
	UPROPERTY(EditDefaultsOnly, Category = "Tuning|Punch")
	bool bShowPunchDebug = true;

	/** Optional punch animation (e.g. the Mixamo one, retargeted to the mannequin). */
	UPROPERTY(EditDefaultsOnly, Category = "Tuning|Punch")
	TObjectPtr<UAnimMontage> PunchMontage;

	double LastPunchTime = -1000.0;

	TWeakObjectPtr<ALDSwingPole> CurrentPole;

	/** Seconds between visibility toggles while flashing after a hit. */
	UPROPERTY(EditDefaultsOnly, Category = "Tuning")
	float FlashInterval = 0.05f;

	bool bInputLocked = false;
	FTimerHandle HitStunTimer;
	FTimerHandle FlashTimer;
};
