//#include "BTService_FindClosestTarget.h"
//#include "AIController.h"
//#include "BehaviorTree/BlackboardComponent.h"
//#include "EngineUtils.h"
//#include "Kismet/GameplayStatics.h"
//#include "SuperHot/AIBots/BotCharacter.h"
//#include "SuperHot/Weapons/Pistol.h"
//
//UBTService_FindClosestTarget::UBTService_FindClosestTarget()
//{
//    NodeName = "Find Closest Target Dynamic";
//    PerceptionRadius = 2000.0f; // 20 метров радиус обзора по умолчанию
//
//    // Привязка имен ключей по умолчанию
//    TargetActorKey.SelectedKeyName = TEXT("TargetActor");
//    WeaponActorKey.SelectedKeyName = TEXT("WeaponActor");
//    WeaponClass = AActor::StaticClass();
//}
//
//void UBTService_FindClosestTarget::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
//{
//    Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
//
//    AAIController* AIController = OwnerComp.GetAIOwner();
//    UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
//    if (!AIController || !Blackboard) return;
//
//    ABotCharacter* Bot = Cast<ABotCharacter>(AIController->GetPawn());
//    if (!Bot || Bot->GetCurrentState() == EBotState::Dead) return;
//
//    // Не меняем цель, пока бот занят анимацией подбора, удара, выстрела или оглушен
//    EBotState State = Bot->GetCurrentState();
//    if (State == EBotState::PickingUpGun ||
//        State == EBotState::Attacking ||
//        State == EBotState::Stunned ||
//        State == EBotState::Shooting)
//    {
//        return;
//    }
//
//    FVector BotLocation = Bot->GetActorLocation();
//
//    // 1. Находим игрока и расстояние до него
//    APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
//    float DistanceToPlayer = MAX_FLT;
//    if (PlayerPawn)
//    {
//        DistanceToPlayer = FVector::Dist(BotLocation, PlayerPawn->GetActorLocation());
//        // Если игрок за пределами радиуса видимости, считаем, что его нет
//        if (DistanceToPlayer > PerceptionRadius)
//        {
//            DistanceToPlayer = MAX_FLT;
//            PlayerPawn = nullptr;
//        }
//    }
//
//    // 2. Находим ближайшее оружие на земле (только если у бота ЕЩЕ НЕТ оружия)
//    AActor* NearestWeapon = nullptr;
//    float DistanceToWeapon = MAX_FLT;
//
//    if (!Bot->HasWeapon())
//    {
//        float BestWeaponDist = PerceptionRadius;
//        for (TActorIterator<AActor> It(GetWorld(), WeaponClass); It; ++It)
//        {
//            AActor* Weapon = *It;
//            if (Weapon && Weapon != Bot && Weapon->GetOwner() == nullptr)
//            {
//                // --- ПРОВЕРКА СОСТОЯНИЯ ПОЛЕТА ПИСТОЛЕТА ---
//                if (APistol* Pistol = Cast<APistol>(Weapon))
//                {
//                    // Если пистолет ВСЕ ЕЩЕ ЛЕТИТ (bIsFlyingState == true), 
//                    // бот его полностью игнорирует и переходит к следующему предмету
//                    if (Pistol->GetFlyingState())
//                    {
//                        continue;
//                    }
//                }
//                // -------------------------------------------
//
//                float Dist = FVector::Dist(BotLocation, Weapon->GetActorLocation());
//                if (Dist < BestWeaponDist)
//                {
//                    BestWeaponDist = Dist;
//                    NearestWeapon = Weapon;
//                }
//            }
//        }
//        if (NearestWeapon)
//        {
//            DistanceToWeapon = BestWeaponDist;
//        }
//    }
//
//    // 3. Динамический выбор на основе расстояния
//    // Если у бота уже есть оружие, DistanceToWeapon будет равен MAX_FLT, и он всегда выберет игрока
//    if (DistanceToWeapon < DistanceToPlayer && NearestWeapon)
//    {
//        // Оружие ближе -> Идем за оружием
//        Blackboard->SetValueAsObject(WeaponActorKey.SelectedKeyName, NearestWeapon);
//        Blackboard->ClearValue(TargetActorKey.SelectedKeyName); // Стираем игрока, чтобы приоритет ушел ветке оружия
//    }
//    else if (PlayerPawn)
//    {
//        // Игрок ближе (или у нас уже есть пушка) -> Идем атаковать игрока
//        Blackboard->SetValueAsObject(TargetActorKey.SelectedKeyName, PlayerPawn);
//        Blackboard->ClearValue(WeaponActorKey.SelectedKeyName); // Стираем оружие
//    }
//    else
//    {
//        // Никого не нашли в радиусе видимости
//        Blackboard->ClearValue(WeaponActorKey.SelectedKeyName);
//        Blackboard->ClearValue(TargetActorKey.SelectedKeyName);
//    }
//}



