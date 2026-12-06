# Hearth

An open-source TV interface ("10-foot UI") for cheap Linux home-theatre PCs. A smart-TV replacement that runs like an appliance: easy to install and keep running, driven by a remote or a phone, local only, secure.

> **Docs refactor first.** No other work continues until the [docs refactor](docs/docs-refactor-plan.md) is done. The lead reviews each step before it starts.

Status: design phase. Each piece of product code starts once nothing in the [roadmap](docs/roadmap.md) grid blocks it and the lead asks. The first spike, a working shell on labwc, has answered its software questions ([compositor and shell](docs/learnings/compositor-and-shell.md)). What's built: [status](docs/status.md); what's still open: [questions and tasks](docs/questions-and-tasks.md).

| Read | For |
|---|---|
| [docs/design.md](docs/design.md) | The plan: goals, what's agreed, what's still open |
| [docs/roadmap.md](docs/roadmap.md) | The proposed road to 1.0.0: milestones and the work in each |
| [docs/decisions/](docs/decisions/) | Decisions in force, one file each, with why and what was turned down |
| [docs/questions-and-tasks.md](docs/questions-and-tasks.md) | Open questions, research prompts, tasks |
| [docs/learnings/](docs/learnings/) | What we've learned, one doc per topic |
| [docs/tested-with-hearth.md](docs/tested-with-hearth.md) | How apps get tested and rated for Hearth |
| [docs/dev-environment.md](docs/dev-environment.md) | The development box and the repo's guards |
| [src/](src/), [tests/](tests/) | The code, and its tests (`tools/dev/check` builds and runs everything) |
| [AGENTS.md](AGENTS.md) | Working rules for AI-assisted work |

## Licence

Hearth's code is licensed under the GNU General Public License, version 3 or (at your option) any later version: `GPL-3.0-or-later` ([LICENSE](LICENSE)). Files borrowed from other projects keep their own licence and say where they came from. The artwork in [wallpapers/](wallpapers/) is original work by The Hearth dev team, licensed for non-commercial use only under [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/) ([details](wallpapers/LICENSE)).
