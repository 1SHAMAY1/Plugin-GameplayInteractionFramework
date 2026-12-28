# Gameplay Interaction Framework — Architecture

**Target Engine:** Unreal Engine 5.8+  
**Tests:** 40 `IMPLEMENT_SIMPLE_AUTOMATION_TEST` headless tests (`GameplayInteractionFrameworkTests`)

## Core Components
- **Detector & Interactable Components**: Decoupled server-authoritative interaction discovery and execution.
- **Contention Locks & TTL Leases**: Atomic lock acquisition with automatic lease expiration to prevent stuck interactables.
- **3-Phase Async Commit**: Validates latency-compensated holds before committing state changes.
- **Subsystems**: `UInteractionWorldSubsystem`, `UInteractionLocalPlayerSubsystem`, and `UInteractionPersistenceSubsystem` (cross-level state persistence).
- **Replication**: Pure `RepNotify` state synchronization with zero multicast RPC flooding.
