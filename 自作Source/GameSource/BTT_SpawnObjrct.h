#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTT_SpawnObjrct.generated.h"

UCLASS()
class BOMBACTION_API UBTT_SpawnObject : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTT_SpawnObject();

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
