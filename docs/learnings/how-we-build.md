# How we build

The product code setup and what was tested for it, guards for AI-assisted work, code review options, pinning what goes into the image, and upstream projects' AI policies. Tags: [C] primary source read, [T] tested in the dev box, [S] secondary source, [M] memory.

## What we know

### Product code setup [T, dev box `hearth-f45`, 2026-11-24]
Claude's proposal, agreed by the lead on 2026-11-24 with its packages. Tested with a throwaway project (a QML module with one control, an executable, one C++ test and one QML test; CMake 4.3.0, Qt 6.11.2).

| Choice | Picked | Turned down | Hard to undo? |
|---|---|---|---|
| Repo layout | One repo, one folder per part under `src/`, tests in `tests/` | One repo per part: more upkeep for one developer | Somewhat |
| Build system | CMake with Ninja | Meson: Qt's QML module tools are CMake functions [M] | Yes |
| Language | QML for screens, C++20 for the rest | Rust or Python for services: a second toolchain | Yes |
| Tests | Qt Test (C++) and Qt Quick Test (QML), run by `ctest` with no screen; headless labwc checks as a slower third set | Catch2 or GoogleTest: another dependency, and neither tests QML | No |
| Checkers | qmllint, qmlformat, clang-tidy, clang-format, gitleaks | clazy (Qt-specific C++ checks, in Fedora 45): can be added later | No |
| Where checks run | One script, `tools/dev/check`, by hand now, GitHub Actions once CI exists | Hosted reviewers | No |

| Check | Good code | Broken on purpose |
|---|---|---|
| Build | Passes | — |
| C++ test | Passes | Fails, as it should |
| QML test, no screen | Passes | Fails, as it should |
| qmllint | Clean | Caught, but Qt's `all_qmllint` target exits 0 on warnings; `qmllint -W 0` exits with an error |
| clang-tidy, warnings as errors | Clean | Catches a null pointer |
| clang-format | Needs a chosen style | — |
| qmlformat | Wants to reformat a hand-written test | — |
| gitleaks | Clean | — |

Packages added: `kf6-ki18n-devel` (translations), `libxkbcommon-devel` (key names), `qrencode-devel` (QR codes on failure screens), `hunspell-devel` and `hunspell-en-US` (word suggestions).

### Guards for AI-assisted work
- Rules files are advice; hooks, CI checks and branch protection enforce [S] ([Axon Build](https://axonbuild.com/blog/guardrails-for-ai-coding-agents/)). Hearth's guards: [dev environment](../dev-environment.md).
- AI tools invent package names and attackers register them ("slopsquatting"); every new dependency needs approval, and versions are pinned [S] ([CSA note](https://labs.cloudsecurityalliance.org/research/csa-research-note-slopsquatting-ai-supply-chain-20260419/)).
- AI-era commits show more duplication and less reuse (GitClear, via press) [S] ([LeadDev](https://leaddev.com/ai/code-maintainability-plummets-in-the-ai-coding-era)).
- GitHub refuses branch protection and rulesets on a private repo on a free account: "Upgrade to GitHub Pro or make this repository public to enable this feature" [T, `gh api`, 2026-11-19].
- Playwright installs Chromium by default, which conflicts with the no-Chromium rule; its Firefox mode can't test the QML UI [M].

### Hosted code reviewers
- What they are: a company's service that reads your code. When a pull request opens, GitHub sends the changes to their servers and their tool leaves comments. Examples: GitHub Copilot review, CodeRabbit, SonarQube Cloud, Qodo, GitGuardian.
- The local version runs the same kind of checker on your own machine or in your own Actions run, so the code goes nowhere new: Semgrep CLI, gitleaks.
- Claude's view (not decided): Hearth's code will be public GPL code anyway; the AI that writes it already sees all of it; "local only" is a promise about the TV user's data, not about how the software is built. What still matters: a password committed by mistake reaches them too; the service needs repo permissions, so prefer read-and-comment only; check whether they keep the code or train on it.
- A vendor's suggested gate for new code: no new issues, 80% coverage, 3% or less duplication [S] ([SonarSource](https://www.sonarsource.com/ko/blog/how-to-optimize-sonarqube-for-reviewing-ai-generated-code/)).

### Pinning what goes into the image
- mkosi's `Snapshot=` builds from a fixed snapshot, and `latest-snapshot` prints the newest ID [C] ([mkosi](https://github.com/systemd/mkosi/blob/main/mkosi/resources/man/mkosi.1.md)). But mkosi 26, Fedora 45's, allows it on Fedora only for rawhide: for a release it stops with "Snapshot= is only supported for rawhide" [C, its `mkosi/distribution/fedora.py`]. Fedora's snapshots are release-day composes (Fedora 45's newest is 20261028.1 [T]), with no updates. `ToolsTreeSnapshot=` arrived in mkosi 27. So the image builds from Fedora 45 and its updates as they are that day, and each build saves a list of every package it installed (`ManifestFormat=json`).
- Flatpak apps can be pinned to a commit (`flatpak update --commit=…`) and held back (`flatpak mask`) [M].

### Upstream projects' AI policies [C, checked 2026-11-22]
| Project | Policy | What it says |
|---|---|---|
| KDE-wide | Wiki guidelines (not under "Policies") | Disclose the AI tools used in the merge request; no "Co-authored-by:" or "Assisted-by:" for them in commits ([guidelines](https://community.kde.org/Guidelines_and_HOWTOs/Maintainers_and_Contributions)). Bug reports in the reporter's own words ([issue reporting](https://community.kde.org/Get_Involved/Issue_Reporting#Don't_paste_LLM_output)) |
| KDE Connect | Yes, since 3 Aug 2026 | Refuses merge requests "fully or predominantly AI-engineered"; AI may only carry out a design a human planned, and the contributor must understand, debug and discuss it without AI; AI-written descriptions or review replies get the request closed; its AGENTS.md asks for an "Assisted-by:" line, clashing with KDE-wide ([AGENTS.md](https://invent.kde.org/network/kdeconnect-kde/-/blob/master/AGENTS.md)) |
| Plasma Bigscreen | None found | No CONTRIBUTING or AGENTS file ([repo](https://invent.kde.org/plasma/plasma-bigscreen)) |
| Qt Project | None adopted | "Do not commit anything you do not understand." ([Commit Policy](https://wiki.qt.io/Commit_Policy)); a proposal drafted July 2026 (Gerrit change 742364) not adopted ([post](https://lists.qt-project.org/pipermail/development/2026-July/047337.html)) |
| labwc | Yes | Refuses AI-generated contributions, issues included ([compositor and shell](compositor-and-shell.md)) |

A stricter KDE-wide proposal (September 2026) stalled [S] ([The Register](https://www.theregister.com/software/2026/09/24/talk-of-ai-in-kde-sets-the-community-ablaze/5298854)).

## What we chose
- The upstream etiquette rule: [design doc, Licence, borrowing, upstreams](../design.md#licence-borrowing-upstreams). It covers contributions to someone else's code; submitting Hearth's own work for a service, such as Mozilla signing the extension, isn't one (the lead, 2026-11-22: "we can submit our stuff for signing. the rule is for contributions to someone else's code").
- Repo and code checks, hosted reviewers parked, branch protection after them: [design doc, Repo and code checks](../design.md#repo-and-code-checks).
- Docs plan (Claude's proposal): user docs and contributor docs kept apart, organised with Diátaxis (tutorials, how-to guides, reference, explanation).

## Still to test
How the checks behave on GitHub Actions; whether the headless labwc checks run inside `ctest` unchanged. Which hosted reviewers, if any: [questions and tasks](../questions-and-tasks.md).
