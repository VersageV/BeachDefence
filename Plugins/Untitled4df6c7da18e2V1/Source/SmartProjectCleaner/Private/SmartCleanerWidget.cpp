// Copyright 2026 Under7akerStudio. All Rights Reserved.

#include "SmartCleanerWidget.h"
#include "ObjectTools.h"
#include "Misc/MessageDialog.h"
#include "UObject/ObjectRedirector.h"
#include "AssetViewUtils.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "FileHelpers.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "Misc/ConfigCacheIni.h"

DEFINE_LOG_CATEGORY(LogSmartCleaner);

void USmartCleanerWidget::AutoOrganizeRootAssets()
{
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools");

	TArray<FAssetData> RootAssets;

	FARFilter Filter;
	Filter.PackagePaths.Add(TEXT("/Game"));
	Filter.bRecursivePaths = false;
	AssetRegistryModule.Get().GetAssets(Filter, RootAssets);

	TArray<FAssetRenameData> AssetsToRename;

	for (const FAssetData& Asset : RootAssets)
	{
		// Получаем тип ассета
		FString AssetClass = Asset.AssetClassPath.GetAssetName().ToString();
		FString NewFolderPath = TEXT("/Game/");

		// Логика сортировки
		if (AssetClass == TEXT("Blueprint")) NewFolderPath += TEXT("Blueprints");
		else if (AssetClass == TEXT("StaticMesh") || AssetClass == TEXT("SkeletalMesh")) NewFolderPath += TEXT("Meshes");
		else if (AssetClass == TEXT("Material") || AssetClass == TEXT("MaterialInstanceConstant")) NewFolderPath += TEXT("Materials");
		else if (AssetClass == TEXT("Texture2D")) NewFolderPath += TEXT("Textures");
		else if (AssetClass == TEXT("SoundWave") || AssetClass == TEXT("SoundCue")) NewFolderPath += TEXT("Audio");
		else continue; // Игнорируем то, что не знаем

		// Для переименования ассет должен быть загружен в память
		UObject* LoadedAsset = Asset.GetAsset();
		if (LoadedAsset)
		{
			// Формируем данные: Сам ассет, Новый путь (например /Game/Meshes), Новое имя (оставляем старым)
			AssetsToRename.Add(FAssetRenameData(LoadedAsset, NewFolderPath, Asset.AssetName.ToString()));
		}
	}

	if (AssetsToRename.Num() > 0)
	{
		AssetToolsModule.Get().RenameAssets(AssetsToRename);
		UE_LOG(LogSmartCleaner, Log, TEXT("Auto-Organized %d assets from root /Game folder."), AssetsToRename.Num());
	}
}

bool USmartCleanerWidget::IsAssetSafeToTrash(const FAssetData& AssetData)
{
	FString PackagePath = AssetData.PackagePath.ToString();

	// 1. ЗАЩИТА ОТ ДУРАКА: Игнорируем всё, что не лежит в корне проекта /Game
	if (!PackagePath.StartsWith(TEXT("/Game")))
	{
		return false;
	}

	// 2. Игнорируем саму папку Корзины
	if (PackagePath.StartsWith(TEXT("/Game/_SMART_TRASH_BIN_")))
	{
		return false;
	}

	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	TArray<FName> Referencers;

	// 3. УМНЫЙ ПОИСК: Ищем ВСЕ ссылки (включая асинхронные Soft References)
	AssetRegistryModule.Get().GetReferencers(AssetData.PackageName, Referencers, UE::AssetRegistry::EDependencyCategory::All);

	// 4. Отсекаем ссылки на самого себя
	Referencers.Remove(AssetData.PackageName);

	return Referencers.Num() == 0;
}

TArray<FAssetData> USmartCleanerWidget::FindUnusedAssets()
{
	UE_LOG(LogSmartCleaner, Log, TEXT("Started scanning for unused assets..."));

	// ЗАЩИТА: Заставляем пользователя сохранить все открытые уровни и ассеты!
	const bool bPromptUserToSave = true;
	const bool bSaveMapPackages = true;
	const bool bSaveContentPackages = true;
	FEditorFileUtils::SaveDirtyPackages(bPromptUserToSave, bSaveMapPackages, bSaveContentPackages);

	TArray<FAssetData> UnusedAssets;
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");

	TArray<FAssetData> AllAssets;
	AssetRegistryModule.Get().GetAllAssets(AllAssets, true);

	for (const FAssetData& AssetData : AllAssets)
	{
		FString PathStr = AssetData.PackagePath.ToString();

		// БЕЛЫЙ СПИСОК: Сканируем ТОЛЬКО нашу папку Content
		if (!PathStr.StartsWith(TEXT("/Game/")))
		{
			continue;
		}

		FName AssetClass = AssetData.AssetClassPath.GetAssetName();
		if (AssetClass == TEXT("World") ||
			AssetClass == TEXT("BehaviorTree") ||
			AssetClass == TEXT("PCGGraph") ||
			AssetClass == TEXT("InputAction") ||
			AssetClass == TEXT("InputMappingContext"))
		{
			continue;
		}

		// Используем нашу бронебойную функцию
		if (IsAssetSafeToTrash(AssetData))
		{
			UnusedAssets.Add(AssetData);
			UE_LOG(LogSmartCleaner, Warning, TEXT("Found unused asset: %s"), *AssetData.AssetName.ToString());
		}
	}

	UE_LOG(LogSmartCleaner, Log, TEXT("Scan completed. Found potential trash: %d items."), UnusedAssets.Num());
	return UnusedAssets;
}

