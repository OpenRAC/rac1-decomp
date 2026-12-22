#!/usr/bin/env python3
"""
Finds functions that are copies of one source: the same body in several levels, some with parts left out.

  python3 tools/tidy/level_copies.py                      # groups in src/overlays, most lines saved first
  python3 tools/tidy/level_copies.py --show NAME          # one group: the missing blocks and the differences
  python3 tools/tidy/level_copies.py --hero               # with the hero files (src/overlays/*/hero_*.c)
  python3 tools/tidy/level_copies.py --versions           # src/versions against the shared functions
  python3 tools/tidy/level_copies.py --versions --show NAME
  python3 tools/tidy/level_copies.py --check-hero [--rev 6f1c15604]    # are the known hero copies found?

Options: --rev REV reads src/ of a commit; --min-tokens N (40) leaves out smaller functions; --same P (0.80) is the
least share of the smaller function's tokens that the larger one must have, in order; -j N (6) processes; --tsv.

How: comments and preprocessor lines are dropped. Runs of 5 tokens with the names masked are an index, which picks at
most 40 candidates for each function by the rare runs they share. Each candidate pair is aligned statement by
statement, then token by token. A name that stands where the other copy has another name, every time, is not a
difference: it is that copy's name for the same thing. What is left is
  missing     tokens that only the larger function has (a part switched off)
  extra       tokens that only the smaller function has
  different   other tokens in the same place

"saved" is an estimate, not a count: the lines of the copies, less one body (the largest copy and the extra lines), two
lines for each switched block, and in each copy a frame of 8 lines and two lines for each renamed global.
The tool reads C only. Two copies that were decompiled in different styles look more different than their machine code
is, and are missed when less than --same is left. Similar code is not proof of one source: read a group before merging.
Functions that already take their body from a .inc file are left out. A function smaller than 0.35 of the other is
taken for a fragment, not for a copy.
"""
import argparse
import bisect
import collections
import difflib
import io
import math
import re
import subprocess
import sys
import tarfile
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
VERSIONS = ("us", "pal_v1", "jp")
RUN = 5                  # tokens in one index entry
LEAST_SIZE = 0.35        # a smaller share of the larger function than this is a fragment, not a copy
CANDIDATES = 40          # pairs compared for each function
COMMON = 200             # an index entry in more functions than this picks no candidates
FRAME = 8                # lines a copy keeps around the shared body

COMMENT = re.compile(r'/\*.*?\*/|//[^\n]*', re.S)
TOKEN = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|[A-Za-z_]\w*|0[xX][0-9A-Fa-f]+[uUlL]*'
                   r'|\d+\.?\d*(?:[eE][-+]?\d+)?[fFuUlL]*|\.\d+[fF]?|->|<<=|>>=|<<|>>|&&|\|\||\+\+|--|[-+*/%&|^=!<>]=|\S')
DEFINITION = re.compile(r'^(?!extern|typedef|struct\s+\w+\s*\{|INCLUDE_ASM|LINKER_REMNANT)[A-Za-z_][^\n;={}()#]*?'
                        r'\b([A-Za-z_]\w*)\(([^;{}#]*)\)\s*\{', re.M)
KEYWORDS = set('''if else for while do switch case default break continue return goto sizeof struct union enum void char
short int long float double signed unsigned static const volatile register extern inline s8 u8 s16 u16 s32 u32 s64 u64
f32 NULL STRUCT_OFFSET'''.split())
NAME = re.compile(r'[A-Za-z_]')
Function = collections.namedtuple('Function', 'file name line lines tokens where')


def number(token):
    """One spelling for each value: 0x10 is 16 and 1.f is 1.0f."""
    if token[0].isdigit() or (token[0] == '.' and len(token) > 1):
        body = token.rstrip('uUlL')
        try:
            if body[:2].lower() == '0x':
                return str(int(body, 16))
            if body.isdigit():
                return str(int(body))
            return repr(float(body.rstrip('fF'))) + 'f'
        except ValueError:
            pass
    return token


