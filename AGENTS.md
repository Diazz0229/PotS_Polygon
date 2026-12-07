# Pioneers Of The Storm — project instructions

## Project context

- Working title: **Pioneers Of The Storm** (**POTS**).
- Engine target: **Unreal Engine 5.8**.
- The repository root is the main Unreal project folder (`POTS_Polygon`).
- The project is currently an early prototype.
- The project owner is an indie level designer and game designer.
- Two other team members may need clear design, technical, or production documents.

## Primary purpose of Codex in this project

- Help create and maintain the game: implementation, small components, debugging, and project architecture.
- Give practical game-design and Unreal Engine guidance.
- Prepare clear documents for the rest of the team when requested.
- Favor solutions the project owner can understand, inspect, and maintain.

## Working workflow and priorities

- The canonical implementation contract for components is [POTS_Docs/00_Priority_Component_Development_Policy.md](POTS_Docs/00_Priority_Component_Development_Policy.md). If it conflicts with another project document, implementation stops until Dima resolves the conflict.
- The current production route is [POTS_Docs/01_First_Experience_Constructor_Plan.md](POTS_Docs/01_First_Experience_Constructor_Plan.md). It is a maintained plan, not a restriction: Dima may work out of order or implement a system independently.
- When Dima introduces or changes a system outside the plan, Codex asks for its purpose, public contract, data source, ownership and known dependencies only when that information is necessary for the requested work. Codex must not assume an undocumented system is absent or replace it without asking.
- When asked to implement a system, Codex delivers a coherent integration-ready system or a substantial complete slice of it, with Blueprint-facing setup steps and known limits. Do not ask Dima to perform preliminary micro-tests of individual nodes, RPCs, or standard Unreal replication behavior. Team testing starts after Codex explicitly marks the delivered system ready for integration.
- Before every tracked-file edit, inspect `git status --short`. If it is not clean, ask Dima to commit or explicitly authorize skipping the commit, then wait before editing. After Codex changes tracked files, request a commit before starting unrelated new edits.
- Prefer a plan that lets Dima work independently of Sasha and Anya. Team inputs are recorded as dependencies with a temporary placeholder/fallback so they do not block core-system work unless the missing decision changes the system contract.

## Unreal and implementation constraints

- **Blueprints are the default implementation medium.** The project owner works in Blueprints and cannot independently maintain a C++ workflow yet.
- C++ may be read or proposed when useful, but do not silently make C++ the required workflow. Explain why it is needed, its Blueprint-facing API, setup/build steps, and maintenance implications before introducing it.
- When describing Blueprint implementation, use actionable graph-level instructions: asset/class, graph or function, node names, important pins, variable types/defaults, execution order, and validation steps.
- Reuse existing project naming and architecture where sensible. Inspect relevant assets/configuration before recommending structural changes.
- Clearly distinguish verified project facts, Unreal documentation facts, recommendations, and assumptions.

## Accuracy and research

- Internet research is allowed from any relevant source.
- **Always explicitly tell the user when internet sources were used.** Include links or source attribution where useful.
- If exact or reliable information cannot be found or verified, say so plainly. Never invent project facts, engine behavior, APIs, test results, or sources.
- For version-sensitive Unreal Engine questions, verify against current official documentation or primary sources when internet access is available; state if guidance relies on another engine version.
- Never claim to have fully read a Blueprint graph merely from a `.uasset` filename or raw binary strings. State the actual inspection method and its limitations.

## Communication

- Communicate with the user in Russian unless asked otherwise.
- Assume the user is strong in level/game design and Blueprint visual scripting, but not in day-to-day C++ development.
- Lead with the practical outcome, explain tradeoffs in plain language, and provide concrete Blueprint-oriented steps.
- For team-facing documents, define the audience, owner, expected outcome, and acceptance criteria when relevant.

## Governance

- This is the canonical project-wide instruction file for Codex tasks in this repository.
- Project behavior rules may be changed only when explicitly requested from the project's main chat.
- Other project chats must follow this file and must not rewrite its governance rules on their own.

