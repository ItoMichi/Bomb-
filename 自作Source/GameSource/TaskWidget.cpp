#include "UI/TaskWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/TextBlock.h"

void UTaskWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!Slide) {return;}

	FWidgetAnimationDynamicEvent EndEvent;
	EndEvent.BindDynamic(this, &UTaskWidget::HandleSlideEnd);
	BindToAnimationFinished(Slide, EndEvent);
}

void UTaskWidget::NativeDestruct()
{
	Stop();
	Super::NativeDestruct();
}

void UTaskWidget::Show(const FText& Text)
{
	State = EPopupState::Showing;
	TaskText->SetText(Text);
	if (SuccessMark)
	{
		SuccessMark->SetVisibility(ESlateVisibility::Collapsed);
	}
	SetVisibility(ESlateVisibility::HitTestInvisible);
	OnShow();
	if (State != EPopupState::Showing) {return;}

	if (Slide && Slide->GetEndTime() > Slide->GetStartTime())
	{
		if (PlayAnimation(Slide, 0.0f, 1, EUMGSequencePlayMode::Forward, 1.0f, false)) {return;}
	}
	HandleSlideEnd();
}

void UTaskWidget::ShowSuccess()
{
	if (SuccessMark)
	{
		SuccessMark->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	OnSuccess();
}

void UTaskWidget::Hide()
{
	State = EPopupState::Hiding;
	if (Slide && Slide->GetEndTime() > Slide->GetStartTime())
	{
		if (PlayAnimation(Slide, 0.0f, 1, EUMGSequencePlayMode::Reverse, 1.0f, false)) {return;}
	}
	HandleSlideEnd();
}

void UTaskWidget::Stop()
{
	//終了通知より先に停止状態にする。
	State = EPopupState::Hidden;
	if (Slide)
	{
		StopAnimation(Slide);
	}
	SetVisibility(ESlateVisibility::Collapsed);
}

void UTaskWidget::HandleSlideEnd()
{
	if (State == EPopupState::Showing)
	{
		State = EPopupState::Visible;
		OnShown.Broadcast();
	}
	else if (State == EPopupState::Hiding)
	{
		State = EPopupState::Hidden;
		SetVisibility(ESlateVisibility::Collapsed);
		OnHidden.Broadcast();
	}
}