def functions(file, text):
    """Every function that has a body in the file."""
    blank = COMMENT.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), text)
    at = 0
    while m := DEFINITION.search(blank, at):
        end = blank.find('\n}', m.end() - 1)
        at = m.end() if end < 0 else end + 2
        body = blank[m.end():end if end >= 0 else m.end()]
        if m[1] in KEYWORDS or '.inc"' in body:
            continue
        code = re.sub(r'^[ \t]*#(?:[^\n]*\\\n)*[^\n]*', lambda d: re.sub(r'[^\n]', ' ', d[0]), body, flags=re.M)
        first = blank.count('\n', 0, m.start()) + 1
        start = blank.count('\n', 0, m.end()) + 1
        tokens = [number(t) for t in TOKEN.findall(m[2])] + [';']
        where = [first] * len(tokens)
        ends = [n.start() for n in re.finditer('\n', code)]
        for t in TOKEN.finditer(code):
            tokens.append(number(t[0]))
            where.append(start + bisect.bisect_left(ends, t.start()))
        yield Function(file, m[1], first, blank.count('\n', m.start(), at) + 1, tokens, where)


def sources(rev, prefix):
    """(path, text) for each C file below prefix, in the work tree or in a commit."""
    if not rev:
        for p in sorted((ROOT / prefix).rglob('*.c')):
            yield str(p.relative_to(ROOT)), p.read_text(errors='replace')
        return
    data = subprocess.run(['git', 'archive', rev, prefix], cwd=ROOT, capture_output=True, check=True).stdout
    with tarfile.open(fileobj=io.BytesIO(data)) as tar:
        for m in sorted(tar.getmembers(), key=lambda m: m.name):
            if m.name.endswith('.c'):
                yield m.name, tar.extractfile(m).read().decode(errors='replace')


def masked(tokens):
    return ['N' if NAME.match(t) and t not in KEYWORDS else t for t in tokens]


def candidates(funcs):
    """The pairs (larger, smaller) worth a full comparison."""
    runs, places = [], collections.defaultdict(list)
    for n, f in enumerate(funcs):
        t = masked(f.tokens)
        r = {hash(tuple(t[i:i + RUN])) for i in range(len(t) - RUN + 1)}
        runs.append(r)
        for x in r:
            places[x].append(n)
    weight = {x: math.log(len(funcs) / len(p)) for x, p in places.items()}
    total = [sum(weight[x] for x in r) for r in runs]
    pairs = set()
    for n, r in enumerate(runs):
        score = collections.Counter()
        for x in r:
            if len(places[x]) <= COMMON:
                for o in places[x]:
                    if o != n:
                        score[o] += weight[x]
        # Contained counts as much as equal: a level may have only half of the function.
        size = len(funcs[n].tokens)
        for o in [o for o in score if not LEAST_SIZE <= len(funcs[o].tokens) / size <= 1 / LEAST_SIZE]:
            del score[o]
        ranked = sorted(score, key=lambda o: -score[o] / min(total[n], total[o]))
        for o in ranked[:CANDIDATES]:
            if score[o] >= 0.10 * min(total[n], total[o]):
                big, small = sorted((n, o), key=lambda i: (-len(funcs[i].tokens), i))
                pairs.add((big, small))
    return pairs


def statements(tokens):
    """[start, end) of each statement or brace."""
    out, start, depth = [], 0, 0
    for i, t in enumerate(tokens):
        depth += (t == '(') - (t == ')')
        if t in '{}' or (t in ';:' and depth <= 0):
            out.append((start, i + 1))
            start = i + 1
    if start < len(tokens):
        out.append((start, len(tokens)))
    return out