bool USmartCleanerWidget::HasAnySoftOrHardReferences(const FName& PackageName, FAssetRegistryModule& AssetRegistryModule)
{
	TArray<FName> Referencers;
	AssetRegistryModule.Get().GetReferencers(PackageName, Referencers, UE::AssetRegistry::EDependencyCategory::All);
	return Referencers.Num() > 0;
}

void USmartCleanerWidget::ColorizeAllFolders()
{
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	TArray<FString> AllFolders;

	// Рекурсивный поиск всех папок
	AssetRegistryModule.Get().GetSubPaths(TEXT("/Game"), AllFolders, true);

	for (const FString& FolderPath : AllFolders)
	{
		FString FolderName = FPaths::GetPathLeaf(FolderPath);
		FString LowerName = FolderName.ToLower();
		FLinearColor FinalColor;
		bool bColorFound = false;

		// 1. Проверяем точные короткие совпадения
		if (LowerName == TEXT("bp")) { FinalColor = FLinearColor(0.0f, 0.4f, 1.0f); bColorFound = true; }
		else if (LowerName == TEXT("ui")) { FinalColor = FLinearColor(1.0f, 0.2f, 0.6f); bColorFound = true; }
		else if (LowerName == TEXT("fx") || LowerName == TEXT("vfx")) { FinalColor = FLinearColor(1.0f, 0.3f, 0.0f); bColorFound = true; }

		// 2. Ищем знакомые корни слов
		if (!bColorFound)
		{
			TMap<FString, FLinearColor> KeywordColors = {
				{ TEXT("blueprint"), FLinearColor(0.0f, 0.4f, 1.0f) },
				{ TEXT("map"), FLinearColor(1.0f, 0.5f, 0.0f) },
				{ TEXT("level"), FLinearColor(1.0f, 0.5f, 0.0f) },
				{ TEXT("material"), FLinearColor(0.2f, 0.8f, 0.2f) },
				{ TEXT("pcg"), FLinearColor(0.0f, 0.8f, 0.5f) },
				{ TEXT("mesh"), FLinearColor(0.0f, 0.8f, 0.8f) },
				{ TEXT("prop"), FLinearColor(0.0f, 0.8f, 0.8f) },
				{ TEXT("audio"), FLinearColor(0.6f, 0.0f, 1.0f) },
				{ TEXT("sound"), FLinearColor(0.6f, 0.0f, 1.0f) },
				{ TEXT("texture"), FLinearColor(1.0f, 0.0f, 0.0f) },
				{ TEXT("char"), FLinearColor(0.9f, 0.8f, 0.0f) },
				{ TEXT("anim"), FLinearColor(0.9f, 0.8f, 0.0f) },
				{ TEXT("widget"), FLinearColor(1.0f, 0.2f, 0.6f) }
			};

			for (const auto& Pair : KeywordColors)
			{
				if (LowerName.Contains(Pair.Key))
				{
					FinalColor = Pair.Value;
					bColorFound = true;
					break;
				}
			}
		}

		// 3. Fallback: Генерация уникального цвета
		if (!bColorFound)
		{
			uint32 Hash = GetTypeHash(FolderName);
			float R = ((Hash & 0xFF0000) >> 16) / 255.0f;
			float G = ((Hash & 0x00FF00) >> 8) / 255.0f;
			float B = (Hash & 0x0000FF) / 255.0f;

			FinalColor = FLinearColor(
				FMath::Clamp(R + 0.2f, 0.3f, 0.9f),
				FMath::Clamp(G + 0.2f, 0.3f, 0.9f),
				FMath::Clamp(B + 0.2f, 0.3f, 0.9f)
			);
		}

		// Применяем цвет напрямую через конфиг движка (Native UE5 method)
		if (GConfig)
		{
			GConfig->SetString(TEXT("PathColor"), *FolderPath, *FinalColor.ToString(), GEditorPerProjectIni);
		}

		// Если у тебя была своя BP функция покраски, можешь раскомментировать вызов ниже:
		// SetFolderColor(FolderPath, FinalColor);
	}
}

