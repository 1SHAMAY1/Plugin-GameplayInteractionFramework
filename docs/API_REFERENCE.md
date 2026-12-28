# GameplayInteractionFramework — C++ & Blueprint API Reference

> Part of the nested documentation for **GameplayInteractionFramework**: [README](../README.md) · [User Guide](USER_GUIDE.md) · [Architecture](ARCHITECTURE.md)

## Complete C++ & Blueprint API Reference

> Verified directly from `Source/**/Public/*.h`. Every signature, access flag, and description below matches the actual header declarations.

### `UAsyncAction_PerformInteraction` (`Source/GameplayInteractionFramework/Public/Async/AsyncAction_PerformInteraction.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `static UAsyncAction_PerformInteraction* PerformInteractionAsync(UObject* WorldContextObject, UInteractionDetectorComponent* DetectorComponent, UObject* TargetObject = nullptr, float TimeoutSeconds = 10.0f)` | BP Callable | Latent Blueprint node to initiate and monitor an interaction. @param WorldContextObject Context object to access World @param DetectorComponent The player's detector component @param TargetObject Optional specific target object (if null, uses detector's focused target) @param TimeoutSeconds Maximum time before failing with Timeout (default 10s) |
| `void HandleInteractionStarted(FGameplayTag ModeTag, UObject* Target)` | C++ / UObject | — |
| `void HandleProgressUpdated(float ProgressRatio, FGameplayTag ModeTag, UObject* Target)` | C++ / UObject | — |
| `void HandleInteractionCompleted(UObject* Target)` | C++ / UObject | — |
| `void HandleInteractionCanceled(FGameplayTag ReasonTag, UObject* Target)` | C++ / UObject | — |

### `UInteractableComponent` (`Source/GameplayInteractionFramework/Public/Components/InteractableComponent.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `float GetEffectiveInteractionDistance() const` | BP Pure | Gets the effective interaction distance (resolves project default if <= 0) |
| `FTransform GetSmartPointWorldTransform(int32 PointIndex) const` | BP Pure | Gets the world transform of a smart point by index |
| `int32 GetSmartPointCount() const` | BP Pure | Gets the total number of smart interaction points (at least 1 is guaranteed) |
| `int32 FindClosestSmartPointIndex(const FVector& InteractorLocation) const` | BP Pure | Finds the best/closest smart point index to the given world location |
| `void HandleInteractionEvent(FGameplayTag EventTag)` | BP Callable | Dispatches an animation or signal event tag into this interactable |
| `EInteractionValidationResult EvaluateEligibility(const FInteractionFrameworkContext& Context, FGameplayTagContainer& OutFailureTags) const` | BP Callable | Checks eligibility and returns detailed validation result code |
| `void SetIsInteractable(bool bNewInteractable)` | BP Callable, Authority Only | Sets interactable availability (Server authoritative) |
| `void SetInteractionState(FGameplayTag NewStateTag, AActor* Instigator)` | BP Callable, Authority Only | Sets active interaction state and synchronizes via RepNotify (Server authoritative) |
| `void RecordServerHoldStart(AActor* Instigator, double StartTimeOverride = -999999.0)` | BP Callable, Authority Only | Records start time on server for anti-speedhack hold validation |
| `bool ValidateServerHoldTiming(AActor* Instigator, float RequiredDuration, float& OutElapsedTime) const` | BP Callable, Authority Only | Validates whether client hold elapsed time meets server anti-speedhack requirements |
| `void ClearServerHoldStart(AActor* Instigator)` | BP Callable, Authority Only | Clears server hold timing record for an instigator |
| `FGuid GetActiveTransactionId() const` | BP Pure | Gets active transaction GUID if in progress |
| `bool BeginAsyncInteraction(FGuid TransactionId, AActor* Instigator)` | BP Callable, Authority Only | Begins asynchronous interaction, entering PendingCommit state and setting lock |
| `bool CommitAsyncInteraction(FGuid TransactionId, AActor* Instigator)` | BP Callable, Authority Only | Commits asynchronous interaction on success, transitioning to Completed state |
| `bool RollbackAsyncInteraction(FGuid TransactionId, FGameplayTag ReasonTag, AActor* Instigator)` | BP Callable, Authority Only | Rolls back asynchronous interaction on failure, resetting to Available and notifying client |
| `void HandleLeaseExpired()` | BP Callable, Authority Only | Handles or forces lease expiration (TTL anti-starvation) |
| `void HandleInstigatorEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason)` | BP Callable, Authority Only | Handler for instigator actor destruction mid-interaction (crash / disconnect / Alt+F4) |
| `virtual void OnRep_IsInteractable()` | C++ / UObject | RepNotify for bIsInteractable |
| `virtual void OnRep_InteractionState(const FInteractionReplicatedState& PreviousState)` | C++ / UObject | RepNotify for InteractionState (Zero Multicasts) |

