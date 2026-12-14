// Copyright Epic Games, Inc. All Rights Reserved.

#include "BombDestructionGeneretor.h"
#include "BombDestructionGeneretorCommands.h"
#include "BombDestructionGeneretorStyle.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/StaticMeshComponent.h"
#include "ContentBrowserModule.h"
#include "Editor.h"
#include "EditorAssetLibrary.h"
#include "Engine/Brush.h"
#include "Engine/MeshMerging.h"
#include "Engine/Selection.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Notifications/NotificationManager.h"
#include "GeometryCollection/GeometryCollectionConversion.h"
#include "GeometryCollection/GeometryCollectionFactory.h"
#include "GeometryCollection/GeometryCollectionObject.h"
#include "IContentBrowserSingleton.h"
#include "IMeshMergeUtilities.h"
#include "MeshMergeModule.h"
#include "Misc/MessageDialog.h"
#include "Misc/PackageName.h"
#include "StaticMeshCompiler.h"
#include "StaticMeshEditorSubsystem.h"
#include "StaticMeshEditorSubsystemHelpers.h"
#include "StaticMeshOperations.h"
#include "Subsystems/EditorActorSubsystem.h"
#include "ToolMenus.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "FBombDestructionGeneretorModule"

namespace
{
	const FString TemporaryAssetDirectory = TEXT("/Game/BombDestruction/Temp");
	const FString MeshAssetDirectory = TEXT("/Game/BombDestruction/Mesh");
	const FString GeometryCollectionDirectory = TEXT("/Game/BombDestruction/GC");
}

//プラグイン初期化
void FBombDestructionGeneretorModule::StartupModule()
{
	FBombDestructionGeneretorStyle::Initialize();
	FBombDestructionGeneretorStyle::ReloadTextures();
	FBombDestructionGeneretorCommands::Register();

	PluginCommands = MakeShared<FUICommandList>();
	PluginCommands->MapAction(FBombDestructionGeneretorCommands::Get().PluginAction, FExecuteAction::CreateRaw(this, &FBombDestructionGeneretorModule::PluginButtonClicked), FCanExecuteAction());
	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FBombDestructionGeneretorModule::RegisterMenus));
}

//プラグイン終了処理
void FBombDestructionGeneretorModule::ShutdownModule()
{
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);
	FBombDestructionGeneretorStyle::Shutdown();
	FBombDestructionGeneretorCommands::Unregister();
}

//プラグイン実行ボタンを登録
void FBombDestructionGeneretorModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window");
	FToolMenuSection& WindowSection = Menu->FindOrAddSection("WindowLayout");
	WindowSection.AddMenuEntryWithCommandList(FBombDestructionGeneretorCommands::Get().PluginAction, PluginCommands);

	UToolMenu* ToolbarMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.PlayToolBar");
	FToolMenuSection& ToolbarSection = ToolbarMenu->FindOrAddSection("PluginTools");
	FToolMenuEntry& Entry = ToolbarSection.AddEntry(FToolMenuEntry::InitToolBarButton(FBombDestructionGeneretorCommands::Get().PluginAction));
	Entry.SetCommandList(PluginCommands);
}

