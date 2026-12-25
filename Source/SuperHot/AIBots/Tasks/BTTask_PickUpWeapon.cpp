#include "BTTask_PickUpWeapon.h"
#include "AIController.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Kismet/GameplayStatics.h"
#include "SuperHot/AIBots/BotCharacter.h"

UBTTask_PickUpWeapon::UBTTask_PickUpWeapon()
{
    NodeName = "Pick Up Weapon";
    WeaponKey.SelectedKeyName = TEXT("WeaponActor");

    bCreateNodeInstance = true;

    CachedOwnerComp = nullptr;
    CachedWeaponActor = nullptr;

    bNotifyTaskFinished = true;

}

EBTNodeResult::Type UBTTask_PickUpWeapon::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    AAIController* AIController = OwnerComp.GetAIOwner();
    UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
    if (!AIController || !Blackboard) return EBTNodeResult::Failed;

    ABotCharacter* Bot = Cast<ABotCharacter>(AIController->GetPawn());
    AActor* WeaponActor = Cast<AActor>(Blackboard->GetValueAsObject(WeaponKey.SelectedKeyName));

    if (Bot && WeaponActor)
    {
        AIController->SetFocus(WeaponActor);

        USkeletalMeshComponent* BotMesh = Bot->GetMesh();
        UAnimInstance* AnimInstance = BotMesh ? BotMesh->GetAnimInstance() : nullptr;

        if (AnimInstance)
        {
            CachedOwnerComp = &OwnerComp;
            CachedWeaponActor = WeaponActor;

            WeaponActor->OnDestroyed.RemoveAll(this);
            WeaponActor->OnDestroyed.AddDynamic(this, &UBTTask_PickUpWeapon::OnWeaponDestroyed);

            AnimInstance->OnPlayMontageNotifyBegin.RemoveAll(this);
            AnimInstance->OnPlayMontageNotifyBegin.AddDynamic(this, &UBTTask_PickUpWeapon::HandlePickUpNotify);
        }

        Bot->SetupWeapon(WeaponActor);

        return EBTNodeResult::InProgress;
    }
    return EBTNodeResult::Failed;
}

void UBTTask_PickUpWeapon::HandlePickUpNotify(FName NotifyName, const FBranchingPointNotifyPayload& Payload)
{
    if (NotifyName == TEXT("AttachWeapon") && CachedOwnerComp && CachedWeaponActor)
    {
        AAIController* AIController = CachedOwnerComp->GetAIOwner();
        UBlackboardComponent* Blackboard = CachedOwnerComp->GetBlackboardComponent();
        if (!AIController || !Blackboard) return;

        ABotCharacter* Bot = Cast<ABotCharacter>(AIController->GetPawn());

        if (!Bot || Bot->GetCurrentState() == EBotState::Dead || Bot->GetCurrentState() == EBotState::Stunned)
        {
            USkeletalMeshComponent* BotMesh = Bot ? Bot->GetMesh() : nullptr;
            UAnimInstance* AnimInstance = BotMesh ? BotMesh->GetAnimInstance() : nullptr;
            if (AnimInstance)
            {
                AnimInstance->OnPlayMontageNotifyBegin.RemoveAll(this);
            }

            UBehaviorTreeComponent* SavedComp = CachedOwnerComp;
            CachedOwnerComp = nullptr;
            CachedWeaponActor = nullptr;

            SavedComp->OnTaskFinished(this, EBTNodeResult::Failed);
            return;
        }
        CachedWeaponActor->OnDestroyed.RemoveAll(this);

        USkeletalMeshComponent* BotMesh = Bot->GetMesh();
        UAnimInstance* AnimInstance = BotMesh ? BotMesh->GetAnimInstance() : nullptr;

        if (Bot && BotMesh && AnimInstance)
        {
            AnimInstance->OnPlayMontageNotifyBegin.RemoveAll(this);

            Bot->EquipWeapon(CachedWeaponActor);

            Blackboard->ClearValue(WeaponKey.SelectedKeyName);

            APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(Bot->GetWorld(), 0);
            if (PlayerPawn)
            {
                Blackboard->SetValueAsObject(TEXT("TargetActor"), PlayerPawn);
            }

            if (Bot->TakePistolMontage)
            {
                AnimInstance->Montage_Play(Bot->TakePistolMontage);

                FOnMontageEnded MontageEndedDelegate;
                MontageEndedDelegate.BindLambda([this, Bot, Blackboard, AIController](UAnimMontage* Montage, bool bInterrupted)
                    {
                        if (!Bot || Bot->GetCurrentState() == EBotState::Dead || Bot->GetCurrentState() == EBotState::Stunned) return;

                        Bot->SetBotState(EBotState::Idle);

                        if (CachedOwnerComp)
                        {
                            UBehaviorTreeComponent* SavedComp = CachedOwnerComp;
                            CachedOwnerComp = nullptr;
                            CachedWeaponActor = nullptr;
                            SavedComp->OnTaskFinished(this, EBTNodeResult::Succeeded);
                        }
                    });

                AnimInstance->Montage_SetEndDelegate(MontageEndedDelegate, Bot->TakePistolMontage);
            }
            else
            {
                Bot->SetBotState(EBotState::Idle);
                UBehaviorTreeComponent* SavedComp = CachedOwnerComp;
                CachedOwnerComp = nullptr;
                CachedWeaponActor = nullptr;
                SavedComp->OnTaskFinished(this, EBTNodeResult::Succeeded);
            }
        }
    }
}

