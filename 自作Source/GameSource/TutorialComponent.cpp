#include "Components/TutorialComponent.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "UI/TaskWidget.h"

namespace
{
	constexpr int32 PopupOrder = 50;
}

UTutorialComponent::UTutorialComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UTutorialComponent::Start(APlayerController* PlayerController)
{
	if (bIsEndingPlay || IsRunning()) {return false;}
	if (Tasks.IsEmpty() || (WidgetClass && !IsValid(PlayerController)))
	{
		UE_LOG(LogTemp, Error, TEXT("[Tutorial] Assign tasks and a controller for the popup."));
		return false;
	}

	TSet<FName> Ids;
	for (int32 i = 0; i < Tasks.Num(); ++i)
	{
		const FTutorialTask& Task = Tasks[i];
		if (Task.Id.IsNone() || Ids.Contains(Task.Id)
			|| !FMath::IsFinite(Task.SuccessTime) || Task.SuccessTime < 0.0f)
		{
			UE_LOG(LogTemp, Error, TEXT("[Tutorial] Invalid ID or duration at index %d."), i);
			return false;
		}
		Ids.Add(Task.Id);
	}

	++RunId;
	const uint32 SavedRunId = RunId;
	//実行用のデータを初期化する。
	RunTasks = Tasks;
	CompletedIds.Reset();
	Index = 0;
	State = ETutorialState::Showing;
	if (WidgetClass)
	{
		UTaskWidget* const NewWidget = CreateWidget<UTaskWidget>(PlayerController, WidgetClass);
		if (RunId != SavedRunId) {return false;}
		if (!NewWidget)
		{
			UE_LOG(LogTemp, Error, TEXT("[Tutorial] Failed to create popup."));
			Stop();
			return false;
		}
		Widget = NewWidget;
		Widget->OnShown.AddUObject(this, &UTutorialComponent::HandleShown);
		Widget->OnHidden.AddUObject(this, &UTutorialComponent::HandleHidden);
		Widget->OnNativeDestruct.AddUObject(this, &UTutorialComponent::HandleRemoved);
		Widget->SetVisibility(ESlateVisibility::Collapsed);
		Widget->AddToViewport(PopupOrder);
		if (RunId != SavedRunId) {return false;}
	}
	ShowTask();
	return RunId == SavedRunId;
}

void UTutorialComponent::Stop()
{
	if (!IsRunning()) {return;}
	State = ETutorialState::Stopped;
	++RunId;
	const uint32 SavedRunId = RunId;
	GetWorld()->GetTimerManager().ClearTimer(Timer);
	RemoveWidget();
	if (RunId != SavedRunId) {return;}
	OnStopped.Broadcast();
}

void UTutorialComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	bIsEndingPlay = true;
	++RunId;
	Stop();
	Super::EndPlay(EndPlayReason);
}

bool UTutorialComponent::IsRunning() const
{
	return State == ETutorialState::Showing || State == ETutorialState::Waiting
		|| State == ETutorialState::Success || State == ETutorialState::Hiding;
}

bool UTutorialComponent::CompleteTask(FName Id)
{
	if (!IsRunning() || CompletedIds.Contains(Id)) {return false;}
	bool bHasTask = false;
	for (int32 i = 0; i < RunTasks.Num(); ++i)
	{
		if (RunTasks[i].Id == Id)
		{
			bHasTask = true;
			break;
		}
	}
	if (!bHasTask) {return false;}
	CompletedIds.Add(Id);
	CheckTask();
	return true;
}

void UTutorialComponent::ShowTask()
{
	State = ETutorialState::Showing;
	const uint32 SavedRunId = RunId;
	OnTaskStarted.Broadcast(RunTasks[Index].Id);
	//通知後の状態を確認する。
	if (RunId != SavedRunId) {return;}
	if (Widget)
	{
		Widget->Show(RunTasks[Index].Text);
	}
	else
	{
		HandleShown();
	}
}

void UTutorialComponent::HandleShown()
{
	if (State != ETutorialState::Showing) {return;}
	State = ETutorialState::Waiting;
	CheckTask();
}

void UTutorialComponent::CheckTask()
{
	if (State != ETutorialState::Waiting) {return;}
	const FTutorialTask& Task = RunTasks[Index];
	if (!CompletedIds.Contains(Task.Id)) {return;}
	State = ETutorialState::Success;
	if (Task.SuccessTime > 0.0f)
	{
		GetWorld()->GetTimerManager().SetTimer(Timer, this, &UTutorialComponent::HideTask, Task.SuccessTime, false);
	}
	else
	{
		Timer = GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UTutorialComponent::HideTask);
	}
	if (Widget)
	{
		Widget->ShowSuccess();
	}
}

void UTutorialComponent::HideTask()
{
	if (State != ETutorialState::Success) {return;}
	State = ETutorialState::Hiding;
	if (Widget)
	{
		Widget->Hide();
	}
	else
	{
		HandleHidden();
	}
}

void UTutorialComponent::HandleHidden()
{
	if (State != ETutorialState::Hiding) {return;}
	//次のフレームでタスクを切り替える。
	Timer = GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UTutorialComponent::NextTask);
}

void UTutorialComponent::NextTask()
{
	if (State != ETutorialState::Hiding) {return;}
	++Index;
	if (Index < RunTasks.Num())
	{
		ShowTask();
		return;
	}
	State = ETutorialState::Finished;
	const uint32 SavedRunId = RunId;
	RemoveWidget();
	if (RunId != SavedRunId) {return;}
	OnFinished.Broadcast();
}

void UTutorialComponent::RemoveWidget()
{
	if (!Widget) {return;}
	UTaskWidget* const OldWidget = Widget;
	Widget = nullptr;
	OldWidget->OnShown.RemoveAll(this);
	OldWidget->OnHidden.RemoveAll(this);
	OldWidget->OnNativeDestruct.RemoveAll(this);
	OldWidget->Stop();
	OldWidget->RemoveFromParent();
}

void UTutorialComponent::HandleRemoved(UUserWidget* OldWidget)
{
	if (OldWidget != Widget) {return;}
	Stop();
}