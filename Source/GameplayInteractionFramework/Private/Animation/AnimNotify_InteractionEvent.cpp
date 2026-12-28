// Copyright (c) 2026 Shankharaj Datta. All Rights Reserved. Licensed under the MIT License.

#include "Animation/AnimNotify_InteractionEvent.h"
#include "Components/InteractionDetectorComponent.h"
#include "Components/InteractableComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Types/InteractionNativeTags.h"

UAnimNotify_InteractionEvent::UAnimNotify_InteractionEvent()
{
	EventTag = InteractionNativeTags::Event_Commit.GetTag();

#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(0, 200, 255, 255);
#endif
}

void UAnimNotify_InteractionEvent::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!MeshComp)
	{
		return;
	}

	AActor* OwnerActor = MeshComp->GetOwner();
	if (!OwnerActor)
	{
		return;
	}

	if (UInteractionDetectorComponent* DetectorComp = OwnerActor->FindComponentByClass<UInteractionDetectorComponent>())
	{
		DetectorComp->HandleInteractionEvent(EventTag);
	}

	if (UInteractableComponent* InteractableComp = OwnerActor->FindComponentByClass<UInteractableComponent>())
	{
		InteractableComp->HandleInteractionEvent(EventTag);
	}
}

FString UAnimNotify_InteractionEvent::GetNotifyName_Implementation() const
{
	if (EventTag.IsValid())
	{
		return FString::Printf(TEXT("Interaction: %s"), *EventTag.ToString());
	}

	return TEXT("Interaction Event");
}