//プラグインボタンクリック時
void FBombDestructionGeneretorModule::PluginButtonClicked()
{
	//選択アクタ取得
	TArray<AActor*> SelectedActors;
	GEditor->GetSelectedActors()->GetSelectedObjects<AActor>(SelectedActors);
	if (SelectedActors.IsEmpty()) {return;}

	UWorld* World = SelectedActors[0]->GetWorld();
	if (!World) {return;}

	//生成アセット名決定
	FString BaseName;
	if (!ShowAssetNameDialog(BaseName)) {return;}
	BaseName = MakeUniqueAssetBaseName(BaseName);
	EnsureAssetDirectories();

	TArray<UPrimitiveComponent*> ComponentsToMerge;
	TArray<ABrush*> SelectedBrushes;
	TArray<AActor*> TemporaryMeshActors;
	TArray<FString> TemporaryAssetPaths;

	IMeshMergeModule& MeshMergeModule = FModuleManager::LoadModuleChecked<IMeshMergeModule>(TEXT("MeshMergeUtilities"));
	IMeshMergeUtilities& MeshMergeUtilities = MeshMergeModule.GetUtilities();

	//選択アクタを最終Merge対象へ変換
	CollectSelectedActors(SelectedActors, World, MeshMergeUtilities, ComponentsToMerge, SelectedBrushes, TemporaryMeshActors, TemporaryAssetPaths);
	ConvertBrushesToTemporaryMeshes(SelectedBrushes, World, ComponentsToMerge, TemporaryMeshActors, TemporaryAssetPaths);

	if (ComponentsToMerge.IsEmpty())
	{
		CleanupTemporaryAssets(TemporaryMeshActors, TemporaryAssetPaths);
		return;
	}

	//StaticMesh生成
	UStaticMesh* CreatedStaticMesh = CreateMergedStaticMesh(ComponentsToMerge, World, MeshMergeUtilities, BaseName);
	CleanupTemporaryAssets(TemporaryMeshActors, TemporaryAssetPaths);
	if (!CreatedStaticMesh) {return;}

	TArray<UStaticMesh*> Meshes = {CreatedStaticMesh};
	FStaticMeshCompilingManager::Get().FinishCompilation(Meshes);
	CenterStaticMeshPivot(CreatedStaticMesh);
	FStaticMeshCompilingManager::Get().FinishCompilation(Meshes);
	SetupStaticMeshCollision(CreatedStaticMesh);
	FAssetRegistryModule::AssetCreated(CreatedStaticMesh);

	//GeometryCollection生成
	UGeometryCollection* CreatedGeometryCollection = CreateGeometryCollection(CreatedStaticMesh, BaseName);
	if (!CreatedGeometryCollection) {return;}

	TArray<UObject*> AssetsToShow = {CreatedGeometryCollection};
	FContentBrowserModule& ContentBrowserModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>(TEXT("ContentBrowser"));
	ContentBrowserModule.Get().SyncBrowserToAssets(AssetsToShow);

	ShowSuccessNotification(BaseName);
}

//生成先ディレクトリ準備
void FBombDestructionGeneretorModule::EnsureAssetDirectories() const
{
	if (!UEditorAssetLibrary::DoesDirectoryExist(TemporaryAssetDirectory))
	{
		UEditorAssetLibrary::MakeDirectory(TemporaryAssetDirectory);
	}
	if (!UEditorAssetLibrary::DoesDirectoryExist(MeshAssetDirectory))
	{
		UEditorAssetLibrary::MakeDirectory(MeshAssetDirectory);
	}
	if (!UEditorAssetLibrary::DoesDirectoryExist(GeometryCollectionDirectory))
	{
		UEditorAssetLibrary::MakeDirectory(GeometryCollectionDirectory);
	}
}

//選択アクタを種類ごとに分類
void FBombDestructionGeneretorModule::CollectSelectedActors(const TArray<AActor*>& SelectedActors, UWorld* World, IMeshMergeUtilities& MeshMergeUtilities, TArray<UPrimitiveComponent*>& OutComponentsToMerge, TArray<ABrush*>& OutSelectedBrushes, TArray<AActor*>& OutTemporaryMeshActors, TArray<FString>& OutTemporaryAssetPaths)
{
	for (int32 i = 0; i < SelectedActors.Num(); ++i)
	{
		AActor* Actor = SelectedActors[i];
		if (!IsValid(Actor)) {continue;}

		if (ABrush* Brush = Cast<ABrush>(Actor))
		{
			OutSelectedBrushes.Add(Brush);
			continue;
		}

		TArray<UStaticMeshComponent*> MeshComponents;
		GetValidStaticMeshComponents(Actor, MeshComponents);

		if (Cast<AStaticMeshActor>(Actor))
		{
			for (int32 j = 0; j < MeshComponents.Num(); ++j)
			{
				OutComponentsToMerge.Add(MeshComponents[j]);
			}
			continue;
		}

		ConvertActorToTemporaryMesh(Actor, World, MeshMergeUtilities, OutComponentsToMerge, OutTemporaryMeshActors, OutTemporaryAssetPaths);
	}
}

