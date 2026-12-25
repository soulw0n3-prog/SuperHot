#include "BTTask_ClearStun.h"
#include "AIController.h"
#include "SuperHot/AIBots/BotCharacter.h"

UBTTask_ClearStun::UBTTask_ClearStun()
{
    NodeName = "Wait And Clear Stun";
    StunTime = 1.5f;
    bNotifyTick = true; 
}

EBTNodeResult::Type UBTTask_ClearStun::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    return EBTNodeResult::InProgress;
}

void UBTTask_ClearStun::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    AAIController* AIC = OwnerComp.GetAIOwner();
    ABotCharacter* Bot = AIC ? Cast<ABotCharacter>(AIC->GetPawn()) : nullptr;
    if (!Bot)
    {
        FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
        return;
    }

    if (Bot->GetWorld()->GetTimeSeconds() - Bot->LastHitTime >= StunTime)
    {
        Bot->SetBotState(EBotState::Moving);
        FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
    }
}