def align(a, b, names):
    """Opcodes over tokens: statements first, then the tokens of the statements that differ."""
    b = [names.get(t, t) for t in b]
    ma, mb = masked(a), masked(b)
    sa, sb = statements(a), statements(b)
    ka, kb = ([hash(tuple(m[i:j])) for i, j in s] for m, s in ((ma, sa), (mb, sb)))
    out = []
    for op, i, j, k, l in difflib.SequenceMatcher(None, ka, kb, autojunk=False).get_opcodes():
        a0, a1 = (sa[i][0], sa[j - 1][1]) if j > i else (sa[i][0] if i < len(sa) else len(a),) * 2
        b0, b1 = (sb[k][0], sb[l - 1][1]) if l > k else (sb[k][0] if k < len(sb) else len(b),) * 2
        if op == 'equal':
            out.append((op, a0, a1, b0, b1))
        elif op == 'replace':
            x, y = a[a0:a1], b[b0:b1]
            junk = len(x) * len(y) > 4_000_000
            for o, p, q, r, s in difflib.SequenceMatcher(None, x, y, autojunk=junk).get_opcodes():
                if o == 'replace' and q - p == s - r and ma[a0 + p:a0 + q] == mb[b0 + r:b0 + s]:
                    o = 'equal'
                out.append((o, a0 + p, a0 + q, b0 + r, b0 + s))
        else:
            out.append((op, a0, a1, b0, b1))
    return out


def compare(a, b):
    """How the smaller function b differs from a."""
    names = {}
    for _ in range(2):
        votes = collections.Counter()
        for op, i, j, k, l in align(a.tokens, b.tokens, names):
            if op == 'equal':
                votes.update((y, x) for x, y in zip(a.tokens[i:j], b.tokens[k:l]) if NAME.match(x) and NAME.match(y))
        names = {}
        for (y, x), _ in votes.most_common():
            names.setdefault(y, x)
    ops = []
    for op, i, j, k, l in align(a.tokens, b.tokens, names):
        if op != 'equal':
            ops.append((op, i, j, k, l))
            continue
        for x in range(j - i):
            if a.tokens[i + x] != names.get(b.tokens[k + x], b.tokens[k + x]):
                ops.append(('replace', i + x, i + x + 1, k + x, k + x + 1))
    missing = [(i, j) for op, i, j, k, l in ops if op == 'delete']
    extra = [(k, l) for op, i, j, k, l in ops if op == 'insert']
    different = [(i, j, k, l) for op, i, j, k, l in ops if op == 'replace']
    gone = sum(l - k for k, l in extra) + sum(l - k for i, j, k, l in different)
    renamed = {y: x for y, x in names.items() if y != x and y in b.tokens}
    return {'same': 1 - gone / len(b.tokens), 'missing': missing, 'extra': extra, 'different': different,
            'renamed': renamed}


FUNCS = []


def load(funcs):
    global FUNCS
    FUNCS = funcs


def compare_at(pair):
    return pair, compare(FUNCS[pair[0]], FUNCS[pair[1]])


def global_names(rev):
    """Names that the function does not declare itself: found in two files or more, or declared in a header."""
    seen = collections.Counter()
    for prefix in ('src/overlays', 'src/data'):
        try:
            for _, text in sources(rev, prefix):
                seen.update(set(re.findall(r'\b[A-Za-z_]\w{4,}', text)))
        except subprocess.CalledProcessError:
            pass
    for p in (ROOT / 'include').rglob('*.h'):
        text = p.read_text(errors='replace')
        seen.update(n for n in re.findall(r'^(?:extern|#define)[^\n;]*?\b(\w{4,})\s*(?:[\[;(]|$)', text, re.M))
        seen.update(re.findall(r'\b(\w{4,})\([^;{}]*\);', text))
    return seen


def locals_of(f):
    """Names a function declares: parameters, and names after a type at the start of a statement."""
    found = set()
    for i, j in statements(f.tokens):
        s = f.tokens[i:j]
        if len(s) > 2 and NAME.match(s[0]) and s[0] not in ('return', 'goto', 'case', 'else', 'do') \
                and '(' not in s[1:2] and s[1] not in ('=', '->', '.', '[', '+=', '-=', '++', '--', ':'):
            found.update(x for x, y in zip(s[1:], s[2:]) if NAME.match(x) and y in ('=', ';', ',', '[', ')', '('))
    return found


