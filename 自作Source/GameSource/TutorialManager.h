#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TutorialManager.generated.h"

class ABombDestructible;
class ABombPlayer;
class APawn;
class APlayerController;
class ATargetPoint;
class UBombComponent;
class UHealthManagerComponent;
class UModeManagerComponent;
class UTutorialComponent;
class UWorld;

enum class ETutorialRunState : uint8
{
	WaitingForPlayer,
	Running,
	Completed,
	Failed,
	Transitioning,
	Stopped
};

UCLASS()
class BOMBACTION_API ATutorialManager : public AActor
{
	GENERATED_BODY()

public:
	ATutorialManager();

	//完了時は本編へ進み、失敗時はやり直す。
	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void Continue();

	//完了または失敗後にタイトルへ戻る。
	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void ReturnToTitle();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Tutorial|Presentation")
	void OnFinished();

	UFUNCTION(BlueprintImplementableEvent, Category = "Tutorial|Presentation")
	void OnFailed(const FText& Reason);

private:
	void InitializePlayer();
	void SpawnTarget();
	void UnbindEvents();
	void Fail(const FText& Reason);
	void OpenMap(const TSoftObjectPtr<UWorld>& Map);

	UFUNCTION()
	void HandlePawnChanged(APawn* OldPawn, APawn* NewPawn);

	UFUNCTION()
	void HandleMode();

	UFUNCTION()
	void HandleMove();

	UFUNCTION()
	void HandleHit();

	UFUNCTION()
	void HandleTargetDeath();

	UFUNCTION()
	void HandleTargetRemoved(AActor* DestroyedActor);

	UFUNCTION()
	void HandlePlayerDeath();

	UFUNCTION()
	void HandleTask(FName Id);

	UFUNCTION()
	void HandleFinished();

	UFUNCTION()
	void HandleStopped();

	UPROPERTY(VisibleAnywhere, Category = "Tutorial")
	TObjectPtr<UTutorialComponent> Tutorial;

	UPROPERTY(EditDefaultsOnly, Category = "Tutorial|Target")
	TSubclassOf<ABombDestructible> TargetClass;

	UPROPERTY(EditInstanceOnly, Category = "Tutorial|Target")
	TObjectPtr<ATargetPoint> SpawnPoint;

	UPROPERTY(EditDefaultsOnly, Category = "Tutorial|Maps")
	TSoftObjectPtr<UWorld> GameMap;

	UPROPERTY(EditDefaultsOnly, Category = "Tutorial|Maps")
	TSoftObjectPtr<UWorld> TitleMap;

	TWeakObjectPtr<APlayerController> Controller;
	TWeakObjectPtr<ABombPlayer> Player;
	TWeakObjectPtr<UModeManagerComponent> Mode;
	TWeakObjectPtr<UBombComponent> Bomb;
	TWeakObjectPtr<UHealthManagerComponent> Health;
	TWeakObjectPtr<ABombDestructible> Target;
	TWeakObjectPtr<UHealthManagerComponent> TargetHealth;
	FTimerHandle Timer;
	ETutorialRunState State = ETutorialRunState::WaitingForPlayer;
	float LastHP = 0.0f;
	bool bHasSpawnedTarget = false;
	bool bIsTargetDead = false;
};