#include "LDHUD.h"
#include "LDHealthComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace
{
	// 7 x 6 pixel heart.
	const TCHAR* HeartRows[] =
	{
		TEXT(".XX.XX."),
		TEXT("XXXXXXX"),
		TEXT("XXXXXXX"),
		TEXT(".XXXXX."),
		TEXT("..XXX.."),
		TEXT("...X..."),
	};
	constexpr int32 HeartWidth = 7;
	constexpr int32 HeartHeight = 6;
}

void ALDHUD::DrawHUD()
{
	Super::DrawHUD();

	const APlayerController* PC = GetOwningPlayerController();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	const ULDHealthComponent* Health = Pawn ? Pawn->FindComponentByClass<ULDHealthComponent>() : nullptr;
	if (!Health)
	{
		return;
	}

	const float HeartPixelsWide = HeartWidth * PixelSize;
	for (int32 i = 0; i < Health->MaxHealth; ++i)
	{
		const float X = Margin.X + i * (HeartPixelsWide + Spacing);
		const bool bFull = i < Health->GetHealth();
		// Dark outline, then fill.
		DrawHeart(X + 2.f, Margin.Y + 2.f, FLinearColor(0.f, 0.f, 0.f, 0.6f));
		DrawHeart(X, Margin.Y, bFull ? FullColor : EmptyColor);
	}
}

void ALDHUD::DrawHeart(float X, float Y, const FLinearColor& Color)
{
	for (int32 Row = 0; Row < HeartHeight; ++Row)
	{
		for (int32 Col = 0; Col < HeartWidth; ++Col)
		{
			if (HeartRows[Row][Col] == TEXT('X'))
			{
				DrawRect(Color, X + Col * PixelSize, Y + Row * PixelSize, PixelSize, PixelSize);
			}
		}
	}
}
