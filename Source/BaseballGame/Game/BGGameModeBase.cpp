#include "Game/BGGameModeBase.h"
#include "BGGameStateBase.h"
#include "Player/BGPlayerController.h"
#include "EngineUtils.h"
#include "Player/BGPlayerState.h"

void ABGGameModeBase::OnPostLogin(AController* NewPlayer)
{
  Super::OnPostLogin(NewPlayer);


	ABGPlayerController* BGPlayerController = Cast<ABGPlayerController>(NewPlayer);
	if (IsValid(BGPlayerController) == true)
	{
		BGPlayerController->NotificationText = FText::FromString(TEXT("Connected to the game server."));
		AllPlayerControllers.Add(BGPlayerController);

		ABGPlayerState* BGPS = BGPlayerController->GetPlayerState<ABGPlayerState>();
		if (IsValid(BGPS) == true)
		{
			BGPS->PlayerNameString = TEXT("Player") + FString::FromInt(AllPlayerControllers.Num());
		}

		ABGGameStateBase* BGGameStateBase = GetGameState<ABGGameStateBase>();
		if (IsValid(BGGameStateBase) == true)
		{
			BGGameStateBase->MulticastRPCBroadcastLoginMessage(BGPS->PlayerNameString);
		}
	}

	if (AllPlayerControllers.Num() == 1)
	{
		SecretNumberString = GenerateSecretNumber();
		UE_LOG(LogTemp, Error, TEXT("%s"), *SecretNumberString);
		StartNextTurn();
	}
	else
	{
		if (IsValid(BGPlayerController))
		{
			BGPlayerController->ClientRPCPrintChatMessageString(TEXT("게임이 이미 진행 중입니다. 당신의 턴을 기다려주세요."));
		}
	}
}

FString ABGGameModeBase::GenerateSecretNumber()
{
	TArray<int32> Numbers;
	for (int32 i = 1; i <= 9; ++i)
	{
		Numbers.Add(i);
	}

	FMath::RandInit(FDateTime::Now().GetTicks());
	Numbers = Numbers.FilterByPredicate([](int32 Num) { return Num > 0; });

	FString Result;
	for (int32 i = 0; i < 3; ++i)
	{
		int32 Index = FMath::RandRange(0, Numbers.Num() - 1);
		Result.Append(FString::FromInt(Numbers[Index]));
		Numbers.RemoveAt(Index);
	}

	return Result;
}

bool ABGGameModeBase::IsGuessNumberString(const FString& InNumberString)
{
	bool bCanPlay = false;

	do {

		if (InNumberString.Len() != 3)
		{
			break;
		}

		bool bIsUnique = true;
		TSet<TCHAR> UniqueDigits;
		for (TCHAR C : InNumberString)
		{
			if (FChar::IsDigit(C) == false || C == '0')
			{
				bIsUnique = false;
				break;
			}

			UniqueDigits.Add(C);
		}

		if (bIsUnique == false)
		{
			break;
		}

		bCanPlay = true;

	} while (false);

	return bCanPlay;
}

FString ABGGameModeBase::JudgeResult(const FString& InSecretNumberString, const FString& InGuessNumberString)
{
	int32 StrikeCount = 0, BallCount = 0;

	for (int32 i = 0; i < 3; ++i)
	{
		if (InSecretNumberString[i] == InGuessNumberString[i])
		{
			StrikeCount++;
		}
		else
		{
			FString PlayerGuessChar = FString::Printf(TEXT("%c"), InGuessNumberString[i]);
			if (InSecretNumberString.Contains(PlayerGuessChar))
			{
				BallCount++;
			}
		}
	}

	if (StrikeCount == 0 && BallCount == 0)
	{
		return TEXT("OUT");
	}

	return FString::Printf(TEXT("%dS%dB"), StrikeCount, BallCount);
}

void ABGGameModeBase::BeginPlay()
{
	Super::BeginPlay();
}

void ABGGameModeBase::PrintChatMessageString(ABGPlayerController* InChattingPlayerController, const FString& InChatMessageString)
{
	ABGGameStateBase* BGGameState = GetGameState<ABGGameStateBase>();
	if (!IsValid(BGGameState)) return;

	// 현재 턴인 플레이어인지 확인
	if (AllPlayerControllers[BGGameState->CurrentTurnPlayerIndex] != InChattingPlayerController)
	{
		// 자신의 턴이 아닐때
		InChattingPlayerController->ClientRPCPrintChatMessageString(TEXT("당신의 턴이 아닙니다!"));
		return;
	}

	// 숫자가 형식에 맞는지 확인
	if (IsGuessNumberString(InChatMessageString))
	{
		// 정상 입력이면 타이머 중지
		GetWorld()->GetTimerManager().ClearTimer(TurnTimerHandle);

		IncreaseGuessCount(InChattingPlayerController);
		FString JudgeResultString = JudgeResult(SecretNumberString, InChatMessageString);
		ABGPlayerState* BGPS = InChattingPlayerController->GetPlayerState<ABGPlayerState>();
		if (IsValid(BGPS))
		{
			FString FinalMessageString = FString::Printf(TEXT("%s : %s [%s]"),
				*BGPS->GetPlayerInfoString(), *InChatMessageString, *JudgeResultString);

			for (const auto& BGPlayerController : AllPlayerControllers)
			{
				if (IsValid(BGPlayerController))
				{
					BGPlayerController->ClientRPCPrintChatMessageString(FinalMessageString);
				}
			}
		}
		int32 StrikeCount = 0;
		if (JudgeResultString != TEXT("OUT"))
		{
			StrikeCount = FCString::Atoi(*JudgeResultString.Left(1));
		}
		
		bool bGameEnded = JudgeGame(InChattingPlayerController, StrikeCount);

		if (bGameEnded == false)
		{
			EndTurn(false);
		}
	}
	else
	{
		InChattingPlayerController->ClientRPCPrintChatMessageString(TEXT("잘못된 입력입니다. 다시 입력하세요."));
	}
}

