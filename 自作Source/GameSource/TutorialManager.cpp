#include "Game/TutorialManager.h"

#include "Actors/BombDestructible.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/BombComponent.h"
#include "Components/HealthManagerComponent.h"
#include "Components/InputComponent.h"
#include "Components/ModeManagerComponent.h"
#include "Components/TutorialComponent.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Player/BombPlayer.h"
#include "TimerManager.h"

namespace
{
	const FName ModeId(TEXT("ChangeMode"));
	const FName MoveId(TEXT("Move"));
	const FName HitId(TEXT("Hit"));
	const FName DestroyId(TEXT("Destroy"));
}

ATutorialManager::ATutorialManager()
{
	PrimaryActorTick.bCanEverTick = false;
	InputPriority = 10;
	Tutorial = CreateDefaultSubobject<UTutorialComponent>(TEXT("Tutorial"));
}

void ATutorialManager::BeginPlay()
{
	Super::BeginPlay();
	Controller = UGameplayStatics::GetPlayerController(this, 0);
	if (!Controller.IsValid() || GameMap.IsNull() || TitleMap.IsNull())
	{
		Fail(NSLOCTEXT("Tutorial", "InvalidSetup", "プレイヤーと遷移先マップの設定を確認してください。"));
		return;
	}

	UGameplayStatics::SetGamePaused(this, false);
	UWidgetBlueprintLibrary::SetInputMode_GameOnly(Controller.Get(), true);
	Controller->bShowMouseCursor = false;
	EnableInput(Controller.Get());
	InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ATutorialManager::Continue);
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ATutorialManager::ReturnToTitle);
	Controller->OnPossessedPawnChanged.AddUniqueDynamic(this, &ATutorialManager::HandlePawnChanged);
	Tutorial->OnTaskStarted.AddUniqueDynamic(this, &ATutorialManager::HandleTask);
	Tutorial->OnFinished.AddUniqueDynamic(this, &ATutorialManager::HandleFinished);
	Tutorial->OnStopped.AddUniqueDynamic(this, &ATutorialManager::HandleStopped);
	Timer = GetWorldTimerManager().SetTimerForNextTick(this, &ATutorialManager::InitializePlayer);
}

void ATutorialManager::InitializePlayer()
{
	if (State != ETutorialRunState::WaitingForPlayer) {return;}
	APawn* const Pawn = Controller->GetPawn();
	if (!IsValid(Pawn)) {return;}
	ABombPlayer* const NewPlayer = Cast<ABombPlayer>(Pawn);
	if (!NewPlayer)
	{
		Fail(NSLOCTEXT("Tutorial", "InvalidPawn", "操作対象をBP_BombPlayerに設定してください。"));
		return;
	}

	//PlayerのComponentを取得する。
	Player = NewPlayer;
	Mode = NewPlayer->FindComponentByClass<UModeManagerComponent>();
	Bomb = NewPlayer->FindComponentByClass<UBombComponent>();
	Health = NewPlayer->FindComponentByClass<UHealthManagerComponent>();
	if (Health->bIsDead)
	{
		Fail(NSLOCTEXT("Tutorial", "PlayerDead", "プレイヤーが倒れました。練習をやり直してください。"));
		return;
	}
	Mode->OnModeChanged.AddUniqueDynamic(this, &ATutorialManager::HandleMode);
	Bomb->OnPlayBomb.AddUniqueDynamic(this, &ATutorialManager::HandleMove);
	Health->OnDead.AddUniqueDynamic(this, &ATutorialManager::HandlePlayerDeath);
	State = ETutorialRunState::Running;
	if (!Tutorial->Start(Controller.Get()) && State == ETutorialRunState::Running)
	{
		Fail(NSLOCTEXT("Tutorial", "StartFailed", "タスクの設定を確認してください。"));
	}
}

void ATutorialManager::HandlePawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	if (State == ETutorialRunState::WaitingForPlayer)
	{
		GetWorldTimerManager().ClearTimer(Timer);
		Timer = GetWorldTimerManager().SetTimerForNextTick(this, &ATutorialManager::InitializePlayer);
	}
	else if (State == ETutorialRunState::Running && (!IsValid(NewPawn) || NewPawn != Player.Get()))
	{
		Fail(NSLOCTEXT("Tutorial", "PawnChanged", "操作対象が変更されました。練習をやり直してください。"));
	}
}

void ATutorialManager::HandleMode()
{
	if (State != ETutorialRunState::Running || !Mode->IsBombMode()) {return;}
	Tutorial->CompleteTask(ModeId);
}

void ATutorialManager::HandleMove()
{
	if (State != ETutorialRunState::Running || !Mode->IsBombMode() || Player->InputDirection.IsNearlyZero()) {return;}
	Tutorial->CompleteTask(MoveId);
}

void ATutorialManager::HandleTask(FName Id)
{
	if (State != ETutorialRunState::Running || bHasSpawnedTarget) {return;}
	if (Id != HitId && Id != DestroyId) {return;}
	SpawnTarget();
}

