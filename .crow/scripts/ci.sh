#!/usr/bin/env bash
# The jobs of Crow CI (.crow/*.yaml), one per workflow:
#
#   .crow/scripts/ci.sh checks          C parses, tool tests, the lint checks
#   .crow/scripts/ci.sh progress        the committed progress reports are current and valid
#   .crow/scripts/ci.sh publish         progress, then the reports go to the progress branch
#   .crow/scripts/ci.sh build           the game built from the agent's discs (none: it fails)
#   .crow/scripts/ci.sh build-reports   build's second step: the versions' reports, then the
#                                       comparison with what is committed
#
# A pull request is checked as it will land: merged into its target. checks, progress, publish
# and build-reports take their tools from pixi (lib.sh); build has them in its image.
set -euo pipefail

job=${1:?usage: ci.sh checks|progress|publish|build|build-reports}

# --- this repository ---

ci_name=rac1-decomp
base_branch=main

# shellcheck source=.crow/scripts/lib.sh
. "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

# The versions (docs/build/versions.md, tools/versions.py). pal is the primary.
versions=(pal pal_v1 us jp)
# Each version's disc image on the agent, its SHA-256, and its name in baserom/.
declare -A discs=(
    [pal]="rac1-pal.iso 0f18a6c84cd8d727ec8c21000a236ed5ce2f279cbb8d0682fa9747199ef73260"
    [pal_v1]="rac1-pal1.iso 501a1e628973339480312843ee264704c66a2c4df7bb2b4b42cb7d645b39b2b4"
    [us]="rac1-ntsc.iso ab849fe7cc9cc81c487d61b0d3ea15b5849943481b6a6ebf4d9aa9cf7bc40d9d"
    [jp]="rac1-jp.iso e1ef4b23df593f469f1be60a946a61899c67b6204e2bf0cd93c66a6c2c92faeb"
)
declare -A baserom=(
    [pal]=SCES_509.16.iso [pal_v1]=SCES_509.16_v1.00.iso [us]=SCUS_971.99.iso [jp]=SCPS_150.37.iso
)
# The NTSC decomp (config/versions/us/ntsc_decomp.txt), fetched into the cache.
export RAC1_NTSC_DECOMP=$cache/ntsc

# --- checks ---

job_checks() {
    say "C parses"
    clang --version | head -1
    python3 tools/check_syntax.py
    say "Tool tests"
    python3 -m unittest discover -b -q -s tools/tests -p 'test_*.py'
    say "No retail data"
    python3 tools/check_no_retail.py
    say "Names table and header agree"
    python3 tools/names.py check
    say "Overlay file names"
    python3 tools/overlay_rename.py --check
    say "Source paths"
    python3 tools/move_src.py --check
    say "FAKEMATCH tags and table agree"
    python3 tools/fakematch_scan.py --check
    say "Data files"
    python3 tools/data_in_c.py check
    say "Doc links"
    python3 tools/check_docs.py
    say "Formatted"
    python3 tools/format.py --check
    say "Counts did not go up"
    python3 tools/ratchets.py --check
}

# --- progress ---

# The NTSC-U report ByteMatch shows is the NTSC decomp's own count, made from its tree at the
# pinned commit with its fuzzy scores from its progress branch (docs/build/versions.md).
ntsc_report() {
    local dir
    dir=$(python3 tools/ntsc_source.py path)
    (
        cd "$dir"
        mkdir -p build/progress
        if git fetch -q --depth=1 origin progress 2> /dev/null \
            && git show FETCH_HEAD:fuzzy_scores.json > build/progress/fuzzy_scores.json; then
            echo "fuzzy scores from the NTSC decomp's progress branch"
        else
            rm -f build/progress/fuzzy_scores.json
        fi
        quiet ntsc-report python3 scripts/progress-report.py
    )
    # Its report holds negative function addresses since 6513252c, which objdiff rejects.
    python3 - "$dir/build/progress/report.json" "$reports/ntsc/report.json" << 'PY'
import json, os, sys
report = json.load(open(sys.argv[1]))
for unit in report["units"]:
    for function in unit.get("functions", []):
        if function.get("address", "0").startswith("-"):
            function["address"] = "0"
os.makedirs(os.path.dirname(sys.argv[2]), exist_ok=True)
json.dump(report, open(sys.argv[2], "w"), indent=2)
PY
    echo "NTSC decomp's report made"
}

