#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EnemyObjectSpawnComponent.generated.h"

class AActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnObjectSpawned, AActor*, SpawnedActor);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BOMBACTION_API UEnemyObjectSpawnComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEnemyObjectSpawnComponent();

	void SpawnObject(int32 SpawnCount);
	void AddObjects(int32 AddCount, int32 MaxCount);
	void DestroyAllObjects();

	UPROPERTY(BlueprintAssignable, Category = "Spawn")
	FOnObjectSpawned OnObjectSpawned;

protected:
	//生成する破壊オブジェクト候補
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawn")
	TArray<TSubclassOf<AActor>> ObjectClass;

	//所有Actorからの生成距離
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawn")
	float SpawnRadius = 500.0f;

private:
	TSubclassOf<AActor> GetRandomObjectClass() const;
	void ArrangeObjects();

	UFUNCTION()
	void OnSpawnedObjectDestroyed(AActor* DestroyedActor);

	TArray<TWeakObjectPtr<AActor>> SpawnedObjects;
	int32 CurrentObjectCount = 0;
};
