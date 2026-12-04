// Fill out your copyright notice in the Description page of Project Settings.

#include "DungeonCore.h"
#include "Modules/ModuleManager.h"

/** DungeonCore.h declares the category; UE_LOG(LogDungeonCore, ...) needs this one definition. */
FLogCategoryLogDungeonCore LogDungeonCore;

IMPLEMENT_PRIMARY_GAME_MODULE( FDefaultGameModuleImpl, DungeonCore, "DungeonCore" );