# The reports as the progress branch holds them. Our own NTSC-U count (progress/us/) is not
# published: ByteMatch shows the NTSC decomp's.
stage_reports() {
    rm -rf "$reports"
    mkdir -p "$reports/pal_v1" "$reports/jp"
    cp progress/report.json "$reports/"
    cp progress/pal_v1/report.json "$reports/pal_v1/"
    cp progress/jp/report.json "$reports/jp/"
    # Functional C (nonmatching/functional.tsv): ByteMatch shows it apart, never as progress.
    quiet functional python3 tools/gen_functional_list.py -o "$reports/functional.json"
    ntsc_report
    python3 .crow/scripts/reports.py index "$reports" SCES_509.16 \
        SCES_509.16=report.json,functional.json SCES_509.16_v1=pal_v1/report.json \
        SCPS_150.37=jp/report.json SCUS_971.99=ntsc/report.json
}

# The committed reports (progress/). CI does not make them: that needs a build, which needs the
# discs. It checks that they are current (and, through tools/version_sync.py check, that the
# versions are in step) and valid.
job_progress() {
    say "The committed reports are current and the versions in step"
    python3 tools/gen_progress_report.py --check
    say "Reports to publish"
    stage_reports
    check_reports
}

# --- build ---

# The build step's Debian packages and Python requirements (lib.sh, setup_debian).
debian_packages=(ca-certificates curl git make patch xz-utils gcc g++ python3 python3-venv python3-dev wine cmake)
debian_requirements=requirements.txt

# SN ProDG's mirrors (docs/build/building.md), at fixed commits.
sn_301_url=https://github.com/AngheloAlf/SN-Systems-ProDG_for_PS2_3.01
sn_301_commit=d74f6fe08d24e7cf0df48cb570d85ad04db167c5
sn_24_url=https://github.com/AngheloAlf/sce_ps2_sdk_24
sn_24_commit=5c8bdf31f6bdd82ba4456413594198b5bd469f43

# A mirror at its commit, kept in the cache, linked into toolchain/NAME.
sn_mirror() {
    local name=$1 url=$2 commit=$3 dir=$cache/mirrors/$1-$3
    lock_cache
    if [ ! -d "$dir" ]; then
        rm -rf "$dir.part"
        git init -q "$dir.part"
        retry git -C "$dir.part" fetch -q --depth=1 "$url" "$commit"
        git -C "$dir.part" checkout -q FETCH_HEAD
        rm -rf "$dir.part/.git"
        mv "$dir.part" "$dir"
    fi
    unlock_cache
    mkdir -p toolchain
    ln -sfn "$dir" "toolchain/$name"
    echo "toolchain/$name: ${commit::10}"
}

