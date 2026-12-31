// Copyright 2026 Under7akerStudio. All Rights Reserved.
using UnrealBuildTool;

public class SmartProjectCleaner : ModuleRules
{
    public SmartProjectCleaner(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        // Базовые модули движка
        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
            }
        );

        // Модули редактора и интерфейса (здесь вся магия работы с ассетами и папками)
        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "CoreUObject",
                "Engine",
                "Slate",
                "SlateCore",
                "UMG",
                "UMGEditor",
                "Blutility",       // Для UEditorUtilityWidget
                "UnrealEd",        // Для основных функций редактора
                "AssetRegistry",   // Для быстрого поиска мусора
                "AssetTools",      // Для фикса редиректоров
                "ToolMenus"
            }
        );
    }
}