//Brushを一時StaticMeshへ変換
void FBombDestructionGeneretorModule::ConvertBrushesToTemporaryMeshes(const TArray<ABrush*>& SelectedBrushes, UWorld* World, TArray<UPrimitiveComponent*>& OutComponentsToMerge, TArray<AActor*>& OutTemporaryMeshActors, TArray<FString>& OutTemporaryAssetPaths)
{
	UEditorActorSubsystem* ActorSubsystem = GEditor->GetEditorSubsystem<UEditorActorSubsystem>();
	if (!ActorSubsystem) {return;}

	for (int32 i = 0; i < SelectedBrushes.Num(); ++i)
	{
		ABrush* Brush = SelectedBrushes[i];
		if (!IsValid(Brush)) {continue;}

		const FBox OriginalBrushBounds = Brush->GetComponentsBoundingBox(true);
		ABrush* DuplicatedBrush = Cast<ABrush>(ActorSubsystem->DuplicateActor(Brush, World, FVector::ZeroVector));
		if (!DuplicatedBrush) {continue;}

		const FString Guid = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString TemporaryBrushAssetPath = FString::Printf(TEXT("%s/SM_TempBrush_%s"), *TemporaryAssetDirectory, *Guid);
		TArray<ABrush*> BrushesToConvert = {DuplicatedBrush};
		AActor* TemporaryBrushMeshActor = GEditor->ConvertBrushesToStaticMesh(TemporaryBrushAssetPath, BrushesToConvert, DuplicatedBrush->GetActorLocation());
		OutTemporaryAssetPaths.Add(TemporaryBrushAssetPath);

		if (IsValid(TemporaryBrushMeshActor))
		{
			AlignActorToBounds(TemporaryBrushMeshActor, OriginalBrushBounds);
			OutTemporaryMeshActors.Add(TemporaryBrushMeshActor);

			TArray<UStaticMeshComponent*> BrushMeshComponents;
			GetValidStaticMeshComponents(TemporaryBrushMeshActor, BrushMeshComponents);

			for (int32 j = 0; j < BrushMeshComponents.Num(); ++j)
			{
				OutComponentsToMerge.Add(BrushMeshComponents[j]);
			}
		}

		ActorSubsystem->DestroyActor(DuplicatedBrush);
	}
}

//最終StaticMesh生成
UStaticMesh* FBombDestructionGeneretorModule::CreateMergedStaticMesh(const TArray<UPrimitiveComponent*>& ComponentsToMerge, UWorld* World, IMeshMergeUtilities& MeshMergeUtilities, const FString& BaseName)
{
	const FString StaticMeshPackageName = MeshAssetDirectory + TEXT("/") + BaseName;

	FMeshMergingSettings MergeSettings;
	MergeSettings.bPivotPointAtZero = false;

	TArray<UObject*> CreatedAssets;
	FVector MergedActorLocation;
	MeshMergeUtilities.MergeComponentsToStaticMesh(ComponentsToMerge, World, MergeSettings, nullptr, nullptr, StaticMeshPackageName, CreatedAssets, MergedActorLocation, 1.0f, false);

	if (CreatedAssets.IsEmpty()) {return nullptr;}
	return Cast<UStaticMesh>(CreatedAssets[0]);
}

//生成完了通知
void FBombDestructionGeneretorModule::ShowSuccessNotification(const FString& BaseName) const
{
	const FString StaticMeshName = TEXT("SM_") + BaseName;
	FNotificationInfo NotificationInfo(FText::FromString(FString::Printf(TEXT("%s / GC_%s を生成しました"), *StaticMeshName, *BaseName)));
	NotificationInfo.bFireAndForget = true;
	NotificationInfo.ExpireDuration = 4.0f;
	NotificationInfo.bUseLargeFont = true;

	TSharedPtr<SNotificationItem> Notification = FSlateNotificationManager::Get().AddNotification(NotificationInfo);
	if (Notification.IsValid())
	{
		Notification->SetCompletionState(SNotificationItem::CS_Success);
	}
}