# The GCC 3.2.3 C front end tools/gcc323.py builds (slow, once), kept in the cache by the hash
# of that script. A pull request only reads it.
build_gcc323() {
    local key saved
    key=$(git rev-parse HEAD:tools/gcc323.py)
    saved=$cache/gcc323/$key
    if [ -d "$saved" ]; then
        mkdir -p toolchain
        cp -a "$saved" toolchain/ps2dev-gcc323
        echo "GCC 3.2.3 front end ${key::10}: from the cache"
        return 0
    fi
    quiet gcc323 python3 tools/gcc323.py --setup
    echo "GCC 3.2.3 front end ${key::10}: built"
    [ "$event" != pull_request ] || return 0
    lock_cache
    if [ ! -d "$saved" ]; then
        rm -rf "$saved.part"
        mkdir -p "$cache/gcc323"
        cp -a toolchain/ps2dev-gcc323 "$saved.part"
        mv "$saved.part" "$saved"
    fi
    # shellcheck disable=SC2012
    ls -dt "$cache"/gcc323/*/ 2> /dev/null | tail -n +4 | while IFS= read -r old; do rm -rf "$old"; done
    unlock_cache
}

# PAL v2.00 built from its disc as tools/check_all.sh builds it, and its report made again. With
# all four discs the other versions are checked too (tools/version_sync.py run). Their reports
# are written by build-reports: the image's Python sums floats differently from CI's.
job_build() {
    local version image found=()
    rm -f "$out/built"
    for version in "${versions[@]}"; do
        # shellcheck disable=SC2086 # the table's two words
        if ! image=$(find_disc ${discs[$version]} 2> "$out/disc.txt"); then
            say "$version: no disc"
            cat "$out/disc.txt"
            continue
        fi
        mkdir -p baserom
        ln -sfn "$image" "baserom/${baserom[$version]}"
        found+=("$version")
    done
    if [ ! -e "baserom/${baserom[pal]}" ]; then
        echo "no PAL v2.00 disc on this agent: nothing was built (.crow/README.md, Discs)" >&2
        exit 1
    fi
    say "Programs from the discs"
    for version in "${found[@]}"; do
        quiet "dump-$version" python3 tools/versions.py dump --version "$version"
        echo "$version: dumped"
    done
    say "Tools"
    bootstrap_download_tools
    sn_mirror sn-prodg-3.01 "$sn_301_url" "$sn_301_commit"
    sn_mirror sn-prodg-24 "$sn_24_url" "$sn_24_commit"
    quiet compilers bash tools/setup_compilers.sh
    build_gcc323
    # One Wine server for the run, so the SN tools do not start one each.
    wineserver -p
    quiet asm bash tools/setup_asm.sh
    echo "asm/ made"
    say "PAL v2.00"
    bash tools/build_sn.sh | tail -6
    rm -rf build-sn/overlays/report
    quiet report python3 tools/gen_progress_report.py --no-build
    echo "report made"
    echo pal > "$out/built"
    if [ "${#found[@]}" = "${#versions[@]}" ]; then
        say "Every version"
        quiet version-sync python3 tools/version_sync.py run
        echo "versions checked"
        echo versions >> "$out/built"
    else
        say "Not every disc: the other versions are not checked"
    fi
}

# build's second step, with pixi's Python: the versions' reports, as tools/check_all.sh makes
# them on the host, then everything must equal what is committed.
job_build_reports() {
    local version
    if [ ! -f "$out/built" ]; then
        echo "nothing was built"
        return 0
    fi
    if grep -qx versions "$out/built"; then
        say "The versions' reports"
        for version in us pal_v1 jp; do
            python3 tools/version_report.py --version "$version" | tail -1
        done
    fi
    say "The reports and tables equal the committed ones"
    python3 tools/gen_progress_report.py --check
    python3 tools/check_regressions.py
    if ! git diff --quiet -- config progress; then
        git diff --stat -- config progress >&2
        echo "these differ from what is committed: run tools/check_all.sh and commit (docs/build/building.md)" >&2
        exit 1
    fi
    echo "equal"
}

# --- the job ---

case $job in
    publish)
        [ -n "$forgejo_repo_token" ] || { echo "publish needs the forgejo_repo_token secret (.crow/README.md)" >&2; exit 1; }
        setup_pixi
        ;;
    checks | progress | build-reports) setup_pixi ;;
    build) setup_debian "$debian_requirements" "${debian_packages[@]}" ;;
    *)
        echo "unknown job: $job" >&2
        exit 2
        ;;
esac
# build-reports follows build in the same workspace, already merged.
[ "$job" = build-reports ] || merge_target
"job_${job//-/_}"
