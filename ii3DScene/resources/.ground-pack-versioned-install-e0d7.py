"""Publish one verified stage without modifying other SDK installations."""
import ctypes
import hashlib
import json
import os
from pathlib import Path
import shutil
import tempfile

root=Path('/Volumes/Workspace/SDK/ii3DScene'); build=root/'build'
for label in ('final','windows','linux'):
    report=json.loads((build/f'ground-pack-{label}-e0d7/report.json').read_text())
    assert report['succeeded'] and all(k['execution']=='not_requested' for k in report['kits'])
assert '100% tests passed out of 5' in (build/'ground-pack-full-tests-e0d7.log').read_text()
stage=build/'ground-pack-final-e0d7/kits/macos/Release/prefix/ii3DScene'
assert 'set(PACKAGE_VERSION "0.2.0")' in (stage/'lib/cmake/ii3DScene/ii3DSceneConfigVersion.cmake').read_text()
parent=Path('/Users/ymy/.local/SDK'); destination=parent/'ii3DScene-0.2.0'
inventory=build/'ground-pack-installed-files-e0d7.json'
assert parent.is_dir() and not os.path.lexists(destination) and not inventory.exists()
temporary=Path(tempfile.mkdtemp(prefix='.ground-pack-ii3dscene-0.2.0-',dir=parent))
try:
    shutil.copytree(stage,temporary,symlinks=True,dirs_exist_ok=True)
    files={}
    for source in stage.rglob('*'):
        relative=source.relative_to(stage); target=temporary/relative
        if source.is_symlink():
            assert target.is_symlink() and os.readlink(source)==os.readlink(target)
        elif source.is_file():
            assert target.is_file() and not target.is_symlink()
            with source.open('rb') as stream: expected=hashlib.file_digest(stream,'sha256').hexdigest()
            with target.open('rb') as stream: actual=hashlib.file_digest(stream,'sha256').hexdigest()
            assert actual==expected,str(relative); files[str(relative)]=actual
    libc=ctypes.CDLL('/usr/lib/libSystem.B.dylib',use_errno=True); rename=libc.renamex_np
    rename.argtypes=[ctypes.c_char_p,ctypes.c_char_p,ctypes.c_uint]; rename.restype=ctypes.c_int
    if rename(os.fsencode(temporary),os.fsencode(destination),0x4)!=0:
        error=ctypes.get_errno(); raise OSError(error,os.strerror(error),str(destination))
    with inventory.open('x') as stream:
        json.dump(files,stream,sort_keys=True,indent=2); stream.write('\n')
    print('GROUND_PACK_VERSIONED_INSTALL_OK',len(files),destination)
finally:
    if temporary.exists() and not temporary.is_symlink(): shutil.rmtree(temporary)
