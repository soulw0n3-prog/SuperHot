#include "BTTask_MeleeAttack.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "SuperHot/AIBots/BotCharacter.h"

UBTTask_MeleeAttack::UBTTask_MeleeAttack()
{
    NodeName = "Melee Attack";
    TargetKey.SelectedKeyName = TEXT("TargetActor");
}

EBTNodeResult::Type UBTTask_MeleeAttack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    AAIController* AIController = OwnerComp.GetAIOwner();
    UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
    if (!AIController || !Blackboard) return EBTNodeResult::Failed;

    ABotCharacter* Bot = Cast<ABotCharacter>(AIController->GetPawn());
    AActor* Target = Cast<AActor>(Blackboard->GetValueAsObject(TargetKey.SelectedKeyName));

    if (Bot && Target)
    {
        Bot->MeleeAttackTarget(Target);
        return EBTNodeResult::Succeeded;
    }
    return EBTNodeResult::Failed;
}