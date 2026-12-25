#include "BotSpawner.h"
#include "Components/ArrowComponent.h"

ABotSpawner::ABotSpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	RootComponent = RootScene;

#if WITH_EDITORONLY_DATA
	ForwardArrow = CreateDefaultSubobject<UArrowComponent>(TEXT("ForwardArrow"));
	ForwardArrow->SetupAttachment(RootComponent);
#endif
}

void ABotSpawner::BeginPlay()
{
	Super::BeginPlay();

	if (bAutoStartOnBeginPlay)
	{
		StartSpawning();
	}
}

void ABotSpawner::StartSpawning()
{
	if (!BotClass || Waves.Num() == 0) return;

	StopSpawning();
	CurrentWaveIndex = 0;
	StartCurrentWave();
}

void ABotSpawner::StopSpawning()
{
	GetWorldTimerManager().ClearTimer(NextWaveTimerHandle);
	GetWorldTimerManager().ClearTimer(WaveCheckTimerHandle);

	for (FTimerHandle& Handle : BotSpawnTimers)
	{
		GetWorldTimerManager().ClearTimer(Handle);
	}
	BotSpawnTimers.Empty();
}

void ABotSpawner::StartCurrentWave()
{
	if (!Waves.IsValidIndex(CurrentWaveIndex))
	{
		OnAllWavesCompleted.Broadcast();
		return;
	}

	const FBotWave& Wave = Waves[CurrentWaveIndex];
	if (Wave.BotsInWave.Num() == 0)
	{
		CurrentWaveIndex++;
		StartCurrentWave();
		return;
	}

	ActiveWaveBots.Empty();
	BotSpawnTimers.Empty();
	SpawnedCountInCurrentWave = 0;
	TotalBotsInCurrentWave = Wave.BotsInWave.Num();

	GetWorldTimerManager().SetTimer(
		WaveCheckTimerHandle,
		this,
		&ABotSpawner::CheckWaveStatus,
		0.25f,
		true
	);

	int32 WaveIdx = CurrentWaveIndex;
	for (int32 i = 0; i < Wave.BotsInWave.Num(); ++i)
	{
		float Delay = Wave.BotsInWave[i].DelayFromWaveStart;
		if (Delay <= 0.0f)
		{
			SpawnBotItem(WaveIdx, i);
		}
		else
		{
			FTimerHandle Handle;
			FTimerDelegate Delegate = FTimerDelegate::CreateUObject(this, &ABotSpawner::SpawnBotItem, WaveIdx, i);
			GetWorldTimerManager().SetTimer(Handle, Delegate, Delay, false);
			BotSpawnTimers.Add(Handle);
		}
	}
}

void ABotSpawner::SpawnBotItem(int32 WaveIndex, int32 BotIndex)
{
	if (!GetWorld() || !BotClass || !Waves.IsValidIndex(WaveIndex)) return;
	if (!Waves[WaveIndex].BotsInWave.IsValidIndex(BotIndex)) return;

	const FBotSpawnItem& Item = Waves[WaveIndex].BotsInWave[BotIndex];

	AActor* SpawnAnchor = this;
	if (SpawnPoints.Num() > 0)
	{
		if (Item.SpawnPointIndex == -1)
		{
			int32 RandIdx = FMath::RandRange(0, SpawnPoints.Num() - 1);
			if (SpawnPoints[RandIdx])
			{
				SpawnAnchor = SpawnPoints[RandIdx];
			}
		}
		else if (SpawnPoints.IsValidIndex(Item.SpawnPointIndex) && SpawnPoints[Item.SpawnPointIndex])
		{
			SpawnAnchor = SpawnPoints[Item.SpawnPointIndex];
		}
	}

	FTransform SpawnTransform(SpawnAnchor->GetActorRotation(), SpawnAnchor->GetActorLocation());

	ABotCharacter* NewBot = GetWorld()->SpawnActorDeferred<ABotCharacter>(
		BotClass,
		SpawnTransform,
		this,
		nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn
	);

	if (NewBot)
	{
		NewBot->BotRole = Item.Role;
		NewBot->bSpawnWithWeapon = Item.bSpawnWithWeapon;
		NewBot->PostTargetActor = Item.PostTargetActor;

		NewBot->FinishSpawning(SpawnTransform);
		ActiveWaveBots.Add(NewBot);
	}

	SpawnedCountInCurrentWave++;
}

void ABotSpawner::CheckWaveStatus()
{
	ActiveWaveBots.RemoveAll([](const TWeakObjectPtr<ABotCharacter>& BotPtr)
		{
			return !BotPtr.IsValid() || BotPtr->GetCurrentState() == EBotState::Dead;
		});

	if (SpawnedCountInCurrentWave >= TotalBotsInCurrentWave && ActiveWaveBots.Num() == 0)
	{
		GetWorldTimerManager().ClearTimer(WaveCheckTimerHandle);
		BotSpawnTimers.Empty();

		float DelayBeforeNextWave = Waves[CurrentWaveIndex].DelayAfterWaveCleared;
		CurrentWaveIndex++;

		if (Waves.IsValidIndex(CurrentWaveIndex))
		{
			if (DelayBeforeNextWave <= 0.0f)
			{
				StartCurrentWave();
			}
			else
			{
				GetWorldTimerManager().SetTimer(NextWaveTimerHandle, this, &ABotSpawner::StartCurrentWave, DelayBeforeNextWave, false);
			}
		}
		else
		{
			OnAllWavesCompleted.Broadcast();
		}
	}
}