void USmartCleanerWidget::FixupRedirectorsInProject()
{
	UE_LOG(LogSmartCleaner, Log, TEXT("Starting Redirectors cleanup..."));
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::Get().LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));

	FARFilter Filter;
	Filter.bRecursivePaths = true;
	Filter.PackagePaths.Emplace(TEXT("/Game"));
	Filter.ClassPaths.Add(UObjectRedirector::StaticClass()->GetClassPathName());

	TArray<FAssetData> AssetList;
	AssetRegistryModule.Get().GetAssets(Filter, AssetList);

	if (AssetList.Num() > 0)
	{
		TArray<UObjectRedirector*> Redirectors;
		for (const FAssetData& Asset : AssetList)
		{
			if (UObjectRedirector* Redirector = Cast<UObjectRedirector>(Asset.GetAsset()))
			{
				Redirectors.Add(Redirector);
			}
		}

		FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools"));
		AssetToolsModule.Get().FixupReferencers(Redirectors);
		UE_LOG(LogSmartCleaner, Log, TEXT("Redirectors successfully fixed (%d items)."), Redirectors.Num());
	}
	else
	{
		UE_LOG(LogSmartCleaner, Log, TEXT("No Redirectors found, all clean."));
	}
}

void USmartCleanerWidget::MoveToTrashBin(const TArray<FAssetData>& AssetsToMove)
{
	if (AssetsToMove.Num() == 0) return;

	UE_LOG(LogSmartCleaner, Log, TEXT("Moving %d assets to the Trash Bin..."), AssetsToMove.Num());

	FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools");
	TArray<FAssetRenameData> AssetsToRename;

	for (const FAssetData& Asset : AssetsToMove)
	{
		FString OldPath = Asset.PackagePath.ToString();
		FString NewPath = OldPath.Replace(TEXT("/Game/"), TEXT("/Game/_SMART_TRASH_BIN_/"));

		UObject* LoadedAsset = Asset.GetAsset();
		if (LoadedAsset)
		{
			FAssetRenameData RenameData(LoadedAsset, NewPath, Asset.AssetName.ToString());
			AssetsToRename.Add(RenameData);
		}
	}

	if (AssetsToRename.Num() > 0)
	{
		AssetToolsModule.Get().RenameAssets(AssetsToRename);
		FixupRedirectorsInProject();
		UE_LOG(LogSmartCleaner, Log, TEXT("Successfully moved items to the Trash Bin!"));
	}
}

int32 USmartCleanerWidget::EmptyTrashBin()
{
	UE_LOG(LogSmartCleaner, Log, TEXT("Scanning Trash Bin for files..."));
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::Get().LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));

	FARFilter Filter;
	Filter.bRecursivePaths = true;
	Filter.PackagePaths.Emplace(TEXT("/Game/_SMART_TRASH_BIN_"));

	TArray<FAssetData> AssetList;
	AssetRegistryModule.Get().GetAssets(Filter, AssetList);

	int32 DeletedCount = 0;
	bool bSuccess = false;

	if (AssetList.Num() > 0)
	{
		TArray<UObject*> ObjectsToDelete;
		for (const FAssetData& AssetData : AssetList)
		{
			if (UObject* Obj = AssetData.GetAsset())
			{
				ObjectsToDelete.Add(Obj);
			}
		}

		UE_LOG(LogSmartCleaner, Log, TEXT("Opening deletion confirmation for %d items in Trash Bin."), ObjectsToDelete.Num());
		DeletedCount = ObjectTools::DeleteObjects(ObjectsToDelete, true);
		bSuccess = (DeletedCount == ObjectsToDelete.Num());
	}
	else
	{
		bSuccess = true;
	}

	if (bSuccess)
	{
		FString TrashPathOnDisk = FPaths::ProjectContentDir() + TEXT("_SMART_TRASH_BIN_");
		IFileManager::Get().DeleteDirectory(*TrashPathOnDisk, false, true);
		AssetRegistryModule.Get().RemovePath(TEXT("/Game/_SMART_TRASH_BIN_"));
		UE_LOG(LogSmartCleaner, Log, TEXT("Trash Bin folders completely wiped from disk."));
	}

	return DeletedCount;
}

int32 USmartCleanerWidget::DeleteSelectedUnusedAssets(const TArray<FAssetData>& AssetsToDelete)
{
	if (AssetsToDelete.Num() == 0) return 0;

	TArray<UObject*> ObjectsToDelete;
	for (const FAssetData& AssetData : AssetsToDelete)
	{
		if (UObject* Obj = AssetData.GetAsset())
		{
			ObjectsToDelete.Add(Obj);
		}
	}
	int32 DeletedCount = ObjectTools::DeleteObjects(ObjectsToDelete, true);
	return DeletedCount;
}