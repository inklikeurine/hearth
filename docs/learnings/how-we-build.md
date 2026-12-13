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
| Where checks run | One script, `tools/dev/check`, before each push and in GitHub Actions after it ([design doc](../design.md#repo-and-code-checks)) | Hosted reviewers (the lead, 2026-12-12) | No |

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
- GitHub refuses branch protection and rulesets on a private repo on a free account: "Upgrade to GitHub Pro or make this repository public to enable this feature" [T, `gh api`, 2026-11-19]. The repo is public now, and has a ruleset ([dev environment](../dev-environment.md#on-github)).
- Playwright installs Chromium by default, which conflicts with the no-Chromium rule; its Firefox mode can't test the QML UI [M].

### Code review [checked 2026-12-12]
A hosted code reviewer is a company's service that reads your code: when a pull request opens, GitHub sends the changes to their servers and their tool leaves comments. The local kind runs the same sort of checker on your own machine or in your own Actions run, so the code goes nowhere new.

| Service | Free for Hearth? | QML, C++, shell | GitHub access | Keeps or trains on code | Runs on |
|---|---|---|---|---|---|
| Copilot code review | No: the Free plan "does not include Copilot code review"; Pro is $10 a month [C] ([docs](https://docs.github.com/en/copilot/concepts/agents/code-review), [plans](https://github.com/features/copilot/plans)) | Not checked | — | Not checked | Pull requests, or on request in an editor [C] |
| CodeRabbit | Yes for public repos: 1–10 reviews an hour by star count; under 10 stars, reviews may need starting by hand [C] ([plans](https://docs.coderabbit.ai/management/plans)) | "All programming languages", C++ named; QML and shell not mentioned [C] ([FAQ](https://www.coderabbit.ai/FAQ)) | Write to code, pull requests, issues, checks and workflow files [C] ([GitHub page](https://docs.coderabbit.ai/platforms/github-com)) | Trains on open-source projects: "We use OSS to train our systems" [C] ([privacy policy](https://www.coderabbit.ai/privacy-policy)) | Pull requests only [C] |
| Qodo | No permanent free plan; open-source projects can apply, limits not published [C] ([pricing](https://www.qodo.ai/pricing/)) | NOT FOUND | NOT FOUND | "Does not train models on your code" [C] | Pull requests |
| Claude Code in GitHub Actions | Runs on the lead's Claude plan through a `claude setup-token` token, within the plan's limits [C] ([docs](https://code.claude.com/docs/en/github-actions)). Anthropic's hosted Code Review is Team and Enterprise only [C] ([docs](https://code.claude.com/docs/en/code-review)) | — | Read only for the review example, plus a repo secret [C] | The plan's terms [M] | Pull requests, in the documented example [C] |
| SonarQube Cloud | Free for public, OSI-licensed repos [C] ([pricing](https://www.sonarsource.com/plans-and-pricing/)) | C, C++ and shell; no QML [C] ([languages](https://docs.sonarsource.com/sonarqube-cloud/advanced-setup/languages/overview/)) | Not checked | Not checked | Pull requests [C] |
| GitHub CodeQL | On by default for public repos, nothing to buy [C] ([GitHub](https://docs.github.com/en/get-started/learning-about-github/about-github-advanced-security)) | C/C++ with no build, Actions workflows, Python; no QML or shell [C] ([docs](https://docs.github.com/en/code-security/code-scanning/introduction-to-code-scanning/about-code-scanning-with-codeql)) | GitHub's own | GitHub's own | GitHub's ready-made setup: every push to the default branch, pull requests and weekly, triggers fixed; a workflow of our own chooses its triggers [C] ([setup types](https://docs.github.com/en/code-security/concepts/code-scanning/setup-types)) |
| Secret scanning and push protection | Free for public repos [C] ([GitHub](https://docs.github.com/en/get-started/learning-about-github/about-github-advanced-security)) | Any file | GitHub's own | GitHub's own | Every push; push protection refuses a push holding a known kind of token [C] ([docs](https://docs.github.com/en/code-security/secret-scanning/introduction/about-push-protection)) |
| Semgrep | The command-line tool is free (LGPL-2.1) [C] ([Community Edition](https://semgrep.dev/products/community-edition)) | C and C++ generally available, Bash experimental, no QML [C] ([languages](https://docs.semgrep.dev/supported-languages)) | None, run in our own Actions | Stays in the run | Any event |

- Dependabot alerts don't cover Actions pinned by commit, as Hearth's are, and Hearth's packages come from Fedora, not a file Dependabot reads [C] ([docs](https://docs.github.com/en/code-security/dependabot/dependabot-alerts/about-dependabot-alerts)).
- How often AI review comments lead to a change: from 0.9% to 74% across studies, depending on the tool; false alarms are the main reason they're turned down [S] ([GitHub Actions study](https://arxiv.org/abs/2508.18771), [CodeRabbit study](https://arxiv.org/html/2607.03316v2), [Azure study](https://arxiv.org/html/2412.18531v2)).

Review practices for code an AI wrote, when no one reads it closely:

| Practice | In Hearth | Evidence |
|---|---|---|
| A second AI reviews with no access to the first one's reasoning | No (the lead, 2026-12-12) | "A second session is also the easiest independent reviewer you can get" [C] ([Anthropic](https://code.claude.com/docs/en/best-practices)) |
| Small changes | One issue per change | Easier to review, "less likely to introduce bugs", "simpler to roll back" [C] ([Google](https://google.github.io/eng-practices/review/developer/small-cls.html)) |
| Evidence: the command run and its output | The results on each issue | Asked for in Anthropic's guidance [C] (same page) |
| Tests that fail first; mutation testing | Yes | — |
| A gate on new dependencies | Approval and pinned versions | "Do not add dependencies that may be malicious or hallucinated" [C] ([OpenSSF](https://best.openssf.org/Security-Focused-Guide-for-AI-Code-Assistant-Instructions)) |
| A plain-language summary of each change | The results on each issue | No study found |
| Reproducible builds | No | Lets anyone check that a download matches its source [C] ([reproducible-builds.org](https://reproducible-builds.org/)) |

Property-based tests weren't researched.

### GitHub rules and CI times [checked 2026-12-12]
- With passing checks required, a direct push that hasn't passed is refused ("GH006: Protected branch update failed"), so every change goes through a pull request; and a required check whose workflow is skipped by a path filter stays "Pending" and blocks merging [C] ([docs](https://docs.github.com/en/pull-requests/collaborating-with-pull-requests/collaborating-on-repositories-with-code-quality-features/troubleshooting-required-status-checks)).
- An admin on a ruleset's skip list can still push straight to the branch [C] ([docs](https://docs.github.com/en/repositories/configuring-branches-and-merges-in-your-repository/managing-rulesets/creating-rulesets-for-a-repository)). Claude pushes as the lead, so a skip for the lead covers Claude too.
- GitHub doesn't let a pull request's author approve it [M].
- One CI run on GitHub took about 20 minutes (2026-12-12): `tools/dev/check` 13 minutes (3 on the lead's machine, where ccache keeps compiled files), the image 10 (7.5 building, 2.3 clearing disk space, 1 booting). The two run side by side.
- CodeQL's first runs (2026-12-12): about 1 minute for the C++ and 40 seconds for the workflow files, no findings [T].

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
- Repo and code checks, code review, GitHub's scanners and branch protection: [design doc, Repo and code checks](../design.md#repo-and-code-checks).
- Docs plan (Claude's proposal): user docs and contributor docs kept apart, organised with Diátaxis (tutorials, how-to guides, reference, explanation).

## Still to test
Nothing open.
