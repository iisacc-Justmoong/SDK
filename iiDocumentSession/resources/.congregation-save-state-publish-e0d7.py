"""Publish the tested document-session save transition without replacing user edits."""
from pathlib import Path
import hashlib
import json
import os
import tempfile

root = Path('/Volumes/Workspace/SDK/iiDocumentSession')
build = root / 'build'
candidate = build / 'congregation-save-state-work-e0d7'
archive = build / 'congregation-save-state-before-e0d7'
names = ['CMakeLists.txt', 'README.md', 'docs/Contract.md', 'docs/Contract.agent.json',
         'docs/Entrypoints/README.agent.json', 'docs/agent-index.json',
         'src/DocumentSession.cpp', 'src/DocumentSession.h', 'src/python/Bindings.cpp',
         'tests/contracts.cpp', 'tests/python_contracts.py']
if archive.exists(): raise RuntimeError('The session source archive already exists')
if '100% tests passed out of 5' not in (build / 'congregation-save-state-full-test-e0d7.log').read_text():
    raise RuntimeError('The session SDK regression suite has not passed')
reports = [candidate / 'build/save-state-final-builder-e0d7/report.json']
for variant in ('windows', 'linux'):
    source = build / f'congregation-save-state-{variant}-e0d7'
    reports.append(source / f'build/{variant}-builder-e0d7/report.json')
    for name in names:
        if not (source / name).is_file() or (source / name).read_bytes() != (candidate / name).read_bytes():
            raise RuntimeError(f'Cross-build source differs: {variant}/{name}')
for report in reports:
    if not json.loads(report.read_text())['succeeded']:
        raise RuntimeError('A session SDK build failed: ' + str(report))
    if report.stat().st_mtime_ns < max((candidate / name).stat().st_mtime_ns for name in names):
        raise RuntimeError('A session SDK build predates its candidate sources: ' + str(report))

before, after, modes = {}, {}, {}
for name in names:
    current, verified = root / name, candidate / name
    if current.is_symlink() or verified.is_symlink() or not current.is_file() or not verified.is_file():
        raise RuntimeError('A source path is unavailable: ' + name)
    before[name], after[name] = current.read_bytes(), verified.read_bytes()
    modes[name] = current.stat().st_mode & 0o777
    if before[name] == after[name]: raise RuntimeError('An expected change is absent: ' + name)

with tempfile.TemporaryDirectory(prefix='session-source-publish-', dir=build) as temporary:
    tmp = Path(temporary)
    for index, name in enumerate(names):
        (tmp / str(index)).write_bytes(after[name])
        (tmp / str(index)).chmod(modes[name])
    for name in names:
        if (root / name).read_bytes() != before[name] or (candidate / name).read_bytes() != after[name]:
            raise RuntimeError('A source changed during preparation: ' + name)
    archive.mkdir()
    for name in names:
        path = archive / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(before[name])
    (archive / 'candidate-digests.json').write_text(json.dumps(
        {name: hashlib.sha256(after[name]).hexdigest() for name in names}, indent=2) + '\n')
    written = []
    try:
        for index, name in enumerate(names):
            target = root / name
            if target.is_symlink() or target.read_bytes() != before[name]:
                raise RuntimeError('A source changed before publication: ' + name)
            os.replace(tmp / str(index), target)
            written.append(name)
        if any((root / name).read_bytes() != after[name] for name in names):
            raise RuntimeError('Published session source differs from its tested candidate')
    except BaseException:
        for index, name in enumerate(reversed(written)):
            target = root / name
            if not target.is_file() or target.is_symlink() or target.read_bytes() != after[name]: continue
            old = tmp / f'restore-{index}'
            old.write_bytes(before[name])
            old.chmod(modes[name])
            os.replace(old, target)
        raise
print('Published and verified', len(names), 'document-session SDK source and documentation files')
