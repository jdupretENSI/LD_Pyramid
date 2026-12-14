#include "LDGameMode.h"
#include "LD_Pyramid.h"
#include "LDCheckpointAware.h"
#include "LDHealthComponent.h"
#include "LDHUD.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "TimerManager.h"

ALDGameMode::ALDGameMode()
{
	HUDClass = ALDHUD::StaticClass();
}

void ALDGameMode::StartPlay()
{
	// First checkpoint = the level's PlayerStart.
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		CheckpointTransform = It->GetActorTransform();
		break;
	}

	Super::StartPlay();
	BroadcastCheckpointEvent(false);
}

void ALDGameMode::SaveCheckpoint(const FTransform& NewCheckpoint)
{
	CheckpointTransform = NewCheckpoint;
	UE_LOG(LogLD, Log, TEXT("Checkpoint saved at %s"), *NewCheckpoint.GetLocation().ToString());
	BroadcastCheckpointEvent(false);
}

void ALDGameMode::HandlePlayerDeath(AController* Controller)
{
	if (!Controller || bRespawnPending)
	{
		return;
	}

	bRespawnPending = true;
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateUObject(this, &ALDGameMode::RespawnPlayer, Controller), FMath::Max(RespawnDelay, 0.01f), false);
}

void ALDGameMode::RespawnPlayer(AController* Controller)
{
	bRespawnPending = false;
	if (!IsValid(Controller))
	{
		return;
	}

	// Keep the camera yaw the player had, whatever way the checkpoint faces.
	const FRotator KeptControlRotation = Controller->GetControlRotation();

	if (APawn* OldPawn = Controller->GetPawn())
	{
		Controller->UnPossess();
		OldPawn->Destroy();
	}

	// Restore the level before the new pawn appears.
	BroadcastCheckpointEvent(true);

	RestartPlayerAtTransform(Controller, CheckpointTransform);
	Controller->SetControlRotation(KeptControlRotation);

	if (APawn* NewPawn = Controller->GetPawn())
	{
		if (ULDHealthComponent* Health = NewPawn->FindComponentByClass<ULDHealthComponent>())
		{
			Health->SetHealth(RespawnHealth);
		}
	}
}

void ALDGameMode::BroadcastCheckpointEvent(bool bRestored)
{
	TArray<AActor*> Targets;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->GetClass()->ImplementsInterface(ULDCheckpointAware::StaticClass()))
		{
			Targets.Add(*It);
		}
	}

	for (AActor* Actor : Targets)
	{
		if (!IsValid(Actor))
		{
			continue;
		}
		if (bRestored)
		{
			ILDCheckpointAware::Execute_OnCheckpointRestored(Actor);
		}
		else
		{
			ILDCheckpointAware::Execute_OnCheckpointSaved(Actor);
		}
	}
}
