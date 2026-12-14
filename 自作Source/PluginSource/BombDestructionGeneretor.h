// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class AActor;
class ABrush;
class FUICommandList;
class IMeshMergeUtilities;
class UGeometryCollection;
class UPrimitiveComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UWorld;

class FBombDestructionGeneretorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	void PluginButtonClicked();

private:
	void RegisterMenus();
	void EnsureAssetDirectories() const;
	void CollectSelectedActors(const TArray<AActor*>& SelectedActors, UWorld* World, IMeshMergeUtilities& MeshMergeUtilities, TArray<UPrimitiveComponent*>& OutComponentsToMerge, TArray<ABrush*>& OutSelectedBrushes, TArray<AActor*>& OutTemporaryMeshActors, TArray<FString>& OutTemporaryAssetPaths);
	void ConvertBrushesToTemporaryMeshes(const TArray<ABrush*>& SelectedBrushes, UWorld* World, TArray<UPrimitiveComponent*>& OutComponentsToMerge, TArray<AActor*>& OutTemporaryMeshActors, TArray<FString>& OutTemporaryAssetPaths);
	UStaticMesh* CreateMergedStaticMesh(const TArray<UPrimitiveComponent*>& ComponentsToMerge, UWorld* World, IMeshMergeUtilities& MeshMergeUtilities, const FString& BaseName);
	void ShowSuccessNotification(const FString& BaseName) const;
	bool ShowAssetNameDialog(FString& OutBaseName);
	FString NormalizeAssetBaseName(const FString& BaseName) const;
	FString MakeUniqueAssetBaseName(const FString& BaseName) const;
	void CleanupTemporaryAssets(const TArray<AActor*>& TemporaryMeshActors, const TArray<FString>& TemporaryAssetPaths);
	void CenterStaticMeshPivot(UStaticMesh* StaticMesh);
	void SetupStaticMeshCollision(UStaticMesh* StaticMesh);
	void AlignActorToBounds(AActor* Actor, const FBox& OriginalBounds);
	void GetValidStaticMeshComponents(AActor* Actor, TArray<UStaticMeshComponent*>& OutMeshComponents);
	void ConvertActorToTemporaryMesh(AActor* Actor, UWorld* World, IMeshMergeUtilities& MeshMergeUtilities, TArray<UPrimitiveComponent*>& OutComponentsToMerge, TArray<AActor*>& OutTemporaryMeshActors, TArray<FString>& OutTemporaryAssetPaths);
	UGeometryCollection* CreateGeometryCollection(UStaticMesh* StaticMesh, const FString& BaseName);

	TSharedPtr<FUICommandList> PluginCommands;
};
