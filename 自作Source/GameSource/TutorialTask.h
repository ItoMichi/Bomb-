#pragma once

#include "CoreMinimal.h"
#include "TutorialTask.generated.h"

USTRUCT(BlueprintType)
struct BOMBACTION_API FTutorialTask
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tutorial")
	FName Id = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tutorial")
	FText Text;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tutorial", meta = (ClampMin = "0.0", Units = "s"))
	float SuccessTime = 0.5f;
};