# Crow CI

Checks for [Crow CI](https://ci.openrac.dev). The agent setup is the same as OpenRAC's (its
`.crow/README.md`). Each workflow runs `.crow/scripts/ci.sh <job>` on a Linux x86_64 agent
(docker or podman). `checks` and `build` run once per merge queue batch, not on every pull request push; `progress`
runs on pull requests too, merged into their target branch. All four decomp
repositories (rac1-decomp to rac4-decomp) use the same workflows, scripts and progress branch.

| Workflow | Runs on | What it does |
|---|---|---|
| `checks` | `queue/main`, by hand | C parses, tool tests, and the lint checks: no retail data, names, paths, FAKEMATCH, data, doc links, format, counts |
| `progress` | pull requests, `queue/main`, by hand | The committed progress reports are current, the versions in step, and the reports pass objdiff |
| `build` | `queue/main`, by hand | The game built from the agent's discs matches them, and so do the reports |
| `publish` | push to `main` | `progress`, then the reports go to the `progress` branch |

`queue/main` is the merge queue's branch ([merge-queue](https://git.openrac.dev/OpenRAC/merge-queue)).

The log shows one line per step and a short result. A long tool's output goes to
`.crow-out/<name>.log`; when it fails, its last 100 lines are shown. A failed job ends with the
command, the line, and the free disk and memory.

## Scripts

| File | What it is |
|---|---|
| `scripts/ci.sh` | The jobs. Only this file differs between the decomp repositories. |
| `scripts/lib.sh` | Log, cache, pixi, pull request merge, report checks and publish. The same everywhere. |
| `scripts/reports.py` | The reports' index (`reports.json`) and the progress summary. The same everywhere. |
| `scripts/discs.py` | Finds a disc image and checks its SHA-256. The same everywhere. |

## Tools

`checks`, `progress` and `publish` run in a plain Ubuntu container. Every tool comes from
[`pixi.toml`](../pixi.toml) at the versions [`pixi.lock`](../pixi.lock) pins: Python, Clang (`tools/check_syntax.py`), git, pyelftools and clang-format.
pixi itself and objdiff's command-line tool are downloaded at fixed versions and checked by
SHA-256. To change a version, edit `pixi.toml`, run `pixi lock` and commit both files.

`build` runs in 32-bit Debian (`i386/debian`, a fixed digest) with Wine and `requirements.txt`, as
`tools/docker/Dockerfile` has them. Its second step, `build-reports`, runs in the
plain Ubuntu container with pixi's Python: the image's Python sums floats differently, so the
versions' reports are written there, as `tools/check_all.sh` writes them on the host. Only this
repository has the second step.

The Debian packages (`ci.sh`, `debian_packages`) come from snapshot.debian.org at the date in
`lib.sh` (`debian_snapshot`), so every run gets the same ones. The .deb files and the Python
environment stay in the cache. pixi has nothing 32-bit, so this step does not use it.

## Discs

`build` runs only on an agent labelled `discs-rac1=yes` (in its `CROW_AGENT_LABELS`), and fails
when that agent lacks the PAL v2.00 image, so a pass always means the discs were checked. `checks`
and `progress` never need a disc. To build, put the images on the agent, one name each, as in
OpenRAC's CI, and give it the label:

| File | Release |
|---|---|
| `rac1-pal.iso` | PAL v2.00 (`SCES_509.16`), the primary: needed to build anything |
| `rac1-pal1.iso` | PAL v1.00 (`SCES_509.16`) |
| `rac1-ntsc.iso` | NTSC-U v1.00 (`SCUS_971.99`) |
| `rac1-jp.iso` | NTSC-J v1.02 (`SCPS_150.37`) |

The job looks in `OPENRAC_DISCS` (folders, `:` between them), then in `discs` beside the cache
folder (`/ci-cache/discs` in containers). An image counts only when its SHA-256 is the one in
`scripts/ci.sh`; the hash is read once per copy. A release without a good image is not built,
and the log says why.

With the PAL v2.00 disc it does what `tools/check_all.sh` does: dumps the programs, gets SN
ProDG's mirrors at fixed commits, runs `tools/setup_compilers.sh`, `tools/gcc323.py --setup` and
`tools/setup_asm.sh`, builds with `tools/build_sn.sh` and makes the report again. With all four
discs it also runs `tools/version_sync.py run`. Then `build-reports` writes the versions'
reports and fails when `config/` or `progress/` differ from what is committed, or a match number
dropped (`tools/check_regressions.py`).

Nothing from a disc leaves the agent: the build stays in the workspace and nothing is uploaded
or cached. Pull request code runs on the agent and can read its disc folder, so keep Crow's
approval for fork pull requests on.

## Caches

pixi's environment, objdiff and the build's tools stay on the agent, in the folder OpenRAC uses:
`/ci-cache` in containers (the owner mounts a host folder there), `/var/cache/openrac-ci` or
`~/.cache/openrac-ci` on a local agent, in a `rac1-decomp` folder. Without one, each run starts
from nothing. Every download is checked again at each use. Pull requests only read the built GCC 3.2.3 front end; other runs save it.

## Progress branch

`publish` puts the reports on the `progress` branch, one commit per change, as Lombyte does.
ByteMatch reads them there. Only main's newest commit publishes. A pull request's log shows
its change against its target branch.

`reports.json` on that branch lists every version: its ByteMatch id, its objdiff report and, if
there is one, its functional C list. ByteMatch reads it the same way in every decomp repository.
`default` is the version ByteMatch shows first.

| Version | Report | Made by |
|---|---|---|
| `SCES_509.16` | `report.json` | the default; `progress/report.json`, with `functional.json` (`tools/gen_functional_list.py`) |
| `SCES_509.16_v1` | `pal_v1/report.json` | `progress/pal_v1/` |
| `SCPS_150.37` | `jp/report.json` | `progress/jp/` |
| `SCUS_971.99` | `ntsc/report.json` | the NTSC decomp (Lombyte) at the commit in `config/versions/us/ntsc_decomp.txt`, made by its `scripts/progress-report.py`; our own NTSC-U count (`progress/us/`) is not published |

The token is `FORGEJO_REPO_TOKEN`: the `openrac-ci` bot's Forgejo token, from the OpenRAC
organization secret `forgejo_repo_token` in Crow (events push, tag, cron, manual; never pull
requests), the same in every OpenRAC repository. The bot needs write access here. Only
`publish` names it, and the repository does not need to be trusted in Crow. The token reaches
git only for publish's fetches and push, never the tools the job runs, its command line or the
log. The repositories are visible only to signed-in users, so a pull request's
clone step, the only one signed in, merges it into its target branch.

`.github/workflows/docker-publish.yml` still publishes the build image to ghcr.io on GitHub.
