// Copyright 2026 Under7akerStudio. All Rights Reserved.
#include "SmartProjectCleaner.h"
#include "ToolMenus.h"
#include "EditorUtilitySubsystem.h"
#include "EditorUtilityWidgetBlueprint.h"

#define LOCTEXT_NAMESPACE "FSmartProjectCleanerModule"

void FSmartProjectCleanerModule::StartupModule()
{
	// Регистрируем кнопку в меню при запуске плагина
	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FSmartProjectCleanerModule::RegisterMenus));
}

void FSmartProjectCleanerModule::ShutdownModule()
{
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);
}

void FSmartProjectCleanerModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	// Находим главный Toolbar движка UE5
	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.PlayToolBar");
	FToolMenuSection& Section = Menu->FindOrAddSection("PluginTools");

	// Создаем кнопку. Используем стандартную красивую иконку корзины от Epic Games
	Section.AddEntry(FToolMenuEntry::InitToolBarButton(
		"SmartCleanerButton",
		FUIAction(FExecuteAction::CreateRaw(this, &FSmartProjectCleanerModule::PluginButtonClicked)),
		LOCTEXT("SmartCleanerBtn_Label", "Smart Cleaner"),
		LOCTEXT("SmartCleanerBtn_Tooltip", "Open Smart Project Cleaner"),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Delete")
	));
}

void FSmartProjectCleanerModule::PluginButtonClicked()
{
	// ВАЖНО: Вставь сюда СВОЙ путь из Copy Reference (без одинарных кавычек и префикса типа)
	FString WidgetPath = TEXT("/SmartProjectCleaner/SmartProjectCleaner/EUW_SmartCleaner.EUW_SmartCleaner");

	FSoftObjectPath BlueprintPath(WidgetPath);
	UObject* BlueprintObject = BlueprintPath.TryLoad();

	if (BlueprintObject)
	{
		if (UEditorUtilityWidgetBlueprint* WidgetBlueprint = Cast<UEditorUtilityWidgetBlueprint>(BlueprintObject))
		{
			if (UEditorUtilitySubsystem* EditorUtilitySubsystem = GEditor->GetEditorSubsystem<UEditorUtilitySubsystem>())
			{
				// Открываем окно виджета
				EditorUtilitySubsystem->SpawnAndRegisterTab(WidgetBlueprint);
			}
		}
	}
	else
	{
		// Английский текст, чтобы компилятор не выдавал ошибку C2001
		FString ErrorMsg = FString::Printf(TEXT("Error: Could not find the plugin interface at path:\n%s\n\nPlease check the path in PluginButtonClicked function."), *WidgetPath);
		FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(ErrorMsg));
	}
}

#undef LOCTEXT_NAMESPACE
IMPLEMENT_MODULE(FSmartProjectCleanerModule, SmartProjectCleaner)