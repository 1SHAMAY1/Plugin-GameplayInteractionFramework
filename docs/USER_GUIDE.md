# Gameplay Interaction Framework — Complete User Guide

Welcome to the **Gameplay Interaction Framework** user guide. This document provides step-by-step instructions for designers and programmers to set up, configure, and extend the interaction system in Unreal Engine 5.

---

## Table of Contents

1. [Quick Start: Creating Your First Interactable Object](#1-quick-start-creating-your-first-interactable-object)
2. [Quick Start: Setting Up the Player Character](#2-quick-start-setting-up-the-player-character)
3. [Interaction Modes & Behaviors](#3-interaction-modes--behaviors)
   - [Instant Mode](#instant-mode)
   - [Hold Mode](#hold-mode)
   - [Rapid Tap Mode](#rapid-tap-mode)
   - [Toggle Mode](#toggle-mode)
4. [Using the Blueprint Async Action Node](#4-using-the-blueprint-async-action-node)
5. [Multiplayer Authority & Anti-Cheat](#5-multiplayer-authority--anti-cheat)
   - [Contention Locks](#contention-locks)
   - [Anti-Speedhack Verification](#anti-speedhack-verification)
   - [Disconnect & Crash Recovery](#disconnect--crash-recovery)
   - [3-Phase Async Commit Transactions](#3-phase-async-commit-transactions)
6. [Cross-Level Persistence & Metroidvania Coordination](#6-cross-level-persistence--metroidvania-coordination)
   - [WorldShared vs. InstigatorScoped](#worldshared-vs-instigatorscoped)
   - [World Partition Stream-In Hydration](#world-partition-stream-in-hydration)
   - [Multi-Switch Puzzles Across Levels](#multi-switch-puzzles-across-levels)
7. [Decoupled UI & Interaction Prompts](#7-decoupled-ui--interaction-prompts)
8. [Project Settings & Developer Configuration](#8-project-settings--developer-configuration)
9. [C++ Extension & Custom Trace Strategies](#9-c-extension--custom-trace-strategies)
10. [Troubleshooting & FAQ](#10-troubleshooting--faq)

---

## 1. Quick Start: Creating Your First Interactable Object

Follow these steps to turn any Blueprint Actor into an interactable object (e.g., a door, chest, or terminal):

1. Open your Actor Blueprint (or create a new one derived from `Actor`).
2. In the **Components** panel, click **Add** and search for **Interactable Component** (`UInteractableComponent`).
3. Select the `InteractableComponent` and configure its properties in the **Details** panel:
   - **Interaction Mode Tag**: Select `Interaction.Mode.Instant` (or `Hold`, `RapidTap`, `Toggle`).
   - **Interaction Distance**: Maximum reachable radius in centimeters (default: `250.0`).
   - **Prompt Data**:
     - `ActionText`: Enter text displayed to the player (e.g. `"Open Door"` or `"Search Chest"`).
     - `Subtext`: Optional context (e.g. `"[E] Interact"`).
4. In the Actor's **Event Graph**, select the `InteractableComponent`, right-click, and add event handlers:
   - **On Interaction Completed**: Fired on the authoritative server when interaction succeeds. Connect your gameplay logic here (e.g. play door opening timeline, grant inventory items, unlock door).
   - **On Interaction Started**: Fired when interaction begins.
   - **On Interaction Canceled**: Fired if instigator walks away, cancels, or aborts interaction prematurely.

```mermaid
graph LR
    A[Interaction Signal: StartInteract] --> B[Detector Component Evaluates]
    B --> C[Server Validates Range + LoS]
    C --> D[Interactable Executes OnInteractionCompleted]
    D --> E[Door Opens / Loot Added]
```

---

## 2. Quick Start: Setting Up the Player Character

To enable your player (or any instigator) to discover and trigger interactable objects:

1. Open your Player Character Blueprint (derived from `Character` or `Pawn`).
2. In the **Components** panel, click **Add** and select **Interaction Detector Component** (`UInteractionDetectorComponent`).
3. In your Character, Controller, or AI execution graph (e.g. Enhanced Input Action, VR motion grip, mobile touch event, or Behavior Tree):
   - **Interaction Begun / Down / Enter**: Call `StartInteract()` on the `InteractionDetectorComponent`.
   - **Interaction Ended / Up / Exit**: Call `StopInteract()` on the `InteractionDetectorComponent`.
4. (Optional) For rapid tapping / impulse mechanics:
   - Call `TapInteract()` on each pulse or tap event.

```
[ Input Source (Input Action / VR Grip / Mobile Touch / AI) ]
  ├── Begun / Pressed / Squeezed   ──► UInteractionDetectorComponent::StartInteract()
  └── Ended / Released / Released  ──► UInteractionDetectorComponent::StopInteract()
```

---

## 3. Interaction Modes & Behaviors

The framework natively supports 4 distinct interaction modes driven by `Interaction.Mode.*` GameplayTags. The input layer is **fully input-agnostic**—it operates on abstract signals (`StartInteract`, `StopInteract`, `TapInteract`, `ToggleInteract`), making it seamless for Keyboard, Gamepad, VR motion controllers, Mobile touchscreens, and AI bots.

### Instant Mode (`Interaction.Mode.Instant`)
- Executes immediately upon receiving a single `StartInteract()` signal if validation checks pass.
- Ideal for: Pickups, basic doors, buttons, talking to NPCs.
- Server validates range, line-of-sight, and tags before committing.

### Hold Mode (`Interaction.Mode.Hold`)
- Measures continuous engagement time between the `StartInteract()` signal and the `StopInteract()` signal against `HoldDuration` seconds (e.g. 2.0s).
- Dispatches continuous `OnInteractionProgress` events with normalized ratio `(0.0 - 1.0)`.
- If `StopInteract()` is signaled before `HoldDuration` is reached (e.g. VR grip released, touch ended, key released), the interaction cancels with `Interaction.CancelReason.KeyReleased`.
- **Server Authority**: The server measures time elapsed between `Server_StartInteract` and `Server_CompleteHoldInteract` against the player's round-trip ping to prevent speedhacks.
- Ideal for: Reviving teammates, defusing explosives, opening heavy bulkheads, channeled interactions.

### Rapid Tap Mode (`Interaction.Mode.RapidTap`)
- Accumulates progress upon each `TapInteract()` impulse signal.
- Configurable settings on `UInteractableComponent`:
  - `RequiredTapCount`: Number of impulse taps needed to finish (e.g. 10 taps).
  - `TapDecayRate`: Taps per second lost if player pauses tapping (e.g. 1.5 taps/s).
- Ideal for: Breaking free from grabs, prying open jammed crates, physical struggle mechanics.

### Toggle Mode (`Interaction.Mode.Toggle`)
- Switches state between on/off on each `ToggleInteract()` (or `StartInteract()`) signal.
- Tracks `bToggleState` and updates visual cues accordingly.
- Ideal for: Light switches, generator power toggles, valve controls.

---

## 4. Using the Blueprint Async Action Node

For complex gameplay sequences where you want to pause execution until an interaction completes, fails, or reports progress, use the **`Perform Interaction Async`** latent node:

1. In any Blueprint graph, right-click and search for **Perform Interaction Async**.
2. Supply the **Target Object** (Actor or Component implementing `IInteractableTarget`) and **Instigator Actor**.
3. Handle the execution pins:
   - **On Started**: Fires when client initiates interaction and requests server validation.
   - **On Progress**: Fires continuously during Hold or RapidTap interactions, providing `ProgressRatio (0.0 - 1.0)`.
   - **On Completed**: Fires when server commits completion.
   - **On Failed**: Fires if rejected by server (e.g. target busy, out of range, missing keycard). Inspect `FailureReasonTag` for specific feedback.

```
                  ┌─────────────────────────────────────────┐
                  │        Perform Interaction Async        │
 (Exec) ─────────►│ InExec                        OnStarted ├─────► [Play Start Sound]
 (Target) ───────►│ TargetObject                 OnProgress ├─────► [Update Circular Bar]
 (Instigator) ───►│ InstigatorActor              OnCompleted├─────► [Open Chest UI]
                  │                                OnFailed ├─────► [Show "Keycard Missing"]
                  └─────────────────────────────────────────┘
```

---

## 5. Multiplayer Authority & Anti-Cheat

`GameplayInteractionFramework` is built from the ground up for authoritative dedicated and listen servers.

### Contention Locks
By default, `bAllowConcurrentInteractions` is `false`. When Player A begins interacting with an object, the server claims an atomic lock. If Player B attempts to interact simultaneously:
- The server rejects Player B with `EInteractionValidationResult::TargetBusy` (`Interaction.CancelReason.TargetBusy`).
- Player B receives a client notification without causing state desynchronization.

### Anti-Speedhack Verification
Malicious clients modifying local time or spamming RPCs cannot bypass hold durations.
- The server tracks the start timestamp using authoritative world time.
- Upon receiving completion request, the server calculates:
  $$\Delta t = t_{\text{current}} - t_{\text{start}}$$
- If $\Delta t < (\text{HoldDuration} - \text{LatencyTolerance})$, the server rejects the interaction with `Interaction.CancelReason.TimingViolation`.

### Disconnect & Crash Recovery
If a client crashes, disconnects, or closes the game while holding a locked interaction:
- The `UInteractableComponent` automatically detects the instigator's destruction through `CurrentHoldInstigator->OnEndPlay`.
- The lock is instantly released and reverted to `Interaction.State.Available`.
- A fallback **Lease Timer** (`InteractionLeaseDuration`) ensures that even if a client freezes without disconnecting, abandoned locks expire automatically.

### 3-Phase Async Commit Transactions
For interactions involving asynchronous backend systems (e.g. saving player inventory to database, querying an external microservice):
1. Call `BeginAsyncInteraction(Context)`: Target enters `Interaction.State.PendingCommit`. Contention lock remains held; other players cannot tamper with the object.
2. Complete backend async query.
3. If successful: Call `CommitAsyncInteraction(TransactionId)`.
4. If failed or timed out: Call `RollbackAsyncInteraction(TransactionId, ReasonTag)` to safely revert state.

---

## 6. Cross-Level Persistence & Metroidvania Coordination

In large-world games, Metroidvania adventures, or streaming World Partition maps, interactable objects unload and reload as players move.

### WorldShared vs. InstigatorScoped
Assign the persistence mode in `UInteractableComponent`:
- **`WorldShared`**: Universal world changes (e.g. lowering a drawbridge, draining poison water, unlocking shortcut doors). Once completed by any player, the state remains completed for all players across all streamed cells.
- **`InstigatorScoped`**: Per-player personal progression (e.g. personal loot chests, collectible audio logs, NPC dialogue completion). Each player maintains an independent ledger entry.

### World Partition Stream-In Hydration
When a cell streams into memory:
1. `UInteractableComponent::BeginPlay()` checks if `PersistentStateTag` is set.
2. It queries `UInteractionPersistenceSubsystem` on the `GameInstance`.
3. If already marked `Completed`, the component immediately initializes to `Completed` without firing duplicate completion audio, animation timelines, or network RPCs.

### Multi-Switch Puzzles Across Levels
To create puzzles requiring multiple switches across different maps (e.g., 4 players activating 4 terminals across 4 separate levels to unlock a central vault in Level 4):
```cpp
// Check if 4 required tags were activated within a 60-second window:
TArray<FGameplayTag> RequiredSwitches = { Tag_Switch1, Tag_Switch2, Tag_Switch3, Tag_Switch4 };
bool bPuzzleSolved = PersistenceSubsystem->CheckMultiSwitchRequirements(RequiredSwitches, 60.0f);
```

---

## 7. Decoupled UI & Interaction Prompts

The framework separates UI rendering from gameplay logic via `UInteractionLocalPlayerSubsystem`:

1. Create a Widget Blueprint derived from `UInteractionPromptWidgetBase`.
2. In your HUD or Screen layout, add this widget.
3. Override Blueprint events:
   - **On Prompt Target Changed**: Receives new `FInteractionPromptData` (ActionText, Subtext, Icon). Animate prompt fade-in/fade-out here.
   - **On Progress Updated**: Receives current progress `(0.0 - 1.0)`. Update radial progress bars or fill animations here.
4. The local player subsystem automatically listens to the primary `UInteractionDetectorComponent` and updates the UI with zero polling.

---

## 8. Project Settings & Developer Configuration

Navigate to **Project Settings -> Game -> Gameplay Interaction Framework** to configure global defaults:

| Setting | Default Value | Description |
| :--- | :--- | :--- |
| `DefaultTraceChannel` | `ECC_Visibility` | Collision trace channel for raycasts and sweeps |
| `DefaultTraceStrategyClass` | `CameraLineTrace` | Trace strategy used when not overridden per component |
| `CandidateQueryInterval` | `0.0333 s` (30 Hz) | Broad-phase detection throttling to save CPU cycles |
| `DefaultMaxInteractionDistance` | `300.0 cm` | Fallback interaction distance |
| `NetworkHoldTimeTolerance` | `0.15 s` | Allowed latency jitter for server hold validation |
| `NetworkDistanceTolerance` | `50.0 cm` | Allowed distance discrepancy between client and server |

### Console Debug Commands
- `Interact.Debug 1`: Displays on-screen debug canvas showing candidate scores, primary nominated target, and interaction state.
- `Interact.DrawTraces 1`: Renders line traces and hit spheres in the viewport with color coding (Green = Hit, Red = Miss, Blue = Occluded).

---

## 9. C++ Extension & Custom Trace Strategies

### Custom Trace Strategy
To implement a custom raycast algorithm (e.g. VR hand motion controller pointing or mouse cursor screen-to-world raycasting):

1. Create a C++ class implementing `IInteractionTraceStrategy`:
```cpp
UCLASS()
class UMyVRHandTraceStrategy : public UObject, public IInteractionTraceStrategy
{
    GENERATED_BODY()
public:
    virtual bool ExecuteTrace_Implementation(
        const AActor* InstigatorActor,
        const FVector& ViewLocation,
        const FVector& ViewDirection,
        float MaxDistance,
        TArray<FHitResult>& OutHits) override
    {
        // Custom hand raycast logic here
        return OutHits.Num() > 0;
    }
};
```
2. Assign the strategy in `UInteractionDetectorComponent::CustomTraceStrategy` or project settings.

---

## 10. Animation Synchronization (AnimNotify & AnimNotifyState)

`GameplayInteractionFramework` provides tag-driven animation integration with **zero hardcoded animation assets**:
- **`UAnimNotify_InteractionEvent`**: Place on an exact animation keyframe (e.g. hand contacts lever, key turns in lock). Set `EventTag` to `Interaction.Event.Commit`, `Interaction.Event.Cancel`, or any custom gameplay tag.
- **`UAnimNotifyState_InteractionEvent`**: Place across a continuous window on an AnimMontage (e.g. picking a lock, channeling a shrine). Set `BeginEventTag` (e.g. `Interaction.Event.Start`), `EndEventTag` (e.g. `Interaction.Event.Commit`), and `InterruptedReasonTag` (e.g. `Interaction.CancelReason.MontageInterrupted`). If the character takes damage or rolls, montage interruption automatically cancels the interaction.
- **Designer Freedom**: Designers retain 100% control over how animations are played, blended, or streamed (GAS, StateTree, Motion Matching, or Blueprint Play Montage).

---

## 11. Troubleshooting & FAQ

#### Q: The interaction prompt doesn't appear when looking at an object.
- **Check Collision**: Ensure the object's mesh or collision primitive blocks `ECC_Visibility` (or your configured trace channel).
- **Check Distance**: Ensure the actor is within `InteractionDistance` (default 250 cm).
- **Check Facing Angle**: Directional scoring penalizes targets behind the player. Ensure the player's view vector faces the target.
- **Run Console Command**: Enter `Interact.DrawTraces 1` in the console to visually inspect raycast hits.

#### Q: The interaction is immediately rejected with `MissingRequiredTags`.
- Check `RequiredInstigatorTags` on the `UInteractableComponent`. If configured, the instigating Actor must possess matching GameplayTags on its `IInteractionInstigator` interface or `AbilitySystemComponent`.

#### Q: How do I change the hold duration dynamically in runtime?
- Call `SetHoldDuration(float NewDuration)` on `UInteractableComponent` on the authoritative server.

---

For further technical details, see the architecture documents in [`README.md`](README.md).

---

## Complete C++ & Blueprint API Reference (Extracted from Headers)

> Exact function signatures extracted directly from `Source/**/Public/*.h` (zero unverified names).

### `UAsyncAction_PerformInteraction` (`Source\GameplayInteractionFramework\Public\Async\AsyncAction_PerformInteraction.h`)

| Signature | Access |
| :--- | :---: |
| `static UAsyncAction_PerformInteraction* PerformInteractionAsync( UObject* WorldContextObject, UInteractionDetectorComponent* DetectorComponent, UObject* TargetObject = nullptr, float TimeoutSeconds = 10.0f)` | BP Callable |
| `UFUNCTION() void HandleProgressUpdated(float ProgressRatio, FGameplayTag ModeTag, UObject* Target)` | C++ / UObject |
| `UFUNCTION() void HandleInteractionCompleted(UObject* Target)` | C++ / UObject |
| `UFUNCTION() void HandleInteractionCanceled(FGameplayTag ReasonTag, UObject* Target)` | C++ / UObject |
| `void HandleTimeout()` | C++ / UObject |

### `UInteractableComponent` (`Source\GameplayInteractionFramework\Public\Components\InteractableComponent.h`)

| Signature | Access |
| :--- | :---: |
| `/** Gets the world transform of a smart point by index */ UFUNCTION(BlueprintPure, Category = "Interaction\|SmartPoints") FTransform GetSmartPointWorldTransform(int32 PointIndex) const` | BP Pure |
| `/** Gets the total number of smart interaction points (at least 1 is guaranteed) */ UFUNCTION(BlueprintPure, Category = "Interaction\|SmartPoints") int32 GetSmartPointCount() const` | BP Pure |
| `/** Finds the best/closest smart point index to the given world location */ UFUNCTION(BlueprintPure, Category = "Interaction\|SmartPoints") int32 FindClosestSmartPointIndex(const FVector& InteractorLocation) const` | BP Pure |
| `/** Dispatches an animation or signal event tag into this interactable */ UFUNCTION(BlueprintCallable, Category = "Interaction\|Events") void HandleInteractionEvent(FGameplayTag EventTag)` | BP Pure |
| `/** Checks eligibility and returns detailed validation result code */ UFUNCTION(BlueprintCallable, Category = "Interaction\|Validation") EInteractionValidationResult EvaluateEligibility(const FInteractionFrameworkContext& Context, FGameplayTagContainer& OutFailureTags) const` | BP Callable |
| `/** Sets interactable availability (Server authoritative) */ UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Interaction\|State") void SetIsInteractable(bool bNewInteractable)` | BP Callable |
| `/** Sets active interaction state and synchronizes via RepNotify (Server authoritative) */ UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Interaction\|State") void SetInteractionState(FGameplayTag NewStateTag, AActor* Instigator)` | BP Callable |
| `/** Records start time on server for anti-speedhack hold validation */ UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Interaction\|Networking") void RecordServerHoldStart(AActor* Instigator, double StartTimeOverride = -999999.0)` | BP Callable |
| `/** Validates whether client hold elapsed time meets server anti-speedhack requirements */ UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Interaction\|Networking") bool ValidateServerHoldTiming(AActor* Instigator, float RequiredDuration, float& OutElapsedTime) const` | BP Callable |
| `/** Clears server hold timing record for an instigator */ UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Interaction\|Networking") void ClearServerHoldStart(AActor* Instigator)` | BP Callable |
| `// --- 3-Phase Async Commit API --- /** Gets active transaction GUID if in progress */ UFUNCTION(BlueprintPure, Category = "Interaction\|Async") FGuid GetActiveTransactionId() const` | BP Callable |
| `/** Begins asynchronous interaction, entering PendingCommit state and setting lock */ UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Interaction\|Async") bool BeginAsyncInteraction(FGuid TransactionId, AActor* Instigator)` | BP Pure |
| `/** Commits asynchronous interaction on success, transitioning to Completed state */ UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Interaction\|Async") bool CommitAsyncInteraction(FGuid TransactionId, AActor* Instigator)` | BP Callable |
| `/** Rolls back asynchronous interaction on failure, resetting to Available and notifying client */ UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Interaction\|Async") bool RollbackAsyncInteraction(FGuid TransactionId, FGameplayTag ReasonTag, AActor* Instigator)` | BP Callable |
| `/** Handles or forces lease expiration (TTL anti-starvation) */ UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Interaction\|Networking") void HandleLeaseExpired()` | BP Callable |
| `/** Handler for instigator actor destruction mid-interaction (crash / disconnect / Alt+F4) */ UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Interaction\|Networking") void HandleInstigatorEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason)` | BP Callable |
| `/** RepNotify for bIsInteractable */ UFUNCTION() virtual void OnRep_IsInteractable()` | BP Callable |
| `/** RepNotify for InteractionState (Zero Multicasts) */ UFUNCTION() virtual void OnRep_InteractionState(const FInteractionReplicatedState& PreviousState)` | C++ / UObject |
| `// --- IInteractableTarget Interface Implementation --- virtual bool CanInteract_Implementation(const FInteractionFrameworkContext& Context, FGameplayTagContainer& OutFailureTags) const override` | C++ / UObject |

### `UInteractionDetectorComponent` (`Source\GameplayInteractionFramework\Public\Components\InteractionDetectorComponent.h`)

| Signature | Access |
| :--- | :---: |
| `/** Gets the current primary focused interactable target */ UFUNCTION(BlueprintPure, Category = "Interaction\|Detection") UObject* GetFocusedTarget() const` | BP Callable |
| `/** Gets the active smart point index of the current focused candidate */ UFUNCTION(BlueprintPure, Category = "Interaction\|Detection") int32 GetFocusedPointIndex() const` | BP Pure |
| `/** Gets all evaluated candidate targets from the last detection pass */ UFUNCTION(BlueprintPure, Category = "Interaction\|Detection") const TArray<FInteractionCandidate>& GetCandidates() const` | BP Pure |
| `/** Calculates composite score for a candidate target */ UFUNCTION(BlueprintPure, Category = "Interaction\|Scoring") float CalculateCandidateScore(float Distance, float MaxDistance, float DotAngle, int32 Priority) const` | BP Pure |
| `// --- Input Execution API (Works standalone or via Enhanced Input) --- /** Triggered when the interact button is pressed down */ UFUNCTION(BlueprintCallable, Category = "Interaction\|Input") void StartInteract()` | BP Pure |
| `/** Triggered when the interact button is released */ UFUNCTION(BlueprintCallable, Category = "Interaction\|Input") void StopInteract()` | BP Callable |
| `/** Triggered on discrete button tap (for RapidTap mode) */ UFUNCTION(BlueprintCallable, Category = "Interaction\|Input") void TapInteract()` | BP Callable |
| `/** Cancels the active interaction */ UFUNCTION(BlueprintCallable, Category = "Interaction\|Input") void CancelInteract(FGameplayTag ReasonTag)` | BP Callable |
| `/** Handles incoming animation notify or external signal event tag */ UFUNCTION(BlueprintCallable, Category = "Interaction\|Input") void HandleInteractionEvent(FGameplayTag EventTag)` | BP Callable |
| `/** Gets current normalized progress (0.0 - 1.0) for active continuous interactions */ UFUNCTION(BlueprintPure, Category = "Interaction\|Input") float GetCurrentProgressRatio() const` | BP Callable |
| `/** Checks whether an interaction is actively in progress */ UFUNCTION(BlueprintPure, Category = "Interaction\|Input") bool IsInteracting() const` | BP Pure |
| `/** Gets total detection passes performed (for profiling, debugging, and benchmarks) */ UFUNCTION(BlueprintPure, Category = "Interaction\|Profiling") int32 GetDetectionPassCount() const` | BP Pure |
| `/** Resets detection pass counter */ UFUNCTION(BlueprintCallable, Category = "Interaction\|Profiling") void ResetDetectionPassCount()` | BP Pure |
| `/** Gets active transaction GUID if in progress */ UFUNCTION(BlueprintPure, Category = "Interaction\|Input") FGuid GetCurrentTransactionId() const` | BP Callable |
| `// --- Authoritative Networking RPCs --- /** Requests server to initiate interaction with the given target */ UFUNCTION(Server, Reliable, WithValidation) void Server_StartInteract(UObject* TargetObject, int32 PointIndex, FGuid TransactionId)` | BP Pure |
| `/** Requests server to commit hold interaction completion */ UFUNCTION(Server, Reliable, WithValidation) void Server_CompleteHoldInteract(UObject* TargetObject, int32 PointIndex, FGuid TransactionId)` | Server RPC (C++ / BP) |
| `/** Notifies server that interaction was canceled by client */ UFUNCTION(Server, Reliable, WithValidation) void Server_CancelInteract(UObject* TargetObject, FGameplayTag ReasonTag, FGuid TransactionId)` | Server RPC (C++ / BP) |
| `/** Client RPC: Server rejected interaction attempt with specific gameplay failure reason */ UFUNCTION(Client, Reliable) void Client_RejectInteraction(UObject* TargetObject, FGameplayTag ReasonTag)` | Server RPC (C++ / BP) |
| `/** Helper to retrieve the owning local player subsystem for decoupled UI dispatch */ UFUNCTION(BlueprintPure, Category = "Interaction\|UI") class UInteractionLocalPlayerSubsystem* GetLocalPlayerSubsystem() const` | Client RPC (C++ / BP) |
| `protected: virtual void BeginPlay() override` | BP Pure |

### `UInteractionFunctionLibrary` (`Source\GameplayInteractionFramework\Public\FunctionLibraries\InteractionFunctionLibrary.h`)

| Signature | Access |
| :--- | :---: |
| `/** Evaluates whether a given actor satisfies required and blocked tag criteria */ UFUNCTION(BlueprintPure, Category = "Interaction\|Tags") static bool EvaluateActorTags(const AActor* Actor, const FGameplayTagQuery& RequiredTags, const FGameplayTagContainer& BlockedTags)` | BP Pure |
| `/** Finds the index of the closest point in an array to a query location */ UFUNCTION(BlueprintPure, Category = "Interaction\|Math") static int32 FindClosestPointIndex(const TArray<FVector>& Points, const FVector& QueryLocation)` | BP Pure |
| `/** Formats a validation failure result into a user-facing or debug localized text */ UFUNCTION(BlueprintPure, Category = "Interaction\|Validation") static FText GetValidationResultDescription(EInteractionValidationResult Result)` | BP Pure |
| `}` | BP Pure |

### `UInteractableTarget` (`Source\GameplayInteractionFramework\Public\Interfaces\InteractableTarget.h`)

| Signature | Access |
| :--- | :---: |
| `/** Returns UI display information for this target or specific smart point */ UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction\|Target") FInteractionPromptData GetPromptData(int32 PointIndex) const` | BP Native Event |
| `/** Returns array of smart interaction sockets/offsets */ UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction\|Target") TArray<FSmartInteractionPoint> GetSmartPoints() const` | BP Native Event |
| `/** Called when interaction begins (e.g., button down) */ UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction\|Target") void OnInteractionStarted(const FInteractionFrameworkContext& Context)` | BP Native Event |
| `/** Called on tick updates during continuous interactions (e.g., Hold progress ratio 0.0 - 1.0) */ UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction\|Target") void OnInteractionProgress(const FInteractionFrameworkContext& Context, float ProgressRatio)` | BP Native Event |
| `/** Called when interaction condition is successfully satisfied */ UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction\|Target") void OnInteractionCompleted(const FInteractionFrameworkContext& Context)` | BP Native Event |
| `/** Called when interaction is canceled, released early, or interrupted */ UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction\|Target") void OnInteractionCanceled(const FInteractionFrameworkContext& Context, FGameplayTag ReasonTag)` | BP Native Event |
| `/** Called when detector begins focusing this target (for custom outlines, highlights) */ UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction\|Target") void OnFocusGained(const FInteractionFrameworkContext& Context)` | BP Native Event |
| `/** Called when detector stops focusing this target */ UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction\|Target") void OnFocusLost(const FInteractionFrameworkContext& Context)` | BP Native Event |
| `}` | BP Native Event |

### `UInteractionInstigator` (`Source\GameplayInteractionFramework\Public\Interfaces\InteractionInstigator.h`)

| Signature | Access |
| :--- | :---: |
| `/** Returns current gameplay tags carried by this instigator (for tag requirement queries) */ UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction\|Instigator") FGameplayTagContainer GetInstigatorTags() const` | BP Native Event |
| `/** Checks whether this instigator is currently permitted to interact (not dead, stunned, climbing, etc.) */ UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction\|Instigator") bool CanInitiateInteractions() const` | BP Native Event |
| `}` | BP Native Event |

### `UInteractionTraceStrategy` (`Source\GameplayInteractionFramework\Public\Interfaces\InteractionTraceStrategy.h`)

| Signature | Access |
| :--- | :---: |
| `}` | BP Native Event |

### `UInteractionValidatorPolicy` (`Source\GameplayInteractionFramework\Public\Interfaces\InteractionValidatorPolicy.h`)

| Signature | Access |
| :--- | :---: |
| `/** Returns the failure reason tag if validation fails */ UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction\|Policy") FGameplayTag GetPolicyFailureTag() const` | BP Native Event |
| `}` | BP Native Event |

### `UInteractionLocalPlayerSubsystem` (`Source\GameplayInteractionFramework\Public\Subsystems\InteractionLocalPlayerSubsystem.h`)

| Signature | Access |
| :--- | :---: |
| `UFUNCTION(BlueprintCallable, Category = "Interaction\|UI") void NotifyInteractionProgress(float ProgressRatio, FGameplayTag ModeTag, UObject* Target)` | BP Callable |
| `UFUNCTION(BlueprintCallable, Category = "Interaction\|UI") void NotifyInteractionCanceled(FGameplayTag ReasonTag, UObject* Target)` | BP Callable |
| `UFUNCTION(BlueprintCallable, Category = "Interaction\|UI") void NotifyInteractionCompleted(UObject* Target)` | BP Callable |
| `// --- State Accessors for UI Initialization --- UFUNCTION(BlueprintPure, Category = "Interaction\|UI") UObject* GetCurrentFocusedTarget() const` | BP Callable |
| `UFUNCTION(BlueprintPure, Category = "Interaction\|UI") FInteractionPromptData GetCurrentPromptData() const` | BP Pure |
| `UFUNCTION(BlueprintPure, Category = "Interaction\|UI") float GetCurrentProgressRatio() const` | BP Pure |
| `private: UPROPERTY(Transient) TWeakObjectPtr<UObject> CurrentFocusedTarget = nullptr` | BP Pure |

### `UInteractionPersistenceSubsystem` (`Source\GameplayInteractionFramework\Public\Subsystems\InteractionPersistenceSubsystem.h`)

| Signature | Access |
| :--- | :---: |
| `EInteractionPersistenceScope Scope = EInteractionPersistenceScope::WorldShared)` | BP Callable |
| `EInteractionPersistenceScope Scope = EInteractionPersistenceScope::WorldShared) const` | BP Pure |
| `EInteractionPersistenceScope Scope = EInteractionPersistenceScope::WorldShared) const` | BP Pure |
| `/** Resets all persistent ledgers (for new game / reset test runs) */ UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Interaction\|Persistence") void ResetLedger()` | BP Pure |
| `/** Gets total count of WorldShared records */ UFUNCTION(BlueprintPure, Category = "Interaction\|Persistence") int32 GetWorldRecordCount() const` | BP Callable |
| `/** Gets total count of records for a specific player */ UFUNCTION(BlueprintPure, Category = "Interaction\|Persistence") int32 GetPlayerRecordCount(const FString& PlayerId) const` | BP Pure |
| `private: /** Global shared world ledger (doors, water levels, bridges, global switches) */ UPROPERTY(Transient) TMap<FGameplayTag, FInteractionPersistentRecord> WorldLedger` | BP Pure |

### `UInteractionWorldSubsystem` (`Source\GameplayInteractionFramework\Public\Subsystems\InteractionWorldSubsystem.h`)

| Signature | Access |
| :--- | :---: |
| `/** Unregisters an interactable component from the world spatial registry */ UFUNCTION(BlueprintCallable, Category = "Interaction\|Subsystem") void UnregisterInteractable(UInteractableComponent* Component)` | BP Callable |
| `/** Fast broad-phase radius query returning all valid interactables within Radius of Location */ UFUNCTION(BlueprintCallable, Category = "Interaction\|Subsystem") int32 GetInteractablesInRadius(const FVector& Location, float Radius, TArray<UInteractableComponent*>& OutInteractables) const` | BP Callable |
| `/** Gets all currently registered interactables */ const TArray<TWeakObjectPtr<UInteractableComponent>>& GetAllInteractables() const` | BP Callable |
| `private: /** Internal list of registered interactables */ UPROPERTY(Transient) TArray<TWeakObjectPtr<UInteractableComponent>> RegisteredInteractables` | BP Pure |

### `UInteractionPromptWidgetBase` (`Source\GameplayInteractionFramework\Public\UI\InteractionPromptWidgetBase.h`)

| Signature | Access |
| :--- | :---: |
| `/** Gets the current interaction prompt data */ UFUNCTION(BlueprintPure, Category = "Interaction\|UI") FInteractionPromptData GetPromptData() const` | BP Pure |
| `/** Gets the current interaction progress ratio (0.0 - 1.0) */ UFUNCTION(BlueprintPure, Category = "Interaction\|UI") float GetProgressRatio() const` | BP Pure |
| `/** Whether a target is currently focused */ UFUNCTION(BlueprintPure, Category = "Interaction\|UI") bool HasFocusedTarget() const` | BP Pure |
| `protected: // --- Blueprint Implementable Events for UI Customization --- /** Called when a new interactable target gains focus */ UFUNCTION(BlueprintImplementableEvent, Category = "Interaction\|UI", meta = (DisplayName = "On Focused Target Changed")) void BP_OnFocusedTargetChanged(UObject* NewTarget, const FInteractionPromptData& PromptData)` | BP Pure |
| `void BP_OnFocusedTargetChanged(UObject* NewTarget, const FInteractionPromptData& PromptData)` | BP Implementable Event |
| `void BP_OnInteractionProgress(float ProgressRatio, FGameplayTag ModeTag, UObject* Target)` | BP Implementable Event |
| `void BP_OnInteractionCanceled(FGameplayTag ReasonTag, UObject* Target)` | BP Implementable Event |
| `void BP_OnInteractionCompleted(UObject* Target)` | BP Implementable Event |
| `UFUNCTION() virtual void HandleInteractionProgress(float ProgressRatio, FGameplayTag ModeTag, UObject* Target)` | C++ / UObject |
| `UFUNCTION() virtual void HandleInteractionCanceled(FGameplayTag ReasonTag, UObject* Target)` | C++ / UObject |
| `UFUNCTION() virtual void HandleInteractionCompleted(UObject* Target)` | C++ / UObject |
| `private: UPROPERTY(Transient) TWeakObjectPtr<UObject> CachedFocusedTarget = nullptr` | C++ / UObject |
