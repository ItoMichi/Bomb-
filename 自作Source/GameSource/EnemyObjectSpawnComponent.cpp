#include "Components/EnemyObjectSpawnComponent.h"
#include "Engine/World.h"

UEnemyObjectSpawnComponent::UEnemyObjectSpawnComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UEnemyObjectSpawnComponent::SpawnObject(int32 SpawnCount)
{
	if (SpawnCount <= 0) {return;}
	if (ObjectClass.IsEmpty()) {return;}

	UWorld* const World = GetWorld();
	AActor* const Owner = GetOwner();
	if (!World || !Owner) {return;}

	//生成パラメータ設定
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = Owner;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	//円周上に指定数生成
	for (int32 i = 0; i < SpawnCount; ++i)
	{
		const TSubclassOf<AActor> SpawnClass = GetRandomObjectClass();
		if (!SpawnClass) {continue;}

		const float Angle = (2.0f * PI / SpawnCount) * i;
		const FVector Offset(FMath::Cos(Angle) * SpawnRadius, FMath::Sin(Angle) * SpawnRadius, 0.0f);
		const FVector SpawnLocation = Owner->GetActorLocation() + Offset;
		AActor* const SpawnedActor = World->SpawnActor<AActor>(SpawnClass, SpawnLocation, FRotator::ZeroRotator, SpawnParams);
		if (!IsValid(SpawnedActor)) {continue;}

		SpawnedObjects.Add(SpawnedActor);
		++CurrentObjectCount;
		SpawnedActor->OnDestroyed.AddDynamic(this, &UEnemyObjectSpawnComponent::OnSpawnedObjectDestroyed);
		OnObjectSpawned.Broadcast(SpawnedActor);
	}

	ArrangeObjects();
}

void UEnemyObjectSpawnComponent::AddObjects(int32 AddCount, int32 MaxCount)
{
	if (AddCount <= 0) {return;}
	if (CurrentObjectCount >= MaxCount) {return;}

	const int32 SpawnCount = FMath::Min(AddCount, MaxCount - CurrentObjectCount);
	SpawnObject(SpawnCount);
}

void UEnemyObjectSpawnComponent::DestroyAllObjects()
{
	//生成済みActorすべて破棄
	for (int32 i = 0; i < SpawnedObjects.Num(); ++i)
	{
		AActor* const Object = SpawnedObjects[i].Get();
		if (!Object) {continue;}

		Object->OnDestroyed.RemoveDynamic(this, &UEnemyObjectSpawnComponent::OnSpawnedObjectDestroyed);
		Object->Destroy();
	}

	SpawnedObjects.Empty();
	CurrentObjectCount = 0;
}

void UEnemyObjectSpawnComponent::ArrangeObjects()
{
	AActor* const Owner = GetOwner();
	if (!Owner) {return;}

	const int32 ObjectCount = SpawnedObjects.Num();
	if (ObjectCount <= 0) {return;}

	//生成数に合わせて円周上へ再配置
	for (int32 i = 0; i < ObjectCount; ++i)
	{
		AActor* const Object = SpawnedObjects[i].Get();
		if (!Object) {continue;}

		const float Angle = (2.0f * PI / ObjectCount) * i;
		const FVector Offset(FMath::Cos(Angle) * SpawnRadius, FMath::Sin(Angle) * SpawnRadius, 0.0f);
		Object->SetActorLocation(Owner->GetActorLocation() + Offset);
	}
}

TSubclassOf<AActor> UEnemyObjectSpawnComponent::GetRandomObjectClass() const
{
	if (ObjectClass.IsEmpty()) {return nullptr;}

	const int32 RandomIndex = FMath::RandRange(0, ObjectClass.Num() - 1);
	return ObjectClass[RandomIndex];
}

void UEnemyObjectSpawnComponent::OnSpawnedObjectDestroyed(AActor* DestroyedActor)
{
	const TWeakObjectPtr<AActor> DestroyedObject(DestroyedActor);
	SpawnedObjects.RemoveAll([&DestroyedObject](const TWeakObjectPtr<AActor>& Object)
	{
		return Object.HasSameIndexAndSerialNumber(DestroyedObject);
	});
	CurrentObjectCount = SpawnedObjects.Num();
}
