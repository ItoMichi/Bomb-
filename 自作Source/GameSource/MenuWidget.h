#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MenuWidget.generated.h"

class AGameFlowManager;
class UButton;

UCLASS(Abstract)
class BOMBACTION_API UMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UMenuWidget(const FObjectInitializer& ObjectInitializer);

	void InitializeFlow(AGameFlowManager* Manager);
	void FocusMenu();

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> StartButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ResumeButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> RetryButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> TitleButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> QuitButton;

private:
	UFUNCTION()
	void HandleStartClicked();

	UFUNCTION()
	void HandleResumeClicked();

	UFUNCTION()
	void HandleRetryClicked();

	UFUNCTION()
	void HandleTitleClicked();

	UFUNCTION()
	void HandleQuitClicked();

	TWeakObjectPtr<AGameFlowManager> FlowManager;
};
