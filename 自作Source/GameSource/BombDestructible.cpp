// Fill out your copyright notice in the Description page of Project Settings.

#include "Actors/BombDestructible.h"
#include "Components/MeshComponent.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "Components/HealthManagerComponent.h"
#include "Components/DestructionComponent.h"
#include "Components/SceneComponent.h"

ABombDestructible::ABombDestructible()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Geometry = CreateDefaultSubobject<UGeometryCollectionComponent>(TEXT("Geometry"));
	HealthComponent = CreateDefaultSubobject<UHealthManagerComponent>(TEXT("HealthComponent"));
	DestructionComponent = CreateDefaultSubobject<UDestructionComponent>(TEXT("DestructionComponent"));
	SceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneComponent"));

	SetRootComponent(SceneComponent);
	Mesh->SetupAttachment(SceneComponent);
	Geometry->SetupAttachment(SceneComponent);
}

void ABombDestructible::BeginPlay()
{
	Super::BeginPlay();
	HealthComponent->OnDead.AddDynamic(this, &ABombDestructible::OnDead);

	DestructionComponent->Initialize(Mesh, Geometry);
}

void ABombDestructible::OnDead()
{
	DropItems();
	DestructionComponent->Destruction();
}

void ABombDestructible::DropItems()
{
	return;
}
