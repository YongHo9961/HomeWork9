#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "BGGameStateBase.generated.h"

/**
 * 
 */
UCLASS()
class BASEBALLGAME_API ABGGameStateBase : public AGameStateBase
{
	GENERATED_BODY()
	
public:
	UFUNCTION(NetMulticast, Reliable)
	void MulticastRPCBroadcastLoginMessage(const FString& InNameString = FString(TEXT("XXXXXXX")));

	UPROPERTY(Replicated, BlueprintReadOnly)
	int32 CurrentTurnPlayerIndex;

	UPROPERTY(Replicated, BlueprintReadOnly)
	int32 RemainTime;

	virtual void GetLifetimeReplicatedProps(
		TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
};
