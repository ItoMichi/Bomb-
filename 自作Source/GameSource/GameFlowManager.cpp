#include "Game/GameFlowManager.h"

#include "AIController.h"
#include "BrainComponent.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/HealthManagerComponent.h"
#include "Components/InputComponent.h"
#include "Enemy/EnemyTyphoon.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TimerManager.h"
#include "UI/MenuWidget.h"

AGameFlowManager::AGameFlowManager()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AGameFlowManager::BeginPlay()
{
	Super::BeginPlay();

	PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (!PlayerController.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("[GameFlow] Local PlayerController is missing."));
		return;
	}

	UGameplayStatics::SetGamePaused(this, false);

	if (bIsTitleLevel)
	{
		CurrentState = EGameFlowState::Intro;
		ShowMenu(TitleMenuClass);
		return;
	}

	CurrentState = EGameFlowState::Playing;
	SetPlayingInput();

	//Pawnの生成順に依存せず、操作対象が変わった時にも死亡通知を接続する
	PlayerController->OnPossessedPawnChanged.AddUniqueDynamic(this, &AGameFlowManager::HandlePawnChanged);
	HandlePawnChanged(nullptr, PlayerController->GetPawn());

	if (IsValid(ClearTarget))
	{
		BossHealth = ClearTarget->FindComponentByClass<UHealthManagerComponent>();
		if (BossHealth.IsValid())
		{
			BossHealth->OnDead.AddUniqueDynamic(this, &AGameFlowManager::GameClear);
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("[GameFlow] ClearTarget has no HealthManagerComponent."));
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[GameFlow] Assign ClearTarget on the level instance."));
	}

	EnableInput(PlayerController.Get());
	FInputKeyBinding& PauseBinding = InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AGameFlowManager::TogglePause);
	PauseBinding.bExecuteWhenPaused = true;

	if (HUDWidgetClass)
	{
		HUDInstance = CreateWidget<UUserWidget>(PlayerController.Get(), HUDWidgetClass);
		if (HUDInstance)
		{
			HUDInstance->AddToViewport(0);
		}
	}

	OnStartGame();
}

void AGameFlowManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(ResultTimerHandle);

	if (PlayerController.IsValid())
	{
		PlayerController->OnPossessedPawnChanged.RemoveDynamic(this, &AGameFlowManager::HandlePawnChanged);
		DisableInput(PlayerController.Get());
	}

	if (PlayerHealth.IsValid())
	{
		PlayerHealth->OnDead.RemoveDynamic(this, &AGameFlowManager::GameOver);
	}

	if (BossHealth.IsValid())
	{
		BossHealth->OnDead.RemoveDynamic(this, &AGameFlowManager::GameClear);
	}

	RemoveMenu();

	if (HUDInstance)
	{
		HUDInstance->RemoveFromParent();
		HUDInstance = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

void AGameFlowManager::HandlePawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	if (PlayerHealth.IsValid())
	{
		PlayerHealth->OnDead.RemoveDynamic(this, &AGameFlowManager::GameOver);
	}

	PlayerHealth.Reset();
	if (!IsValid(NewPawn)) {return;}

	PlayerHealth = NewPawn->FindComponentByClass<UHealthManagerComponent>();
	if (PlayerHealth.IsValid())
	{
		PlayerHealth->OnDead.AddUniqueDynamic(this, &AGameFlowManager::GameOver);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[GameFlow] Player Pawn has no HealthManagerComponent."));
	}
}

void AGameFlowManager::StartGame()
{
	if (CurrentState != EGameFlowState::Intro) {return;}
	OpenMap(GameplayMap);
}

void AGameFlowManager::TogglePause()
{
	if (CurrentState == EGameFlowState::Playing)
	{
		PauseGame();
	}
	else if (CurrentState == EGameFlowState::Paused)
	{
		ResumeGame();
	}
}

void AGameFlowManager::PauseGame()
{
	if (CurrentState != EGameFlowState::Playing) {return;}

	if (!UGameplayStatics::SetGamePaused(this, true)) {return;}

	CurrentState = EGameFlowState::Paused;
	if (!ShowMenu(PauseMenuClass))
	{
		if (UGameplayStatics::SetGamePaused(this, false))
		{
			CurrentState = EGameFlowState::Playing;
		}
		return;
	}

	if (CurrentState == EGameFlowState::Paused)
	{
		OnPauseGame();
	}
}

void AGameFlowManager::ResumeGame()
{
	if (CurrentState != EGameFlowState::Paused) {return;}
	if (!UGameplayStatics::SetGamePaused(this, false)) {return;}

	CurrentState = EGameFlowState::Playing;
	RemoveMenu();
	SetPlayingInput();
	OnResumeGame();
}

void AGameFlowManager::GameOver()
{
	BeginResult(false);
}

void AGameFlowManager::GameClear()
{
	BeginResult(true);
}

