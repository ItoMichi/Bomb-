#pragma once

#include "CoreMinimal.h"
#include "TimerManager.h"
#include "Components/ActorComponent.h"
#include "DestructionComponent.generated.h"

class AActor;
class UGeometryCollectionComponent;
class UMeshComponent;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BOMBACTION_API UDestructionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDestructionComponent();

	void Initialize(UMeshComponent* MeshActor, UGeometryCollectionComponent* GeometryActor);

	UFUNCTION(BlueprintCallable, Category = "Destruction")
	void Destruction();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction")
	TObjectPtr<UGeometryCollectionComponent> Geometry;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction")
	TObjectPtr<UMeshComponent> Mesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Destruction")
	float DestructionRadius = 1000.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Destruction")
	float DestructionVelocity = 1500.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Destruction")
	float Strain = 500000.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Destruction")
	int32 PropagationDepth = 10;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Destruction")
	float PropagationFactor = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Destruction")
	float DestroyDelay = 3.0f;

private:
	void DestroyOwner();

	UPROPERTY()
	TObjectPtr<AActor> Owner;

	FTimerHandle DestroyTimerHandle;
};
