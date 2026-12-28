# Gameplay Interaction Framework

> Authoritative **Unreal Engine 5.8+** C++ interaction framework with atomic contention locks, leased lock TTL expiration, latency-compensated hold anti-cheat verification, 3-phase async commit transactions, and `RepNotify` replication (zero multicast RPCs).

[![UE 5.8+](https://img.shields.io/badge/Unreal%20Engine-5.8%2B-black.svg?logo=unrealengine)](https://www.unrealengine.com)
[![Tests](https://img.shields.io/badge/Tests-40%20Automated-brightgreen.svg)](docs/USER_GUIDE.md)
[![License: MIT](https://img.shields.io/badge/License-MIT-gold.svg)](LICENSE)

![GameplayInteractionFramework Banner](Resources/social-preview.png)

## Highlights
- **Authoritative & Zero Multicast RPCs**: Atomic contention locks, TTL lease expiration, and `RepNotify` state sync.
- **Hold Verification**: Latency-compensated hold anti-cheat validation and 3-phase async commit transactions.
- **Persistence & Animation**: Cross-level persistence (`UInteractionPersistenceSubsystem`) and tag-driven animation notifies.
- **Pre-Compiled Win64**: Drop-in `.dll` + `.modules` included with 40 headless automation tests.

## How It Works

```mermaid
flowchart LR
    Det["UInteractionDetectorComponent"] --> Score["Candidate Discovery & Scoring"]
    Score --> Lock["Server Atomic Lock + TTL Lease"]
    Lock --> Hold["Latency-Compensated Hold Check"]
    Hold --> Commit["3-Phase Async Commit / Rollback"]
    Commit --> Rep["RepNotify State Sync (Zero Multicast RPCs)"]
```

## Quick Install
1. Clone or extract into `Plugins/GameplayInteractionFramework/`.
2. Enable **GameplayInteractionFramework** under **Edit > Plugins > Gameplay**.

## Documentation
| Guide | Description |
| :--- | :--- |
| [docs/USER_GUIDE.md](docs/USER_GUIDE.md) | Full setup, detector/interactable usage, persistence, and testing |
| [docs/API_REFERENCE.md](docs/API_REFERENCE.md) | Full C++ & Blueprint API reference (signatures, access & purpose) |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Lock protocol, replication model, and subsystems |
| [CHANGELOG.md](CHANGELOG.md) | Version history |
| [CONTRIBUTING.md](CONTRIBUTING.md) | How to contribute, code style, and PR checklist |
| [SECURITY.md](SECURITY.md) | Private vulnerability reporting |

---
Part of the [**Unreal Essential Suite**](https://github.com/1SHAMAY1/Unreal-Essential-Suite) · [MIT License](LICENSE) · [Shankharaj Datta](https://www.linkedin.com/in/shankharaj-datta-45921a28a/)