void ATutorialManager::SpawnTarget()
{
	if (!TargetClass || !IsValid(SpawnPoint))
	{
		Fail(NSLOCTEXT("Tutorial", "InvalidTargetSetup", "練習対象と出現位置を設定してください。"));
		return;
	}
	FActorSpawnParameters Parameters;
	Parameters.Owner = this;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	ABombDestructible* const NewTarget = GetWorld()->SpawnActor<ABombDestructible>(
		TargetClass, SpawnPoint->GetActorTransform(), Parameters);
	if (State != ETutorialRunState::Running)
	{
		if (IsValid(NewTarget))
		{
			NewTarget->Destroy();
		}
		return;
	}
	if (!IsValid(NewTarget))
	{
		Fail(NSLOCTEXT("Tutorial", "SpawnFailed", "練習対象を生成できませんでした。"));
		return;
	}
	Target = NewTarget;
	bHasSpawnedTarget = true;
	//対象のHP通知を接続する。
	TargetHealth = NewTarget->FindComponentByClass<UHealthManagerComponent>();
	LastHP = TargetHealth->CurrentHP;
	if (LastHP <= 0.0f || TargetHealth->bIsDead)
	{
		Fail(NSLOCTEXT("Tutorial", "InvalidTargetHealth", "練習対象のHPを正の値に設定してください。"));
		return;
	}
	TargetHealth->OnDamage.AddUniqueDynamic(this, &ATutorialManager::HandleHit);
	TargetHealth->OnDead.AddUniqueDynamic(this, &ATutorialManager::HandleTargetDeath);
	Target->OnDestroyed.AddUniqueDynamic(this, &ATutorialManager::HandleTargetRemoved);
}

void ATutorialManager::HandleHit()
{
	if (State != ETutorialRunState::Running) {return;}
	const float NewHP = TargetHealth->CurrentHP;
	const bool bHasDamage = NewHP < LastHP;
	LastHP = NewHP;
	if (!bHasDamage) {return;}
	Tutorial->CompleteTask(HitId);
}

void ATutorialManager::HandleTargetDeath()
{
	if (State != ETutorialRunState::Running) {return;}
	bIsTargetDead = true;
	Tutorial->CompleteTask(DestroyId);
}

void ATutorialManager::HandleTargetRemoved(AActor* DestroyedActor)
{
	if (State != ETutorialRunState::Running || bIsTargetDead) {return;}
	Fail(NSLOCTEXT("Tutorial", "TargetRemoved", "練習対象が削除されました。練習をやり直してください。"));
}

void ATutorialManager::HandlePlayerDeath()
{
	Fail(NSLOCTEXT("Tutorial", "PlayerDead", "プレイヤーが倒れました。練習をやり直してください。"));
}

void ATutorialManager::HandleFinished()
{
	if (State != ETutorialRunState::Running) {return;}
	State = ETutorialRunState::Completed;
	UnbindEvents();
	OnFinished();
}

void ATutorialManager::HandleStopped()
{
	if (State != ETutorialRunState::Running) {return;}
	Fail(NSLOCTEXT("Tutorial", "SequenceStopped", "練習が中断されました。やり直してください。"));
}

void ATutorialManager::Fail(const FText& Reason)
{
	if (State != ETutorialRunState::WaitingForPlayer && State != ETutorialRunState::Running) {return;}
	State = ETutorialRunState::Failed;
	UE_LOG(LogTemp, Warning, TEXT("[Tutorial] %s"), *Reason.ToString());
	UnbindEvents();
	Tutorial->Stop();
	if (State != ETutorialRunState::Failed) {return;}
	OnFailed(Reason);
}

void ATutorialManager::UnbindEvents()
{
	GetWorldTimerManager().ClearTimer(Timer);
	if (Controller.IsValid())
	{
		Controller->OnPossessedPawnChanged.RemoveDynamic(this, &ATutorialManager::HandlePawnChanged);
	}
	if (Mode.IsValid())
	{
		Mode->OnModeChanged.RemoveDynamic(this, &ATutorialManager::HandleMode);
	}
	if (Bomb.IsValid())
	{
		Bomb->OnPlayBomb.RemoveDynamic(this, &ATutorialManager::HandleMove);
	}
	if (Health.IsValid())
	{
		Health->OnDead.RemoveDynamic(this, &ATutorialManager::HandlePlayerDeath);
	}
	if (TargetHealth.IsValid())
	{
		TargetHealth->OnDamage.RemoveDynamic(this, &ATutorialManager::HandleHit);
		TargetHealth->OnDead.RemoveDynamic(this, &ATutorialManager::HandleTargetDeath);
	}
	if (Target.IsValid())
	{
		Target->OnDestroyed.RemoveDynamic(this, &ATutorialManager::HandleTargetRemoved);
	}
}

void ATutorialManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	State = ETutorialRunState::Stopped;
	UnbindEvents();
	Tutorial->OnTaskStarted.RemoveDynamic(this, &ATutorialManager::HandleTask);
	Tutorial->OnFinished.RemoveDynamic(this, &ATutorialManager::HandleFinished);
	Tutorial->OnStopped.RemoveDynamic(this, &ATutorialManager::HandleStopped);
	Tutorial->Stop();
	if (Controller.IsValid())
	{
		DisableInput(Controller.Get());
	}
	if (Target.IsValid())
	{
		Target->Destroy();
	}
	Super::EndPlay(EndPlayReason);
}

void ATutorialManager::Continue()
{
	if (State == ETutorialRunState::Completed)
	{
		OpenMap(GameMap);
	}
	else if (State == ETutorialRunState::Failed)
	{
		State = ETutorialRunState::Transitioning;
		const FString LevelName = UGameplayStatics::GetCurrentLevelName(this, true);
		UGameplayStatics::OpenLevel(this, FName(*LevelName));
	}
}

void ATutorialManager::ReturnToTitle()
{
	if (State != ETutorialRunState::Completed && State != ETutorialRunState::Failed) {return;}
	OpenMap(TitleMap);
}

void ATutorialManager::OpenMap(const TSoftObjectPtr<UWorld>& Map)
{
	if (Map.IsNull())
	{
		UE_LOG(LogTemp, Error, TEXT("[Tutorial] Destination map is missing."));
		return;
	}
	State = ETutorialRunState::Transitioning;
	UGameplayStatics::SetGamePaused(this, false);
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, Map);
}