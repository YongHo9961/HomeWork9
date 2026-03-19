#include "BGPawn.h"
#include "BaseballGame.h"

void ABGPawn::BeginPlay()
{
	Super::BeginPlay();

	FString NetRoleString = BaseballGameFunctionLibrary::GetRoleString(this);
	FString CombinedString = FString::Printf(TEXT("BGPawn::BeginPlay() %s [%s]"), *BaseballGameFunctionLibrary::GetNetModeString(this), *NetRoleString);
	BaseballGameFunctionLibrary::MyPrintString(this, CombinedString, 10.f);
}

void ABGPawn::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	FString NetRoleString = BaseballGameFunctionLibrary::GetRoleString(this);
	FString CombinedString = FString::Printf(TEXT("BGPawn::PossessedBy() %s [%s]"), *BaseballGameFunctionLibrary::GetNetModeString(this), *NetRoleString);
	BaseballGameFunctionLibrary::MyPrintString(this, CombinedString, 10.f);
}
