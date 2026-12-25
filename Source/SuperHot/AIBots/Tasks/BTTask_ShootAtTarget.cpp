#include "BTTask_ShootAtTarget.h"
#include "AIController.h"
#include "SuperHot/AIBots/BotCharacter.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Kismet/KismetMathLibrary.h"

UBTTask_ShootAtTarget::UBTTask_ShootAtTarget()
{
    NodeName = "Shoot At Target";
}

EBTNodeResult::Type UBTTask_ShootAtTarget::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    AAIController* AIController = OwnerComp.GetAIOwner();
    if (!AIController) return EBTNodeResult::Failed;

    ABotCharacter* Bot = Cast<ABotCharacter>(AIController->GetPawn());
    if (Bot && Bot->HasWeapon() && Bot->GetCurrentState() != EBotState::Dead)
    {
        Bot->SetBotState(EBotState::Shooting);
        Bot->ShootWeapon();

        return EBTNodeResult::Succeeded;
    }
    return EBTNodeResult::Failed;
}