void UBTTask_PickUpWeapon::OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult)
{
    Super::OnTaskFinished(OwnerComp, NodeMemory, TaskResult);

    if (CachedWeaponActor)
    {
        CachedWeaponActor->OnDestroyed.RemoveAll(this);
    }


    if (TaskResult == EBTNodeResult::Failed || TaskResult == EBTNodeResult::Aborted)
    {
        AAIController* AIController = OwnerComp.GetAIOwner();
        if (AIController)
        {
            AIController->ClearFocus(EAIFocusPriority::Gameplay); // [1]
        }
        ABotCharacter* Bot = AIController ? Cast<ABotCharacter>(AIController->GetPawn()) : nullptr;
        USkeletalMeshComponent* BotMesh = Bot ? Bot->GetMesh() : nullptr;
        UAnimInstance* AnimInstance = BotMesh ? BotMesh->GetAnimInstance() : nullptr;

        if (AnimInstance)
        {
            AnimInstance->OnPlayMontageNotifyBegin.RemoveAll(this);
        }
    }
}
void UBTTask_PickUpWeapon::OnWeaponDestroyed(AActor* DestroyedActor)
{
    if (CachedOwnerComp)
    {
        AAIController* AIController = CachedOwnerComp->GetAIOwner();
        UBlackboardComponent* Blackboard = CachedOwnerComp->GetBlackboardComponent();
        ABotCharacter* Bot = AIController ? Cast<ABotCharacter>(AIController->GetPawn()) : nullptr;

        if (Blackboard)
        {
            Blackboard->ClearValue(WeaponKey.SelectedKeyName);
        }

        if (Bot)
        {
            Bot->SetBotState(EBotState::Idle);
            if (UAnimInstance* AnimInstance = Bot->GetMesh() ? Bot->GetMesh()->GetAnimInstance() : nullptr)
            {
                AnimInstance->OnPlayMontageNotifyBegin.RemoveAll(this);
                AnimInstance->Montage_Stop(0.15f);
            }
        }

        UBehaviorTreeComponent* SavedComp = CachedOwnerComp;
        CachedOwnerComp = nullptr;
        CachedWeaponActor = nullptr;

        SavedComp->OnTaskFinished(this, EBTNodeResult::Failed);
    }
}