void ABGGameModeBase::IncreaseGuessCount(ABGPlayerController* InChattingPlayerController)
{
	ABGPlayerState* BGPS = InChattingPlayerController->GetPlayerState<ABGPlayerState>();
	if (IsValid(BGPS) == true)
	{
		BGPS->CurrentGuessCount++;
	}
}

void ABGGameModeBase::ResetGame()
{
	GetWorld()->GetTimerManager().ClearTimer(TurnTimerHandle);
	SecretNumberString = GenerateSecretNumber();
	UE_LOG(LogTemp, Error, TEXT("%s"), *SecretNumberString);

	for (const auto& BGPlayerController : AllPlayerControllers)
	{
		ABGPlayerState* BGPS = BGPlayerController->GetPlayerState<ABGPlayerState>();
		if (IsValid(BGPS) == true)
		{
			BGPS->CurrentGuessCount = 0;
		}
	}

	ABGGameStateBase* BGGameState = GetGameState<ABGGameStateBase>();
	if (IsValid(BGGameState) == true)
	{
		BGGameState->CurrentTurnPlayerIndex = 0;
	}

	StartNextTurn();
}

bool ABGGameModeBase::JudgeGame(ABGPlayerController* InChattingPlayerController, int InStrikeCount)
{
	bool bGameEnded = false; 

	if (3 == InStrikeCount)
	{
		bGameEnded = true; 
		ABGPlayerState* BGPS = InChattingPlayerController->GetPlayerState<ABGPlayerState>();

		FString CombinedMessageString = TEXT("Someone has won the game.");
		if (IsValid(BGPS) == true)
		{
			CombinedMessageString = BGPS->PlayerNameString + TEXT(" has won the game.");
		}

		for (const auto& BGPlayerController : AllPlayerControllers)
		{
			if (IsValid(BGPlayerController))
			{
				BGPlayerController->NotificationText = FText::FromString(CombinedMessageString);
			}
		}

		ResetGame();
	}
	else
	{
		bool bIsDraw = true;
		for (const auto& BGPlayerController : AllPlayerControllers)
		{
			ABGPlayerState* BGPS = BGPlayerController->GetPlayerState<ABGPlayerState>();
			if (IsValid(BGPS) == true)
			{
				if (BGPS->CurrentGuessCount < BGPS->MaxGuessCount)
				{
					bIsDraw = false;
					break;
				}
			}
		}

		if (true == bIsDraw)
		{
			bGameEnded = true;
			for (const auto& BGPlayerController : AllPlayerControllers)
			{
				BGPlayerController->NotificationText = FText::FromString(TEXT("Draw..."));
			}

			ResetGame();
		}
	}

	return bGameEnded;
}

void ABGGameModeBase::StartNextTurn()
{
	ABGGameStateBase* BGGameState = GetGameState<ABGGameStateBase>();
	if (!IsValid(BGGameState)) return;

	// 남은 시간을 30초로 초기화
	BGGameState->RemainTime = 30;

	// 1초마다 UpdateTime 함수를 반복 실행하도록 타이머 설정
	GetWorld()->GetTimerManager().SetTimer(
		TurnTimerHandle,
		this,
		&ABGGameModeBase::UpdateTime,
		1.0f,
		true);
}

void ABGGameModeBase::UpdateTime()
{
	ABGGameStateBase* BGGameState = GetGameState<ABGGameStateBase>();
	if (!IsValid(BGGameState)) return;

	// 시간 감소
	BGGameState->RemainTime--;

	// 시간이 0 이하가 되면 턴 종료 처리
	if (BGGameState->RemainTime <= 0)
	{
		GetWorld()->GetTimerManager().ClearTimer(TurnTimerHandle);
		EndTurn(true);
	}
}

void ABGGameModeBase::EndTurn(bool bIsTimeOut)
{
	ABGGameStateBase* BGGameState = GetGameState<ABGGameStateBase>();
	if (!IsValid(BGGameState)) return;

	ABGPlayerController* CurrentPC = AllPlayerControllers[BGGameState->CurrentTurnPlayerIndex];

	if (bIsTimeOut)
	{
		// 시간 초과 시 메세지를 띄우고 기회 차감
		CurrentPC->ClientRPCPrintChatMessageString(TEXT("시간 초과! 기회가 1회 소진됩니다."));
		IncreaseGuessCount(CurrentPC);
	}

	// 다음 플레이어로 인덱스 넘기기
	BGGameState->CurrentTurnPlayerIndex = (BGGameState->CurrentTurnPlayerIndex + 1) % AllPlayerControllers.Num();

	StartNextTurn();
}
