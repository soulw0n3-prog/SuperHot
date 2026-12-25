#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SuperHot/AIBots/BotCharacter.h"
#include "BotSpawner.generated.h"

class UArrowComponent;

USTRUCT(BlueprintType)
struct FBotSpawnItem
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bot") 
	EBotRole Role = EBotRole::Universal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bot", meta = (EditCondition = "Role == EBotRole::Universal", EditConditionHides))
	bool bSpawnWithWeapon = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bot", meta = (EditCondition = "Role == EBotRole::StationaryShooter", EditConditionHides))
	AActor* PostTargetActor = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bot", meta = (ClampMin = "-1"))
	int32 SpawnPointIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bot", meta = (ClampMin = "0.0"))
	float DelayFromWaveStart = 0.0f;
};

USTRUCT(BlueprintType)
struct FBotWave
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave") TArray<FBotSpawnItem> BotsInWave;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave", meta = (ClampMin = "0.0")) float DelayAfterWaveCleared = 1.5f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAllWavesCompletedSignature);

UCLASS()
class SUPERHOT_API ABotSpawner : public AActor
{
	GENERATED_BODY()

public:
	ABotSpawner();

protected:
	virtual void BeginPlay() override;

public:
	UFUNCTION(BlueprintCallable, Category = "Spawner") void StartSpawning();

	UFUNCTION(BlueprintCallable, Category = "Spawner") void StopSpawning();

	UPROPERTY(BlueprintAssignable, Category = "Spawner|Events") FOnAllWavesCompletedSignature OnAllWavesCompleted;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") USceneComponent* RootScene;

#if WITH_EDITORONLY_DATA
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") UArrowComponent* ForwardArrow;
#endif

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner") TSubclassOf<ABotCharacter> BotClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner") TArray<AActor*> SpawnPoints;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner") TArray<FBotWave> Waves;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner") bool bAutoStartOnBeginPlay = true;

private:
	void StartCurrentWave();
	void SpawnBotItem(int32 WaveIndex, int32 BotIndex);
	void CheckWaveStatus();

	FTimerHandle NextWaveTimerHandle;
	FTimerHandle WaveCheckTimerHandle;
	TArray<FTimerHandle> BotSpawnTimers;

	int32 CurrentWaveIndex = 0;
	int32 SpawnedCountInCurrentWave = 0;
	int32 TotalBotsInCurrentWave = 0;

	UPROPERTY() TArray<TWeakObjectPtr<ABotCharacter>> ActiveWaveBots;
};