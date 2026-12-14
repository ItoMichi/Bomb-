// Copyright Epic Games, Inc. All Rights Reserved.

#include "Game/BombActionGameMode.h"
#include "Character/BombActionCharacter.h"
#include "UObject/ConstructorHelpers.h"

ABombActionGameMode::ABombActionGameMode()
{
	//set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/Main/BluePrint/BP_Characteres/BP_BombPlayer"));
	if (PlayerPawnBPClass.Class != NULL)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}
}