def lines_of(f, i, j):
    return (f.where[min(i, len(f.where) - 1)], f.where[min(max(j - 1, i), len(f.where) - 1)])


def span(f, i, j):
    first, last = lines_of(f, i, j)
    return last - first + 1


def level(f):
    return f.file.split('/')[2]


def groups(funcs, results, same):
    """Star-shaped groups: every copy is compared with the group's largest function, not with its neighbour."""
    near = collections.defaultdict(dict)
    for (a, b), r in results.items():
        if r['same'] >= same:
            near[a][b] = r
    used, out = set(), []
    for a in sorted(near, key=lambda n: -len(funcs[n].tokens)):
        if a in used:
            continue
        copies = {b: r for b, r in near[a].items() if b not in used}
        if copies:
            used |= {a, *copies}
            out.append((a, copies))
    return out


def widen(pairs, funcs, results, same):
    """Pairs that would join a group through a third function."""
    more = set()
    near = collections.defaultdict(set)
    for (a, b), r in results.items():
        if r['same'] >= same:
            near[a].add(b)
            near[b].add(a)
    for n, others in near.items():
        for x in others:
            for y in near[x]:
                big, small = sorted((n, y), key=lambda i: (-len(funcs[i].tokens), i))
                if y != n and len(funcs[small].tokens) >= LEAST_SIZE * len(funcs[big].tokens):
                    more.add((big, small))
    return more - pairs


def group_row(funcs, a, copies, seen):
    main = funcs[a]
    own = locals_of(main)
    blocks = {b for r in copies.values() for b in r['missing'] if b[1] - b[0] > 3}
    body, frames, renames = main.lines, 0, set()
    for n, r in copies.items():
        f = funcs[n]
        body += sum(span(f, k, l) + 2 for k, l in r['extra'] if l - k > 3)
        body += sum(span(f, k, l) + 2 for i, j, k, l in r['different'] if l - k > 3)
        mine = locals_of(f)
        globals_ = {y: x for y, x in r['renamed'].items()
                    if y not in mine and x not in own and seen[y] and y not in (f.name, main.name)}
        renames |= set(globals_.items())
        frames += FRAME + 2 * len(globals_)
    total = main.lines + sum(funcs[n].lines for n in copies)
    saved = total - (body + 2 * len(blocks) + frames + FRAME)
    count = lambda key, f=lambda t: t[1] - t[0]: sum(f(t) for r in copies.values() for t in r[key])
    return {'saved': saved, 'total': total, 'copies': len(copies) + 1, 'missing': count('missing'),
            'blocks': len(blocks), 'extra': count('extra'), 'different': count('different', lambda t: t[3] - t[2]),
            'globals': len(renames), 'same': min(r['same'] for r in copies.values()),
            'levels': sorted({level(funcs[n]) for n in (a, *copies)}),
            'files': len({funcs[n].file for n in (a, *copies)})}


def text(f, i, j, most=24):
    return ' '.join(f.tokens[i:min(j, i + most)]) + (' ...' if j - i > most else '')


def show(a, b, r):
    print(f"\n  {b.file}:{b.line} {b.name}, {b.lines} lines, {r['same']:.1%} of it is in {a.name}")
    for i, j in r['missing']:
        first, last = lines_of(a, i, j)
        print(f"    missing   {a.name}:{first}-{last} ({j - i} tokens)  {text(a, i, j)}")
    for k, l in r['extra']:
        print(f"    extra     {b.name}:{lines_of(b, k, l)[0]} ({l - k} tokens)  {text(b, k, l)}")
    for i, j, k, l in r['different']:
        print(f"    different {b.name}:{b.where[k]}  {text(a, i, j)}  |  {text(b, k, l)}")