//生成アセット名入力
bool FBombDestructionGeneretorModule::ShowAssetNameDialog(FString& OutBaseName)
{
	bool bAccepted = false;
	TSharedPtr<SWindow> NameWindow;
	TSharedPtr<SEditableTextBox> NameTextBox;

	SAssignNew(NameWindow, SWindow)
		.Title(FText::FromString(TEXT("BombDestructionAssetName")))
		.ClientSize(FVector2D(420.0f, 140.0f))
		.SupportsMaximize(false)
		.SupportsMinimize(false)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(12.0f, 12.0f, 12.0f, 4.0f)
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("名前を入力してください（SM_ / GC_ は自動で付きます）")))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(12.0f, 4.0f)
			[
				SAssignNew(NameTextBox, SEditableTextBox).Text(FText::FromString(TEXT("TEXT"))).SelectAllTextWhenFocused(true)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(12.0f, 10.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(4.0f, 0.0f)
				[
					SNew(SButton)
					.Text(FText::FromString(TEXT("Create")))
					.OnClicked_Lambda([&bAccepted, &NameWindow]()
					{
						bAccepted = true;
						NameWindow->RequestDestroyWindow();
						return FReply::Handled();
					})
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(4.0f, 0.0f)
				[
					SNew(SButton)
					.Text(FText::FromString(TEXT("Cancel")))
					.OnClicked_Lambda([&NameWindow]()
					{
						NameWindow->RequestDestroyWindow();
						return FReply::Handled();
					})
				]
			]
		];

	FSlateApplication::Get().AddModalWindow(NameWindow.ToSharedRef(), nullptr);
	if (!bAccepted) {return false;}

	OutBaseName = NormalizeAssetBaseName(NameTextBox->GetText().ToString());
	if (OutBaseName.IsEmpty())
	{
		FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(TEXT("Asset名を入力してください。")));
		return false;
	}

	const FString MeshName = TEXT("SM_") + OutBaseName;
	const FString ObjectPath = MeshAssetDirectory / (MeshName + TEXT(".") + MeshName);
	FText InvalidPathReason;
	if (OutBaseName.Contains(TEXT("/")) || OutBaseName.Contains(TEXT("\\")))
	{
		FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(TEXT("Asset名にパス区切り文字は使用できません。")));
		return false;
	}

	if (!FPackageName::IsValidObjectPath(ObjectPath, &InvalidPathReason))
	{
		FMessageDialog::Open(EAppMsgType::Ok, InvalidPathReason);
		return false;
	}

	return true;
}

//SM_、GC_を除いた共通名へ整形
FString FBombDestructionGeneretorModule::NormalizeAssetBaseName(const FString& BaseName) const
{
	FString Result = BaseName;
	Result.TrimStartAndEndInline();
	Result.ReplaceInline(TEXT(" "), TEXT("_"));

	if (Result.StartsWith(TEXT("SM_")))
	{
		Result.RightChopInline(3);
	}
	if (Result.StartsWith(TEXT("GC_")))
	{
		Result.RightChopInline(3);
	}

	return Result;
}

//既存アセットと重複しない名前を生成
FString FBombDestructionGeneretorModule::MakeUniqueAssetBaseName(const FString& BaseName) const
{
	FString Candidate = BaseName;
	int32 Suffix = 1;

	while (UEditorAssetLibrary::DoesAssetExist(MeshAssetDirectory + TEXT("/SM_") + Candidate) || UEditorAssetLibrary::DoesAssetExist(GeometryCollectionDirectory + TEXT("/GC_") + Candidate))
	{
		Candidate = FString::Printf(TEXT("%s_%02d"), *BaseName, Suffix);
		++Suffix;
	}

	return Candidate;
}

//有効なStaticMeshComponent取得
void FBombDestructionGeneretorModule::GetValidStaticMeshComponents(AActor* Actor, TArray<UStaticMeshComponent*>& OutMeshComponents)
{
	if (!IsValid(Actor)) {return;}

	TArray<UStaticMeshComponent*> ActorMeshComponents;
	Actor->GetComponents<UStaticMeshComponent>(ActorMeshComponents);

	for (int32 i = 0; i < ActorMeshComponents.Num(); ++i)
	{
		UStaticMeshComponent* MeshComponent = ActorMeshComponents[i];
		if (!IsValid(MeshComponent) || !MeshComponent->GetStaticMesh()) {continue;}
		OutMeshComponents.Add(MeshComponent);
	}
}

