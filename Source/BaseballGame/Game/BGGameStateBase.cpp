#include "Game/BGGameStateBase.h"
#include "Kismet/GameplayStatics.h"
#include "Player/BGPlayerController.h"
#include "Net/UnrealNetwork.h"

void ABGGameStateBase::MulticastRPCBroadcastLoginMessage_Implementation(const FString& InNameString)
{
  if (HasAuthority() == false)
  {
    APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
    if (IsValid(PC) == true)
    {
      ABGPlayerController* BGPC = Cast<ABGPlayerController>(PC);
      if (IsValid(BGPC) == true)
      {
        FString NotificationString = InNameString + TEXT(" has join the game.");
        BGPC->PrintChatMessageString(NotificationString);
      }
    }
  }
}

void ABGGameStateBase::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
  Super::GetLifetimeReplicatedProps(OutLifetimeProps);

  DOREPLIFETIME(ABGGameStateBase, RemainTime);
  DOREPLIFETIME(ABGGameStateBase, CurrentTurnPlayerIndex);
}
