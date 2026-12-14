#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TaskWidget.generated.h"

class UTextBlock;
class UWidgetAnimation;

DECLARE_MULTICAST_DELEGATE(FOnPopupFinished);

enum class EPopupState : uint8
{
	Hidden,
	Showing,
	Visible,
	Hiding
};

UCLASS(Abstract)
class BOMBACTION_API UTaskWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	//TutorialComponentから表示順に操作する。
	void Show(const FText& Text);
	void ShowSuccess();
	void Hide();
	void Stop();

	FOnPopupFinished OnShown;
	FOnPopupFinished OnHidden;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Tutorial|Presentation")
	void OnShow();

	UFUNCTION(BlueprintImplementableEvent, Category = "Tutorial|Presentation")
	void OnSuccess();

private:
	UFUNCTION()
	void HandleSlideEnd();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TaskText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> SuccessMark;

	UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Slide;

	EPopupState State = EPopupState::Hidden;
};