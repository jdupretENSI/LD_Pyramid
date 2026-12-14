#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "LDHUD.generated.h"

/** Placeholder hearts drawn as pixel-art in the top-left corner. */
UCLASS()
class LD_PYRAMID_API ALDHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Tuning")
	float PixelSize = 6.f;

	UPROPERTY(EditDefaultsOnly, Category = "Tuning")
	FVector2D Margin = FVector2D(40.f, 40.f);

	UPROPERTY(EditDefaultsOnly, Category = "Tuning")
	float Spacing = 14.f;

	UPROPERTY(EditDefaultsOnly, Category = "Tuning")
	FLinearColor FullColor = FLinearColor(0.9f, 0.08f, 0.12f, 1.f);

	UPROPERTY(EditDefaultsOnly, Category = "Tuning")
	FLinearColor EmptyColor = FLinearColor(0.08f, 0.08f, 0.08f, 0.75f);

	void DrawHeart(float X, float Y, const FLinearColor& Color);
};
