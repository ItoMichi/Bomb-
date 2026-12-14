// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BombDestructible.generated.h"

class UMeshComponent;
class UGeometryCollectionComponent;
class UHealthManagerComponent;
class UDestructionComponent;
class USceneComponent;

UENUM(BlueprintType)
enum class EDestructibleActorType : uint8
{
	Normal,
};

UENUM(BlueprintType)
enum class EItemType : uint8
{
	None,
	HealthHeal,
	GaugeHeal,

};

UCLASS()
class BOMBACTION_API ABombDestructible : public AActor
{
	GENERATED_BODY()

public:
	ABombDestructible();

	void DropItems();
	UFUNCTION()
	void OnDead();
protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Actor")
	EDestructibleActorType ActorType = EDestructibleActorType::Normal;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Destruction")
	float DestroyDelay = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Destruction")
	float BreakImpulsePower = 1000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Destruction")
	TSubclassOf<AActor> DestructionFieldClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Destruction")
	float FieldLifeSpan = 0.2f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Destruction")
	bool bIsDestroyed = false;

	UPROPERTY(EditAnywhere, Category = "DropItem")
	TSubclassOf<AActor> DropItemClass;

	UPROPERTY(EditAnywhere, Category = "DropItem")
	EItemType DropItem = EItemType::None;

	UPROPERTY(EditAnywhere, Category = "DropItem")
	bool CanDropItem = false;

	UPROPERTY(EditAnywhere, Category = "DropItem")
	float DropRate = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UMeshComponent* Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UGeometryCollectionComponent* Geometry;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UHealthManagerComponent* HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UDestructionComponent* DestructionComponent;

	UPROPERTY()
	USceneComponent* SceneComponent;
public:

private:

	bool bIsHitByRay = false;

};