//BPなどのActorを一時StaticMeshActorへ変換
void FBombDestructionGeneretorModule::ConvertActorToTemporaryMesh(AActor* Actor, UWorld* World, IMeshMergeUtilities& MeshMergeUtilities, TArray<UPrimitiveComponent*>& OutComponentsToMerge, TArray<AActor*>& OutTemporaryMeshActors, TArray<FString>& OutTemporaryAssetPaths)
{
	TArray<UStaticMeshComponent*> MeshComponents;
	GetValidStaticMeshComponents(Actor, MeshComponents);
	if (MeshComponents.IsEmpty()) {return;}

	TArray<UPrimitiveComponent*> BPComponentsToMerge;
	FBox OriginalBPBounds(EForceInit::ForceInit);

	for (int32 i = 0; i < MeshComponents.Num(); ++i)
	{
		UStaticMeshComponent* MeshComponent = MeshComponents[i];
		BPComponentsToMerge.Add(MeshComponent);
		OriginalBPBounds += MeshComponent->Bounds.GetBox();
	}

	const FString Guid = FGuid::NewGuid().ToString(EGuidFormats::Digits);
	const FString TemporaryBPAssetPath = FString::Printf(TEXT("%s/TempBP_%s"), *TemporaryAssetDirectory, *Guid);

	FMeshMergingSettings BPMergeSettings;
	BPMergeSettings.bPivotPointAtZero = false;

	TArray<UObject*> BPCreatedAssets;
	FVector BPMergedActorLocation;
	MeshMergeUtilities.MergeComponentsToStaticMesh(BPComponentsToMerge, World, BPMergeSettings, nullptr, nullptr, TemporaryBPAssetPath, BPCreatedAssets, BPMergedActorLocation, 1.0f, false);

	UStaticMesh* TemporaryBPStaticMesh = nullptr;
	if (!BPCreatedAssets.IsEmpty())
	{
		TemporaryBPStaticMesh = Cast<UStaticMesh>(BPCreatedAssets[0]);
	}
	if (!TemporaryBPStaticMesh) {return;}

	//MergeはSM_を付けて生成するため、要求パスではなく実際のパスを追跡する
	const FString CreatedAssetPath = TemporaryBPStaticMesh->GetPathName();
	OutTemporaryAssetPaths.Add(CreatedAssetPath);
	FAssetRegistryModule::AssetCreated(TemporaryBPStaticMesh);

	TArray<UStaticMesh*> TemporaryMeshes = {TemporaryBPStaticMesh};
	FStaticMeshCompilingManager::Get().FinishCompilation(TemporaryMeshes);

	AStaticMeshActor* TemporaryBPActor = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), BPMergedActorLocation, FRotator::ZeroRotator);
	if (!IsValid(TemporaryBPActor)) {return;}

	TemporaryBPActor->GetStaticMeshComponent()->SetStaticMesh(TemporaryBPStaticMesh);
	TemporaryBPActor->GetStaticMeshComponent()->UpdateComponentToWorld();
	AlignActorToBounds(TemporaryBPActor, OriginalBPBounds);

	OutTemporaryMeshActors.Add(TemporaryBPActor);
	OutComponentsToMerge.Add(TemporaryBPActor->GetStaticMeshComponent());
}

//アクタの位置調整
void FBombDestructionGeneretorModule::AlignActorToBounds(AActor* Actor, const FBox& OriginalBounds)
{
	if (!IsValid(Actor)) {return;}

	const FBox CurrentBounds = Actor->GetComponentsBoundingBox(true);
	if (!OriginalBounds.IsValid || !CurrentBounds.IsValid) {return;}

	Actor->AddActorWorldOffset(OriginalBounds.GetCenter() - CurrentBounds.GetCenter());
}

