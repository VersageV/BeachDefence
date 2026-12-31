// Copyright 2026 Under7akerStudio. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "EditorUtilityWidget.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "SmartCleanerWidget.generated.h"

// Объявляем нашу категорию для логов
DECLARE_LOG_CATEGORY_EXTERN(LogSmartCleaner, Log, All);

UCLASS()
class SMARTPROJECTCLEANER_API USmartCleanerWidget : public UEditorUtilityWidget
{
	GENERATED_BODY()

public:
	// Ищет мусор и возвращает массив данных (ничего не удаляя)
	UFUNCTION(BlueprintCallable, Category = "Smart Cleaner|Operations")
	TArray<FAssetData> FindUnusedAssets();

	// Умная рекурсивная покраска всех папок проекта
	UFUNCTION(BlueprintCallable, Category = "Smart Cleaner|Operations")
	void ColorizeAllFolders();

	// Автоматически сортирует файлы из корня /Game по правильным подпапкам
	UFUNCTION(BlueprintCallable, Category = "Smart Cleaner|Operations")
	void AutoOrganizeRootAssets();

	// Бронебойная проверка: можно ли безопасно удалять ассет
	UFUNCTION(BlueprintCallable, Category = "Smart Cleaner|Validation")
	bool IsAssetSafeToTrash(const FAssetData& AssetData);

	// Очищает скрытые ссылки-пустышки
	UFUNCTION(BlueprintCallable, Category = "Smart Cleaner|Operations")
	void FixupRedirectorsInProject();

	// Вызывает окно удаления для выбранных ассетов
	UFUNCTION(BlueprintCallable, Category = "Smart Cleaner|Operations")
	int32 DeleteSelectedUnusedAssets(const TArray<FAssetData>& AssetsToDelete);

	// Перемещает файлы в Корзину
	UFUNCTION(BlueprintCallable, Category = "Smart Cleaner|Operations")
	void MoveToTrashBin(const TArray<FAssetData>& AssetsToMove);

	// Очищает папку Корзины
	UFUNCTION(BlueprintCallable, Category = "Smart Cleaner|Operations")
	int32 EmptyTrashBin();

protected:
	bool HasAnySoftOrHardReferences(const FName& PackageName, FAssetRegistryModule& AssetRegistryModule);
};