### `UInteractionDetectorComponent` (`Source/GameplayInteractionFramework/Public/Components/InteractionDetectorComponent.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `void PerformDetection()` | BP Callable | Performs the candidate discovery trace and scores all candidate targets |
| `UObject* GetFocusedTarget() const` | BP Pure | Gets the current primary focused interactable target |
| `int32 GetFocusedPointIndex() const` | BP Pure | Gets the active smart point index of the current focused candidate |
| `const TArray<FInteractionCandidate>& GetCandidates() const` | BP Pure | Gets all evaluated candidate targets from the last detection pass |
| `float CalculateCandidateScore(float Distance, float MaxDistance, float DotAngle, int32 Priority) const` | BP Pure | Calculates composite score for a candidate target |
| `void StartInteract()` | BP Callable | Triggered when the interact button is pressed down |
| `void StopInteract()` | BP Callable | Triggered when the interact button is released |
| `void TapInteract()` | BP Callable | Triggered on discrete button tap (for RapidTap mode) |
| `void CancelInteract(FGameplayTag ReasonTag)` | BP Callable | Cancels the active interaction |
| `void HandleInteractionEvent(FGameplayTag EventTag)` | BP Callable | Handles incoming animation notify or external signal event tag |
| `float GetCurrentProgressRatio() const` | BP Pure | Gets current normalized progress (0.0 - 1.0) for active continuous interactions |
| `bool IsInteracting() const` | BP Pure | Checks whether an interaction is actively in progress |
| `int32 GetDetectionPassCount() const` | BP Pure | Gets total detection passes performed (for profiling, debugging, and benchmarks) |
| `void ResetDetectionPassCount()` | BP Callable | Resets detection pass counter |
| `FGuid GetCurrentTransactionId() const` | BP Pure | Gets active transaction GUID if in progress |
| `void Server_StartInteract(UObject* TargetObject, int32 PointIndex, FGuid TransactionId)` | Server RPC | Requests server to initiate interaction with the given target |
| `void Server_CompleteHoldInteract(UObject* TargetObject, int32 PointIndex, FGuid TransactionId)` | Server RPC | Requests server to commit hold interaction completion |
| `void Server_CancelInteract(UObject* TargetObject, FGameplayTag ReasonTag, FGuid TransactionId)` | Server RPC | Notifies server that interaction was canceled by client |
| `void Client_RejectInteraction(UObject* TargetObject, FGameplayTag ReasonTag)` | Client RPC | Client RPC: Server rejected interaction attempt with specific gameplay failure reason |
| `class UInteractionLocalPlayerSubsystem* GetLocalPlayerSubsystem() const` | BP Pure | Helper to retrieve the owning local player subsystem for decoupled UI dispatch |

### `UInteractionFunctionLibrary` (`Source/GameplayInteractionFramework/Public/FunctionLibraries/InteractionFunctionLibrary.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `static float CalculateDirectionalScore(float Distance, float MaxDistance, float DotAngle, int32 Priority, float WeightDot = 0.5f, float WeightDist = 0.3f, float WeightPriority = 0.2f)` | BP Pure | Calculates directional candidate score using facing dot, distance, and priority weights |
| `static bool EvaluateActorTags(const AActor* Actor, const FGameplayTagQuery& RequiredTags, const FGameplayTagContainer& BlockedTags)` | BP Pure | Evaluates whether a given actor satisfies required and blocked tag criteria |
| `static int32 FindClosestPointIndex(const TArray<FVector>& Points, const FVector& QueryLocation)` | BP Pure | Finds the index of the closest point in an array to a query location |
| `static FText GetValidationResultDescription(EInteractionValidationResult Result)` | BP Pure | Formats a validation failure result into a user-facing or debug localized text |

