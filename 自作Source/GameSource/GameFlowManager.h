#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFlowManager.generated.h"

class AEnemyTyphoon;
class APawn;
class APlayerController;
class UMenuWidget;
class UHealthManagerComponent;
class UUserWidget;
class UWorld;

UENUM(BlueprintType)
enum class EGameFlowState : uint8
{
	Intro,
	Playing,
	Paused,
	GameOver,
	GameClear,
	GameOverPresentation,
	GameClearPresentation,
	Transitioning
};

UCLASS()
class BOMBACTION_API AGameFlowManager : public AActor
{
	GENERATED_BODY()

public:
	AGameFlowManager();

	UFUNCTION(BlueprintCallable, Category = "GameFlow")
	void StartGame();

	UFUNCTION(BlueprintCallable, Category = "GameFlow")
	void PauseGame();

	UFUNCTION(BlueprintCallable, Category = "GameFlow")
	void ResumeGame();

	UFUNCTION(BlueprintCallable, Category = "GameFlow")
	void GameOver();

	UFUNCTION(BlueprintCallable, Category = "GameFlow")
	void GameClear();

	UFUNCTION(BlueprintCallable, Category = "GameFlow")
	void RetryGame();

	UFUNCTION(BlueprintCallable, Category = "GameFlow")
	void ReturnToTitle();

	UFUNCTION(BlueprintCallable, Category = "GameFlow")
	void QuitGame();

	UFUNCTION(BlueprintPure, Category = "GameFlow")
	EGameFlowState GetCurrentState() const { return CurrentState; }

	UFUNCTION(BlueprintImplementableEvent, Category = "GameFlow|Presentation")
	void OnStartGame();

	UFUNCTION(BlueprintImplementableEvent, Category = "GameFlow|Presentation")
	void OnPauseGame();

	UFUNCTION(BlueprintImplementableEvent, Category = "GameFlow|Presentation")
	void OnResumeGame();

	UFUNCTION(BlueprintImplementableEvent, Category = "GameFlow|Presentation")
	void OnGameOver();

	UFUNCTION(BlueprintImplementableEvent, Category = "GameFlow|Presentation")
	void OnGameClear();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditInstanceOnly, Category = "GameFlow|Setup")
	bool bIsTitleLevel = false;

	UPROPERTY(EditInstanceOnly, Category = "GameFlow|Setup")
	TObjectPtr<AEnemyTyphoon> ClearTarget;

	UPROPERTY(EditDefaultsOnly, Category = "GameFlow|Maps")
	TSoftObjectPtr<UWorld> GameplayMap;

	UPROPERTY(EditDefaultsOnly, Category = "GameFlow|Maps")
	TSoftObjectPtr<UWorld> TitleMap;

	UPROPERTY(EditDefaultsOnly, Category = "GameFlow|Widgets")
	TSubclassOf<UMenuWidget> TitleMenuClass;

	UPROPERTY(EditDefaultsOnly, Category = "GameFlow|Widgets")
	TSubclassOf<UMenuWidget> PauseMenuClass;

	UPROPERTY(EditDefaultsOnly, Category = "GameFlow|Widgets")
	TSubclassOf<UMenuWidget> GameOverMenuClass;

	UPROPERTY(EditDefaultsOnly, Category = "GameFlow|Widgets")
	TSubclassOf<UMenuWidget> ClearMenuClass;

	UPROPERTY(EditDefaultsOnly, Category = "GameFlow|Widgets")
	TSubclassOf<UUserWidget> HUDWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "GameFlow|Presentation", meta = (ClampMin = "0.0", Units = "s"))
	float GameOverDisplayDelay = 1.2f;

	UPROPERTY(EditDefaultsOnly, Category = "GameFlow|Presentation", meta = (ClampMin = "0.0", Units = "s"))
	float ClearDisplayDelay = 2.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "GameFlow")
	EGameFlowState CurrentState = EGameFlowState::Intro;

private:
	UFUNCTION()
	void HandlePawnChanged(APawn* OldPawn, APawn* NewPawn);

	void TogglePause();
	void BeginResult(bool bCleared);
	void ShowResult();
	bool ShowMenu(TSubclassOf<UMenuWidget> MenuClass);
	void RemoveMenu();
	void SetPlayingInput();
	void OpenMap(const TSoftObjectPtr<UWorld>& Map);

	UPROPERTY(Transient)
	TObjectPtr<UMenuWidget> MenuInstance;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> HUDInstance;

	TWeakObjectPtr<APlayerController> PlayerController;
	TWeakObjectPtr<UHealthManagerComponent> PlayerHealth;
	TWeakObjectPtr<UHealthManagerComponent> BossHealth;
	FTimerHandle ResultTimerHandle;
};