def report_groups(args, funcs, results):
    seen = global_names(args.rev)
    rows = [(group_row(funcs, a, copies, seen), a, copies) for a, copies in groups(funcs, results, args.same)]
    rows.sort(key=lambda r: (-r[0]['saved'], r[1]))
    if args.show:
        for row, a, copies in rows:
            if args.show in {funcs[n].name for n in (a, *copies)}:
                print(f"{funcs[a].file}:{funcs[a].line} {funcs[a].name}, {funcs[a].lines} lines")
                for n, r in sorted(copies.items()):
                    show(funcs[a], funcs[n], r)
        return
    columns = 'saved total copies files missing blocks extra different globals same'.split()
    line = '\t'.join if args.tsv else lambda c: ' '.join(f'{x:>9}' for x in c[:-1]) + '  ' + c[-1]
    print(line(columns + ['copies']))
    for row, a, copies in rows:
        if row['saved'] <= 0 and not args.all:
            continue
        cells = [f"{row[c]:.3f}" if c == 'same' else str(row[c]) for c in columns]
        print(line(cells + [', '.join(f"{funcs[n].file[13:]}:{funcs[n].name}" for n in (a, *sorted(copies)))]))
    good = [r[0] for r in rows if r[0]['saved'] > 0]
    print(f"{len(funcs)} functions, {len(results)} pairs compared, {len(rows)} groups; {len(good)} of them would save "
          f"lines, about {sum(r['saved'] for r in good)} in all (estimate)", file=sys.stderr)


def overlay_functions(args, hero):
    out = []
    for file, body in sources(args.rev, 'src/overlays'):
        if hero or not Path(file).name.startswith('hero_'):
            out += [f for f in functions(file, body) if len(f.tokens) >= args.min_tokens]
    return out


def run(args, funcs):
    pairs = candidates(funcs)
    results = {}
    with ProcessPoolExecutor(args.jobs, initializer=load, initargs=(funcs,)) as pool:
        results.update(pool.map(compare_at, sorted(pairs), chunksize=32))
        results.update(pool.map(compare_at, sorted(widen(pairs, funcs, results, args.same)), chunksize=32))
    return results


HERO = {
    'enter': '''HeroEnterMoveState l01_hero_set_state HeroL02_SetMoveState HeroL03_SetMoveState l05_HeroEnterMoveState
        HeroL06_TrySetMoveState Hero_TryMoveStateL08 Hero_TrySetMoveStateL11 HeroL12_SetMoveState
        Hero_TryMoveStateL14 HeroQuartu_TrySetMoveState l16_HeroEnterMoveState l17_HeroEnterMoveState
        l18_HeroEnterMoveState''',
    'movement': '''hero_update_movement HeroStatePhysics update_hero_state_motion HeroL03_UpdateStatePhysics
        Hero_UpdateMovement HeroL06_UpdateMovement HeroL08_UpdateStatePhysics HeroL11_UpdateMovement
        Hero_UpdateStatePhysicsL12 HeroL14_UpdateStatePhysics Hero_UpdateStatePhysicsL15 l16_hero_update_movement
        l17_hero_update_movement l18_hero_update_movement''',
    'transitions': '''hero_update_transitions HeroL01_UpdateStateTransitions HeroL02_UpdateStateTransitions
        HeroL03_UpdateStateTransitions HeroL05_UpdateStateTransitions l06_hero_update_transitions
        HeroL08_UpdateStateTransitions HeroL11_UpdateStateTransitions HeroL12_UpdateStateTransitions
        HeroOltanis_UpdateStateTransitions HeroL15_UpdateStateTransitions Hero_ChooseStateTransition
        l17_hero_update_transitions l18_hero_update_transitions''',
}