void AGameFlowManager::BeginResult(bool bCleared)
{
	if (CurrentState != EGameFlowState::Playing) {return;}

	float DisplayDelay = GameOverDisplayDelay;
	CurrentState = EGameFlowState::GameOverPresentation;

	if (bCleared)
	{
		DisplayDelay = ClearDisplayDelay;
		CurrentState = EGameFlowState::GameClearPresentation;
	}

	if (HUDInstance)
	{
		HUDInstance->SetVisibility(ESlateVisibility::Collapsed);
	}

	//結果演出中プレイヤー操作停止
	if (PlayerController.IsValid())
	{
		APawn* PlayerPawn = PlayerController->GetPawn();
		if (IsValid(PlayerPawn))
		{
			PlayerPawn->DisableInput(PlayerController.Get());
			PlayerPawn->SetCanBeDamaged(false);
		}

		UWidgetBlueprintLibrary::SetInputMode_UIOnlyEx(PlayerController.Get(), nullptr, EMouseLockMode::DoNotLock, true);
		PlayerController->bShowMouseCursor = false;
	}

	if (IsValid(ClearTarget))
	{
		AAIController* BossController = Cast<AAIController>(ClearTarget->GetController());
		if (BossController && BossController->GetBrainComponent())
		{
			BossController->GetBrainComponent()->StopLogic(TEXT("Match ended"));
		}

		ClearTarget->StopPhaseAttacks();
	}

	//死亡中、結果画面を開かない
	if (DisplayDelay <= 0.0f)
	{
		ResultTimerHandle = GetWorldTimerManager().SetTimerForNextTick(this, &AGameFlowManager::ShowResult);
	}
	else
	{
		GetWorldTimerManager().SetTimer(ResultTimerHandle, this, &AGameFlowManager::ShowResult, DisplayDelay, false);
	}

	if (bCleared)
	{
		OnGameClear();
	}
	else
	{
		OnGameOver();
	}
}

void AGameFlowManager::ShowResult()
{
	TSubclassOf<UMenuWidget> ResultClass;

	if (CurrentState == EGameFlowState::GameOverPresentation)
	{
		CurrentState = EGameFlowState::GameOver;
		ResultClass = GameOverMenuClass;
	}
	else if (CurrentState == EGameFlowState::GameClearPresentation)
	{
		CurrentState = EGameFlowState::GameClear;
		ResultClass = ClearMenuClass;
	}
	else
	{
		return;
	}

	UGameplayStatics::SetGamePaused(this, true);
	ShowMenu(ResultClass);
}

bool AGameFlowManager::ShowMenu(TSubclassOf<UMenuWidget> MenuClass)
{
	if (!MenuClass || !PlayerController.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("[GameFlow] Menu class or PlayerController is missing."));
		return false;
	}

	UMenuWidget* NewMenu = CreateWidget<UMenuWidget>(PlayerController.Get(), MenuClass);
	if (!NewMenu)
	{
		UE_LOG(LogTemp, Error, TEXT("[GameFlow] Failed to create menu."));
		return false;
	}

	RemoveMenu();
	MenuInstance = NewMenu;
	MenuInstance->InitializeFlow(this);
	MenuInstance->AddToViewport(100);

	UWidgetBlueprintLibrary::SetInputMode_UIOnlyEx(PlayerController.Get(), MenuInstance, EMouseLockMode::DoNotLock, true);
	PlayerController->bShowMouseCursor = true;
	MenuInstance->FocusMenu();
	return true;
}

void AGameFlowManager::RemoveMenu()
{
	if (!MenuInstance) {return;}

	MenuInstance->RemoveFromParent();
	MenuInstance = nullptr;
}

void AGameFlowManager::SetPlayingInput()
{
	if (!PlayerController.IsValid()) {return;}

	UWidgetBlueprintLibrary::SetInputMode_GameOnly(PlayerController.Get(), true);
	PlayerController->bShowMouseCursor = false;
}

void AGameFlowManager::RetryGame()
{
	if (CurrentState != EGameFlowState::GameOver && CurrentState != EGameFlowState::GameClear) {return;}
	OpenMap(GameplayMap);
}

void AGameFlowManager::ReturnToTitle()
{
	if (CurrentState == EGameFlowState::Intro || CurrentState == EGameFlowState::Transitioning) {return;}
	OpenMap(TitleMap);
}

void AGameFlowManager::OpenMap(const TSoftObjectPtr<UWorld>& Map)
{
	if (Map.IsNull())
	{
		UE_LOG(LogTemp, Error, TEXT("[GameFlow] Assign GameplayMap and TitleMap."));
		return;
	}

	CurrentState = EGameFlowState::Transitioning;
	GetWorldTimerManager().ClearTimer(ResultTimerHandle);

	if (MenuInstance)
	{
		MenuInstance->SetIsEnabled(false);
	}

	UGameplayStatics::SetGamePaused(this, false);
	SetPlayingInput();
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, Map);
}

void AGameFlowManager::QuitGame()
{
	if (CurrentState == EGameFlowState::Transitioning) {return;}
	UKismetSystemLibrary::QuitGame(this, PlayerController.Get(), EQuitPreference::Quit, false);
}