#include "BTService_FindClosestTarget.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "SuperHot/AIBots/BotCharacter.h"
#include "SuperHot/Weapons/Pistol.h"
#include "SuperHot/Interfaces/InteractInterface.h"

UBTService_FindClosestTarget::UBTService_FindClosestTarget()
{
	NodeName = "Find Closest Target Dynamic";
	PerceptionRadius = 100000.0f;

	TargetActorKey.SelectedKeyName = TEXT("TargetActor");
	WeaponActorKey.SelectedKeyName = TEXT("WeaponActor");
	WeaponClass = APistol::StaticClass();
}

void UBTService_FindClosestTarget::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	if (!AIController || !Blackboard) return;

	ABotCharacter* Bot = Cast<ABotCharacter>(AIController->GetPawn());
	if (!Bot || Bot->GetCurrentState() == EBotState::Dead) return;

	EBotState State = Bot->GetCurrentState();
	if (State == EBotState::PickingUpGun ||
		State == EBotState::Attacking ||
		State == EBotState::Stunned ||
		State == EBotState::Shooting)
	{
		return;
	}

	FVector BotLocation = Bot->GetActorLocation();

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	float DistanceToPlayer = MAX_FLT;
	if (PlayerPawn)
	{
		DistanceToPlayer = FVector::Dist(BotLocation, PlayerPawn->GetActorLocation());
		if (DistanceToPlayer > PerceptionRadius)
		{
			DistanceToPlayer = MAX_FLT;
			PlayerPawn = nullptr;
		}
	}

	AActor* NearestWeapon = nullptr;
	float DistanceToWeapon = MAX_FLT;

	if (!Bot->HasWeapon() && Bot->GetBotRole() != EBotRole::MeleeOnly)
	{
		float BestWeaponDist = PerceptionRadius;
		UClass* SearchClass = WeaponClass ? *WeaponClass : APistol::StaticClass();

		for (TActorIterator<AActor> It(GetWorld(), SearchClass); It; ++It)
		{
			AActor* Weapon = *It;
			if (Weapon && Weapon != Bot && Weapon->GetOwner() == nullptr && Weapon->Implements<UInteractInterface>())
			{
				if (APistol* Pistol = Cast<APistol>(Weapon))
				{
					if (Pistol->GetFlyingState())
					{
						continue;
					}
				}

				float Dist = FVector::Dist(BotLocation, Weapon->GetActorLocation());
				if (Dist < BestWeaponDist)
				{
					BestWeaponDist = Dist;
					NearestWeapon = Weapon;
				}
			}
		}
		if (NearestWeapon)
		{
			DistanceToWeapon = BestWeaponDist;
		}
	}

	if (DistanceToWeapon < DistanceToPlayer && NearestWeapon)
	{
		Blackboard->SetValueAsObject(WeaponActorKey.SelectedKeyName, NearestWeapon);
		if (PlayerPawn)
		{
			Blackboard->SetValueAsObject(TargetActorKey.SelectedKeyName, PlayerPawn);
		}
		else
		{
			Blackboard->ClearValue(TargetActorKey.SelectedKeyName);
		}
	}
	else if (PlayerPawn)
	{
		Blackboard->SetValueAsObject(TargetActorKey.SelectedKeyName, PlayerPawn);
		Blackboard->ClearValue(WeaponActorKey.SelectedKeyName);
	}
	else
	{
		Blackboard->ClearValue(WeaponActorKey.SelectedKeyName);
		Blackboard->ClearValue(TargetActorKey.SelectedKeyName);
	}
}