def check_hero(args, funcs, results):
    """Says which of the copies named above are in one group, and what else is in it."""
    at = collections.defaultdict(list)
    for n, f in enumerate(funcs):
        at[f.name].append(n)
    found = groups(funcs, results, args.same)
    for kind, names in HERO.items():
        members = {n for name in names.split() for n in at.get(name, [])}
        if not members:
            print(f'{kind}: not in this tree')
            continue
        whole = [{a, *c} for a, c in found if members & {a, *c}]
        best = max(whole, key=lambda g: len(g & members), default=set())
        print(f'{kind}: {len(members)} known, {len(members & best)} in one group of {len(best)}')
        for n in sorted(best):
            print(f"  {'known' if n in members else 'found'}  {funcs[n].file} {funcs[n].name}")
        for n in sorted(members - best):
            print(f'  MISSED {funcs[n].file} {funcs[n].name}')


def version_pairs(args):
    """(version, copy, shared function) for each definition in src/versions."""
    shared = {}
    for prefix in ('src/overlays', 'src/game', 'src/core'):
        for file, body in sources(args.rev, prefix):
            for f in functions(file, body):
                shared[file, f.name] = f
    for file, body in sources(args.rev, 'src/versions'):
        version, rest = file.split('/', 3)[2:]
        for f in functions(file, body):
            yield version, f, shared.get(('src/' + rest.rsplit('/', 1)[0] + '.c', f.name))


def compare_version(item):
    version, f, main = item
    big, small = (main, f) if len(main.tokens) >= len(f.tokens) else (f, main)
    return version, f, main, compare(big, small), big is main


def report_versions(args):
    items = list(version_pairs(args))
    alone = [i for i in items if i[2] is None]
    with ProcessPoolExecutor(args.jobs) as pool:
        rows = list(pool.map(compare_version, [i for i in items if i[2]], chunksize=4))
    size = lambda r: sum(j - i for i, j in r['missing']) + sum(l - k for k, l in r['extra']) \
        + sum(max(j - i, l - k) for i, j, k, l in r['different'])
    rows.sort(key=lambda x: size(x[3]))
    if args.show:
        for version, f, main, r, main_first in rows:
            if f.name == args.show or args.show in f.file:
                print(f"\n{version}: {f.file} against {main.file}:{main.line}")
                show(*((main, f) if main_first else (f, main)), r)
        return
    line = '\t'.join if args.tsv else lambda c: ' '.join(f'{x:>9}' for x in c[:-1]) + '  ' + c[-1]
    print(line('version lines tokens changed places renamed copy'.split()))
    for version, f, main, r, _ in rows:
        places = len(r['missing']) + len(r['extra']) + len(r['different'])
        print(line([version, str(f.lines), str(len(f.tokens)), str(size(r)), str(places), str(len(r['renamed'])),
                    f'{f.file}:{f.name}']))
    for top in (0, 5, 20, 60, 10 ** 9):
        some = [x for x in rows if size(x[3]) <= top]
        print(f"at most {top} tokens changed: {len(some)} copies, {sum(x[1].lines for x in some)} lines",
              file=sys.stderr)
    print(f"{len(alone)} definitions have no function of that name in the shared file", file=sys.stderr)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--show', metavar='NAME')
    p.add_argument('--hero', action='store_true')
    p.add_argument('--versions', action='store_true')
    p.add_argument('--check-hero', action='store_true')
    p.add_argument('--all', action='store_true', help='also the groups that save nothing')
    p.add_argument('--tsv', action='store_true')
    p.add_argument('--rev')
    p.add_argument('--min-tokens', type=int, default=40)
    p.add_argument('--same', type=float, default=0.80)
    p.add_argument('-j', '--jobs', type=int, default=6)
    args = p.parse_args()
    if args.versions:
        report_versions(args)
        return
    funcs = overlay_functions(args, args.hero or args.check_hero)
    results = run(args, funcs)
    if args.check_hero:
        check_hero(args, funcs, results)
    else:
        report_groups(args, funcs, results)


if __name__ == '__main__':
    main()