### `IInteractableTarget` (`Source/GameplayInteractionFramework/Public/Interfaces/InteractableTarget.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `bool CanInteract(const FInteractionFrameworkContext& Context, FGameplayTagContainer& OutFailureTags) const` | BP Native Event | Checks whether the target is currently available and valid for interaction |
| `FInteractionPromptData GetPromptData(int32 PointIndex) const` | BP Native Event | Returns UI display information for this target or specific smart point |
| `TArray<FSmartInteractionPoint> GetSmartPoints() const` | BP Native Event | Returns array of smart interaction sockets/offsets |
| `void OnInteractionStarted(const FInteractionFrameworkContext& Context)` | BP Native Event | Called when interaction begins (e.g., button down) |
| `void OnInteractionProgress(const FInteractionFrameworkContext& Context, float ProgressRatio)` | BP Native Event | Called on tick updates during continuous interactions (e.g., Hold progress ratio 0.0 - 1.0) |
| `void OnInteractionCompleted(const FInteractionFrameworkContext& Context)` | BP Native Event | Called when interaction condition is successfully satisfied |
| `void OnInteractionCanceled(const FInteractionFrameworkContext& Context, FGameplayTag ReasonTag)` | BP Native Event | Called when interaction is canceled, released early, or interrupted |
| `void OnFocusGained(const FInteractionFrameworkContext& Context)` | BP Native Event | Called when detector begins focusing this target (for custom outlines, highlights) |
| `void OnFocusLost(const FInteractionFrameworkContext& Context)` | BP Native Event | Called when detector stops focusing this target |

### `IInteractionInstigator` (`Source/GameplayInteractionFramework/Public/Interfaces/InteractionInstigator.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `void GetInteractionViewPoint(FVector& OutLocation, FRotator& OutRotation) const` | BP Native Event | Returns the origin and direction for interaction traces (e.g., Camera or Eyes location) |
| `FGameplayTagContainer GetInstigatorTags() const` | BP Native Event | Returns current gameplay tags carried by this instigator (for tag requirement queries) |
| `bool CanInitiateInteractions() const` | BP Native Event | Checks whether this instigator is currently permitted to interact (not dead, stunned, climbing, etc.) |

### `IInteractionTraceStrategy` (`Source/GameplayInteractionFramework/Public/Interfaces/InteractionTraceStrategy.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `bool ExecuteTrace(AActor* InstigatorActor, float MaxDistance, ECollisionChannel TraceChannel, TArray<FHitResult>& OutHits) const` | BP Native Event | Executes a trace to discover candidate interactable targets. @param InstigatorActor The actor performing the trace (character, pawn, controller, vehicle). @param MaxDistance Maximum trace distance. @param TraceChannel Collision channel to query against. @param OutHits Array of hit results returned by the trace query. @return True if one or more potential hit targets were detected. |

### `IInteractionValidatorPolicy` (`Source/GameplayInteractionFramework/Public/Interfaces/InteractionValidatorPolicy.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `EInteractionValidationResult ValidateInteraction(const FInteractionFrameworkContext& Context, const UObject* Target) const` | BP Native Event | Validates whether an interaction is permitted by this policy |
| `FGameplayTag GetPolicyFailureTag() const` | BP Native Event | Returns the failure reason tag if validation fails |

### `UInteractionLocalPlayerSubsystem` (`Source/GameplayInteractionFramework/Public/Subsystems/InteractionLocalPlayerSubsystem.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `void NotifyFocusedTargetChanged(UObject* NewTarget, const FInteractionPromptData& PromptData)` | BP Callable | — |
| `void NotifyInteractionProgress(float ProgressRatio, FGameplayTag ModeTag, UObject* Target)` | BP Callable | — |
| `void NotifyInteractionCanceled(FGameplayTag ReasonTag, UObject* Target)` | BP Callable | — |
| `void NotifyInteractionCompleted(UObject* Target)` | BP Callable | — |
| `UObject* GetCurrentFocusedTarget() const` | BP Pure | — |
| `FInteractionPromptData GetCurrentPromptData() const` | BP Pure | — |
| `float GetCurrentProgressRatio() const` | BP Pure | — |

