#!/usr/bin/env python3
"""Prepare, test, commit and publish a Dolphin release."""
import datetime
import importlib.util
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
FILES = ('VERSION', 'packaging/rpm/drivesync-dolphin.spec',
         'data/com.rtosta.DriveSync.Dolphin.metainfo.xml')
spec = importlib.util.spec_from_file_location('release_metadata', ROOT / 'scripts/release-metadata.py')
metadata = importlib.util.module_from_spec(spec)
spec.loader.exec_module(metadata)


def git(*args):
    return subprocess.check_output(['git', *args], cwd=ROOT, text=True).strip()


def key(version):
    match = metadata.SEMVER.fullmatch(version)
    if not match or any(p.isdigit() and len(p) > 1 and p.startswith('0') for p in (match[4] or '').split('.')):
        raise ValueError('Invalid SemVer version')
    pre = match[4]
    parts = tuple((0, int(p)) if p.isdigit() else (1, p) for p in pre.split('.')) if pre else ()
    return (*map(int, match.group(1, 2, 3)), pre is None, parts)


def replace(path, pattern, value):
    text = path.read_text()
    text, count = re.subn(pattern, lambda _: value, text, count=1, flags=re.MULTILINE)
    if count != 1:
        raise ValueError(f'Could not update {path.name}')
    path.write_text(text)


def run_tests():
    subprocess.run(['bash', 'scripts/build.sh', 'fedora', '45'], cwd=ROOT, check=True)


def publish(version):
    key(version)
    tag = 'v' + version
    if git('branch', '--show-current') != 'main' or git('status', '--porcelain', '--untracked-files=all'):
        raise ValueError('Publishing requires a clean main')
    subprocess.run(['git', 'fetch', 'origin', '--tags'], cwd=ROOT, check=True)
    old = (ROOT / 'VERSION').read_text().strip()
    if old != version:
        if key(version) <= key(old):
            raise ValueError(f'Version must be newer than {old}')
        if git('tag', '--list', tag):
            raise ValueError(f'Tag {tag} already exists')
        original = {name: (ROOT / name).read_bytes() for name in FILES}
        try:
            (ROOT / 'VERSION').write_text(version + '\n')
            match = metadata.SEMVER.fullmatch(version)
            rpm_version = '.'.join(match.group(1, 2, 3)) + ('~' + match[4] if match[4] else '') + ('+' + match[5] if match[5] else '')
            replace(ROOT / FILES[1], r'^Version:.*$', f'Version: {rpm_version}')
            replace(ROOT / FILES[1], r'^Release:.*$', 'Release: 1%{?dist}')
            kind = 'development' if match[4] else 'stable'
            release = f'<releases>\n    <release version="{version}" date="{datetime.date.today().isoformat()}" type="{kind}"/>'
            replace(ROOT / FILES[2], r'<releases>', release)
            subprocess.run(['python3', 'scripts/release-metadata.py', tag], cwd=ROOT, check=True)
            run_tests()
        except BaseException:
            for name, contents in original.items():
                (ROOT / name).write_bytes(contents)
            raise
        subprocess.run(['git', 'add', '--', *FILES], cwd=ROOT, check=True)
        subprocess.run(['git', 'commit', '-m', f'chore(release): prepare {version}'], cwd=ROOT, check=True)
    else:
        subprocess.run(['python3', 'scripts/release-metadata.py', tag], cwd=ROOT, check=True)
        run_tests()
    if git('tag', '--list', tag):
        if git('rev-parse', f'refs/tags/{tag}^{{commit}}') != git('rev-parse', 'HEAD'):
            raise ValueError(f'Tag {tag} points to another commit')
    else:
        subprocess.run(['git', 'tag', '-a', tag, '-m', f'DriveSync Dolphin {version}'], cwd=ROOT, check=True)
    subprocess.run(['git', 'push', '--atomic', 'origin', 'refs/heads/main', f'refs/tags/{tag}'], cwd=ROOT, check=True)


if __name__ == '__main__':
    try:
        if len(sys.argv) != 2:
            raise ValueError('Usage: make publish-tag <version>')
        publish(sys.argv[1])
    except (ValueError, OSError, subprocess.CalledProcessError) as error:
        sys.exit(f'Release publication failed: {error}')
