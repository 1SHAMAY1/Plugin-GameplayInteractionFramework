# Gameplay Interaction Framework `v1.0.0` (Unreal Engine 5.8+)

Authoritative **Unreal Engine 5.8+** C++ interaction framework with atomic contention locks, leased lock TTL expiration, latency-compensated hold anti-cheat verification, 3-phase async commit transactions, and `RepNotify` replication (zero multicast RPCs).

## Key Features
- **Atomic Contention Locks:** Server-authoritative lock acquisition with TTL lease expiration.
- **Latency-Compensated Hold Verification:** Anti-cheat hold timing validation and 3-phase async commit transactions.
- **Zero Multicast RPCs:** State synchronized via `RepNotify` replication.
- **Persistence & Animation:** Cross-level persistence (`UInteractionPersistenceSubsystem`) and tag-driven animation notifies.

## Verification (UE 5.8.4 Headless)
- **Automation Tests:** `40/40` passing (`0` failures; `25` tests log benign headless `LogSpawn: World has no context` teardown warnings).
- **Test Module:** `GameplayInteractionFrameworkTests`

## Installation
1. Download `GameplayInteractionFramework-UE5.8-v1.0.0.zip` and extract into your project's `Plugins/` folder.
2. Enable **GameplayInteractionFramework** under **Edit → Plugins → Gameplay** and restart the editor.

## Included
- Clean `Source/` for `GameplayInteractionFramework` and `GameplayInteractionFrameworkTests`
- Pre-compiled Win64 Editor binaries (`Binaries/Win64/*.dll` + `UnrealEditor.modules`, zero `.pdb`)
- Black-and-white vector icon (`Resources/Icon128.png`)

**License:** [MIT](LICENSE) · Part of the [Unreal Essential Suite](https://github.com/1SHAMAY1/Unreal-Essential-Suite)