### `UInteractionPersistenceSubsystem` (`Source/GameplayInteractionFramework/Public/Subsystems/InteractionPersistenceSubsystem.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `void SetPersistentState(FGameplayTag StateTag, FGameplayTag NewValue, const FString& PlayerId = TEXT(""), EInteractionPersistenceScope Scope = EInteractionPersistenceScope::WorldShared)` | BP Callable, Authority Only | Sets persistent state for a gameplay tag. @param StateTag The persistent state identifier (e.g. World.Door.GateA_Unlocked) @param NewValue The state value tag (e.g. Interaction.State.Completed) @param PlayerId Optional unique player ID (used when Scope is InstigatorScoped) @param Scope WorldShared (affects all players) or InstigatorScoped (personal mission) |
| `bool GetPersistentState(FGameplayTag StateTag, FGameplayTag& OutValue, const FString& PlayerId = TEXT(""), EInteractionPersistenceScope Scope = EInteractionPersistenceScope::WorldShared) const` | BP Pure | Retrieves persistent state for a gameplay tag. @param StateTag The persistent state identifier @param OutValue Out parameter receiving the state value tag @param PlayerId Optional player ID for InstigatorScoped lookups @param Scope WorldShared or InstigatorScoped @return True if a record exists |
| `bool HasCompleted(FGameplayTag StateTag, const FString& PlayerId = TEXT(""), EInteractionPersistenceScope Scope = EInteractionPersistenceScope::WorldShared) const` | BP Pure | Checks whether a persistent interaction has been completed. |
| `bool CheckMultiSwitchRequirements(const FGameplayTagContainer& RequiredSwitchTags, const FGameplayTag& RequiredStateTag) const` | BP Pure | Verifies whether all switches in a multi-switch requirement container are active. Enables cross-level puzzles (e.g. 4 switches across 4 levels opening a single gate). |
| `void ResetLedger()` | BP Callable, Authority Only | Resets all persistent ledgers (for new game / reset test runs) |
| `int32 GetWorldRecordCount() const` | BP Pure | Gets total count of WorldShared records |
| `int32 GetPlayerRecordCount(const FString& PlayerId) const` | BP Pure | Gets total count of records for a specific player |

### `UInteractionWorldSubsystem` (`Source/GameplayInteractionFramework/Public/Subsystems/InteractionWorldSubsystem.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `void RegisterInteractable(UInteractableComponent* Component)` | BP Callable | Registers an interactable component with the world spatial registry |
| `void UnregisterInteractable(UInteractableComponent* Component)` | BP Callable | Unregisters an interactable component from the world spatial registry |
| `int32 GetInteractablesInRadius(const FVector& Location, float Radius, TArray<UInteractableComponent*>& OutInteractables) const` | BP Callable | Fast broad-phase radius query returning all valid interactables within Radius of Location |
| `int32 GetRegisteredCount() const` | BP Pure | Gets the total count of registered interactables |

### `UInteractionPromptWidgetBase` (`Source/GameplayInteractionFramework/Public/UI/InteractionPromptWidgetBase.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `UObject* GetFocusedTarget() const` | BP Pure | Gets the current focused target object |
| `FInteractionPromptData GetPromptData() const` | BP Pure | Gets the current interaction prompt data |
| `float GetProgressRatio() const` | BP Pure | Gets the current interaction progress ratio (0.0 - 1.0) |
| `bool HasFocusedTarget() const` | BP Pure | Whether a target is currently focused |
| `void BP_OnFocusedTargetChanged(UObject* NewTarget, const FInteractionPromptData& PromptData)` | BP Implementable | Called when a new interactable target gains focus |
| `void BP_OnInteractionProgress(float ProgressRatio, FGameplayTag ModeTag, UObject* Target)` | BP Implementable | Called as continuous hold or rapid-tap interaction progresses (0.0 to 1.0) |
| `void BP_OnInteractionCanceled(FGameplayTag ReasonTag, UObject* Target)` | BP Implementable | Called when an interaction is canceled or rejected by the server |
| `void BP_OnInteractionCompleted(UObject* Target)` | BP Implementable | Called when an interaction completes successfully |
| `virtual void HandleFocusedTargetChanged(UObject* NewTarget, const FInteractionPromptData& PromptData)` | C++ / UObject | — |
| `virtual void HandleInteractionProgress(float ProgressRatio, FGameplayTag ModeTag, UObject* Target)` | C++ / UObject | — |
| `virtual void HandleInteractionCanceled(FGameplayTag ReasonTag, UObject* Target)` | C++ / UObject | — |
| `virtual void HandleInteractionCompleted(UObject* Target)` | C++ / UObject | — |
