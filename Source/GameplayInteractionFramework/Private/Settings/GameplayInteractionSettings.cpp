// Copyright (c) 2026 Shankharaj Datta. All Rights Reserved. Licensed under the MIT License.

#include "Settings/GameplayInteractionSettings.h"
#include "Types/InteractionNativeTags.h"

UGameplayInteractionSettings::UGameplayInteractionSettings()
{
	DefaultInteractionModeTag = InteractionNativeTags::Mode_Instant;
	DefaultTraceShapeTag = InteractionNativeTags::TraceShape_CameraLine;
}

const UGameplayInteractionSettings* UGameplayInteractionSettings::Get()
{
	return GetDefault<UGameplayInteractionSettings>();
}
