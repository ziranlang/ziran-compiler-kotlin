"""Run python3 -B src/compiler/frontends/kotlin/tests/sdk/kotlin_package.py [../../kryon/sleep] after building the SDK."""

import argparse
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[6]
CASES = ROOT / 'src/compiler/frontends/kotlin/tests/sdk/kotlin_package'
ENV = dict(os.environ, ZIRAN_ROOT=str(ROOT))


def check(sources, *, expected=None, diagnostic=None, literal=False):
    orders = (sources, sources[::-1]) if len(sources) > 1 else (sources,)
    for order in orders:
        label = ', '.join(path.name for path in order)
        with tempfile.TemporaryDirectory(prefix='kotlin-package-') as directory:
            image = Path(directory) / 'output.zx'
            result = subprocess.run(
                [ROOT / 'build/ziran-compile', 'source', *order, '-o', image],
                cwd=ROOT, env=ENV, capture_output=True, text=True, timeout=120)
            messages = (result.stdout + result.stderr).replace(str(CASES), '')
            if diagnostic:
                if result.returncode <= 0 or diagnostic not in messages.lower():
                    raise SystemExit(f'{label}: expected rejection mentioning {diagnostic!r}, '
                                     f'got exit {result.returncode}\n{messages}')
                continue
            if result.returncode:
                raise SystemExit(f'{label}: compilation failed ({result.returncode})\n{messages}')
            if literal and image.stat().st_size >= 1024:
                raise SystemExit(f'{label}: literal output linked unused helpers')
            run = subprocess.run([ROOT / 'build/ziran-run', image], cwd=ROOT, env=ENV,
                                 stdout=subprocess.PIPE, text=True, check=True, timeout=60)
            if run.stdout != expected:
                raise SystemExit(f'{label}: expected {expected!r}, got {run.stdout!r}')
    print(f'PASS {label}' + (' in both orders' if len(sources) > 1 else ''))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('sleep', nargs='?', type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix='kotlin-print-') as directory:
        source = Path(directory) / 'Main.kt'
        source.write_text('fun main() { /* literal */ println("Olá 九"); }\n')
        check([source], expected='Olá 九\n', literal=True)
        check([CASES.parents[1] / 'Lines.kt'], expected='first\n\nraw\\n\n九\nfirst\n', literal=True)
        source.write_text('fun main() { println("first"); println("${1 + 2}") }\n')
        check([source], expected='first\n3\n')
        script = Path(directory) / 'Main.kts'
        script.write_text('println("")\n')
        check([script], expected='\n', literal=True)
        script.write_text('println("one")\nprintln("two")\n')
        check([script], expected='one\ntwo\n', literal=True)
    sources = [CASES / 'Main.kt', CASES / 'Other.kt']
    check(sources, expected='14\n28\n31\n20\n')
    check([CASES / "First.kt", CASES / "Second.kt", CASES / "Parent.kt"],
          expected="true\nfalse\ntrue\n16\n")
    check([CASES / 'Usage.kt', CASES / 'Values.kt', CASES / 'Other.kt'],
          expected='21\n45\n42\n5\n1\n1\n-1\n0\n0\n-3\n-3\n')
    check([*sources, sources[0]], diagnostic='duplicate kotlin source')
    check([*sources, CASES / 'Foreign.kt'], diagnostic='package')
    check([CASES / 'Private.kt', CASES / 'Other.kt'], diagnostic='offset')
    if args.sleep:
        package = args.sleep.resolve() / 'src/main/java/xyz/waozi/sleep'
        check([CASES / 'sleep/Main.kt', package / 'SettingSection.kt', package / 'NatureMix.kt'],
              expected='true\nCoast\ntrue\nfalse\n22050\n6\n0/Drizzle/true|1/Coast/true|2/Storm/true\nHEART, HUE, EVENTS, HEALTH, AUTO, LUCID, FILES, BACKUPS, GOAL, BEDTIME\n')


if __name__ == '__main__':
    main()
