#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Tutorial/TutorialTask.h"
#include "TutorialComponent.generated.h"

class APlayerController;
class UTaskWidget;
class UUserWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTaskStarted, FName, Id);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTutorialEvent);

UENUM()
enum class ETutorialState : uint8
{
	Idle,
	Showing,
	Waiting,
	Success,
	Hiding,
	Finished,
	Stopped
};

UCLASS(ClassGroup = (Tutorial), meta = (BlueprintSpawnableComponent))
class BOMBACTION_API UTutorialComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTutorialComponent();

	//タスクを開始する。設定不正や開始中断時はfalse。
	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	bool Start(APlayerController* PlayerController);

	//実行中のタスクを停止する。
	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void Stop();

	//既知の未達成IDを記録する。新規受付時はtrue。
	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	bool CompleteTask(FName Id);

	UPROPERTY(BlueprintAssignable, Category = "Tutorial")
	FOnTaskStarted OnTaskStarted;

	UPROPERTY(BlueprintAssignable, Category = "Tutorial")
	FOnTutorialEvent OnFinished;

	UPROPERTY(BlueprintAssignable, Category = "Tutorial")
	FOnTutorialEvent OnStopped;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool IsRunning() const;
	void ShowTask();
	void HandleShown();
	void CheckTask();
	void HideTask();
	void HandleHidden();
	void NextTask();
	void RemoveWidget();
	void HandleRemoved(UUserWidget* OldWidget);

	UPROPERTY(EditAnywhere, Category = "Tutorial", meta = (TitleProperty = "Id"))
	TArray<FTutorialTask> Tasks;

	UPROPERTY(EditAnywhere, Category = "Tutorial")
	TSubclassOf<UTaskWidget> WidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UTaskWidget> Widget;

	UPROPERTY(VisibleInstanceOnly, Category = "Tutorial")
	ETutorialState State = ETutorialState::Idle;

	//開始時の設定を保持する。
	TArray<FTutorialTask> RunTasks;
	TSet<FName> CompletedIds;
	FTimerHandle Timer;
	int32 Index = INDEX_NONE;
	uint32 RunId = 0;
	bool bIsEndingPlay = false;
};