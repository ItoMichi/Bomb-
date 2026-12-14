#include "UI/MenuWidget.h"

#include "Components/Button.h"
#include "Game/GameFlowManager.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"

UMenuWidget::UMenuWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

void UMenuWidget::InitializeFlow(AGameFlowManager* Manager)
{
	FlowManager = Manager;
}

void UMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	//各画面に存在するボタンだけを接続し、同じWidgetの再表示では重複登録しない
	if (StartButton)
	{
		StartButton->OnClicked.AddUniqueDynamic(this, &UMenuWidget::HandleStartClicked);
	}

	if (ResumeButton)
	{
		ResumeButton->OnClicked.AddUniqueDynamic(this, &UMenuWidget::HandleResumeClicked);
	}

	if (RetryButton)
	{
		RetryButton->OnClicked.AddUniqueDynamic(this, &UMenuWidget::HandleRetryClicked);
	}

	if (TitleButton)
	{
		TitleButton->OnClicked.AddUniqueDynamic(this, &UMenuWidget::HandleTitleClicked);
	}

	if (QuitButton)
	{
		QuitButton->OnClicked.AddUniqueDynamic(this, &UMenuWidget::HandleQuitClicked);
	}
}

void UMenuWidget::FocusMenu()
{
	UButton* FocusButton = nullptr;

	if (StartButton)
	{
		FocusButton = StartButton;
	}
	else if (ResumeButton)
	{
		FocusButton = ResumeButton;
	}
	else if (RetryButton)
	{
		FocusButton = RetryButton;
	}
	else if (TitleButton)
	{
		FocusButton = TitleButton;
	}
	else if (QuitButton)
	{
		FocusButton = QuitButton;
	}

	if (FocusButton)
	{
		FocusButton->SetUserFocus(GetOwningPlayer());
	}
	else
	{
		SetUserFocus(GetOwningPlayer());
	}
}

FReply UMenuWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape && !InKeyEvent.IsRepeat() && FlowManager.IsValid())
	{
		if (FlowManager->GetCurrentState() == EGameFlowState::Paused)
		{
			FlowManager->ResumeGame();
			return FReply::Handled();
		}

		if (FlowManager->GetCurrentState() == EGameFlowState::Intro)
		{
			FlowManager->QuitGame();
			return FReply::Handled();
		}
	}

	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

void UMenuWidget::HandleStartClicked()
{
	if (!FlowManager.IsValid()) {return;}
	FlowManager->StartGame();
}

void UMenuWidget::HandleResumeClicked()
{
	if (!FlowManager.IsValid()) {return;}
	FlowManager->ResumeGame();
}

void UMenuWidget::HandleRetryClicked()
{
	if (!FlowManager.IsValid()) {return;}
	FlowManager->RetryGame();
}

void UMenuWidget::HandleTitleClicked()
{
	if (!FlowManager.IsValid()) {return;}
	FlowManager->ReturnToTitle();
}

void UMenuWidget::HandleQuitClicked()
{
	if (!FlowManager.IsValid()) {return;}
	FlowManager->QuitGame();
}
