# SmartPark TRACE — DSA Final Project

**Riphah International University, Islamabad** | **BS Artificial Intelligence · AI-3-1**  
**Course:** Data Structures and Algorithms | **Instructor:** Sir Mueed Ahmad

| Team member | SAP ID |
| --- | --- |
| Muhammad Salman | 72373 |
| Shaheryar Khan | 72775 |
| Shan Shahid | 72387 |

SmartPark TRACE contains two independent parking management implementations: a standalone C++ application and a Flask website backed by a C++ engine. Their runtime data is separate.

## Project structure

| Directory | Purpose |
| --- | --- |
| [Standalone_CPP](Standalone_CPP/) | Latest submitted standalone C++ source |
| [FullStack_Web](FullStack_Web/) | Web frontend, Flask server, C++ backend and setup scripts |
| [Documentation](Documentation/) | Approved proposal, report, presentation and AI disclosure |
| [Testing](Testing/) | C++ bridge regression and browser smoke tests |
| [Previews](Previews/) | Desktop and mobile screenshots supplied with the project |

## Detailed folder layout

```text
smartpark-trace/
├── Standalone_CPP/       # Independent C++ application and data
├── FullStack_Web/
│   ├── backend/          # Native C++ DSA engine
│   │   ├── trees/
│   │   ├── linear/
│   │   ├── algorithms/
│   │   ├── parking/
│   │   ├── billing/
│   │   ├── analytics/
│   │   ├── ccp/
│   │   └── bridge/
│   ├── frontend/        # HTML, CSS, JavaScript
│   ├── server/          # Flask, authentication and history
│   ├── data/            # Separate runtime storage
│   └── vendor/          # Third-party license
├── Documentation/
│   ├── proposal/
│   ├── report/
│   ├── presentation/
│   └── disclosure/
├── Testing/
└── Previews/
```

See the [C++ module guide](FullStack_Web/backend/README.md) and the [submission document index](Documentation/README.md). Root launchers and Flask/frontend paths remain unchanged.

## Quick start

**Windows:** Install Python 3 and a C++17 compiler (MinGW-w64 or Visual Studio C++ Build Tools).
- Standalone: run `run_cpp.bat`.
- Website: run `setup_website.bat`, then `run_website.bat`. Open http://127.0.0.1:5000.

**Linux/macOS:** From the repository root:
```bash
g++ -std=c++17 -O2 Standalone_CPP/SmartPark.cpp -o /tmp/smartpark_cpp
(cd Standalone_CPP && /tmp/smartpark_cpp)
```

For web setup, see [FullStack_Web/README.md](FullStack_Web/README.md).

## Academic concepts

The web engine demonstrates linked lists, queues, stacks, search and sorting, BST/AVL trees, graph traversal, allocation rules and billing. The latest standalone submission is a separate implementation using raw arrays and pointers rather than STL containers.

## Deployment

The existing web source paths are preserved. The web app needs a compiled native C++ bridge and writable runtime storage. A local Flask run is not equivalent to a verified serverless deployment. No production hosting configuration or deployment URL is asserted here without verification.

## Repository hygiene

The 16 December 2026 submission is the source of this version. Generated executables, object files, virtual environments, caches, runtime databases, local admin state, session secrets and redundant archive wrappers are excluded from the source tree. No runtime records are bundled.

[DSA labs and assignments](https://github.com/ShanShahidAI/Shan_72387_Data-Structures)