//一時アクタ、一時アセット削除
void FBombDestructionGeneretorModule::CleanupTemporaryAssets(const TArray<AActor*>& TemporaryMeshActors, const TArray<FString>& TemporaryAssetPaths)
{
	if (UEditorActorSubsystem* ActorSubsystem = GEditor->GetEditorSubsystem<UEditorActorSubsystem>())
	{
		for (int32 i = 0; i < TemporaryMeshActors.Num(); ++i)
		{
			AActor* TemporaryActor = TemporaryMeshActors[i];
			if (!IsValid(TemporaryActor)) {continue;}
			ActorSubsystem->DestroyActor(TemporaryActor);
		}
	}

	for (int32 i = 0; i < TemporaryAssetPaths.Num(); ++i)
	{
		const FString& TemporaryAssetPath = TemporaryAssetPaths[i];
		if (!UEditorAssetLibrary::DoesAssetExist(TemporaryAssetPath)) {continue;}
		UEditorAssetLibrary::DeleteAsset(TemporaryAssetPath);
	}
}

//StaticMeshのピボットを中央へ移動
void FBombDestructionGeneretorModule::CenterStaticMeshPivot(UStaticMesh* StaticMesh)
{
	if (!StaticMesh) {return;}

	const FVector Center = StaticMesh->GetBounds().Origin;
	const int32 LODCount = StaticMesh->GetNumSourceModels();

	for (int32 i = 0; i < LODCount; ++i)
	{
		FMeshDescription* MeshDescription = StaticMesh->GetMeshDescription(i);
		if (!MeshDescription) {continue;}

		const FTransform Transform(-Center);
		FStaticMeshOperations::ApplyTransform(*MeshDescription, Transform, true);
		StaticMesh->CommitMeshDescription(i);
	}

	StaticMesh->PostEditChange();
	StaticMesh->MarkPackageDirty();
}

//既存コリジョン削除後にBox Collisionを追加
void FBombDestructionGeneretorModule::SetupStaticMeshCollision(UStaticMesh* StaticMesh)
{
	if (!StaticMesh) {return;}

	UStaticMeshEditorSubsystem* StaticMeshEditor = GEditor->GetEditorSubsystem<UStaticMeshEditorSubsystem>();
	if (!StaticMeshEditor) {return;}

	StaticMeshEditor->RemoveCollisions(StaticMesh);
	StaticMeshEditor->AddSimpleCollisions(StaticMesh, EScriptCollisionShapeType::Box);
	StaticMesh->MarkPackageDirty();
}

//GeometryCollection生成
UGeometryCollection* FBombDestructionGeneretorModule::CreateGeometryCollection(UStaticMesh* StaticMesh, const FString& BaseName)
{
	if (!StaticMesh) {return nullptr;}

	const FString AssetName = TEXT("GC_") + BaseName;
	const FString PackageName = GeometryCollectionDirectory + TEXT("/") + AssetName;

	UPackage* Package = CreatePackage(*PackageName);
	UGeometryCollection* GeometryCollection = UGeometryCollectionFactory::StaticFactoryCreateNew(UGeometryCollection::StaticClass(), Package, FName(*AssetName), RF_Public | RF_Standalone | RF_Transactional, nullptr, GWarn);
	if (!GeometryCollection) {return nullptr;}

	TArray<UMaterialInterface*> Materials;
	for (int32 i = 0; i < StaticMesh->GetStaticMaterials().Num(); ++i)
	{
		Materials.Add(StaticMesh->GetMaterial(i));
	}

	FGeometryCollectionConversion::AppendStaticMesh(StaticMesh, Materials, FTransform::Identity, GeometryCollection, true);
	GeometryCollection->InitializeMaterials(false);
	GeometryCollection->UpdateGeometryDependentProperties();
	GeometryCollection->InvalidateCollection();
	GeometryCollection->RebuildRenderData();
	GeometryCollection->InitResources();
	GeometryCollection->PostEditChange();
	FAssetRegistryModule::AssetCreated(GeometryCollection);
	GeometryCollection->MarkPackageDirty();

	return GeometryCollection;
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FBombDestructionGeneretorModule, BombDestructionGeneretor)
