import hashlib
import ast
import re
import sys
from pathlib import Path

root=Path(sys.argv[1])
headers=[root/'src/GPU.h',root/'src/Session.h',root/'src/ComputeManager.h',root/'src/Runtime/Completion.h',root/'src/Runtime/CompletionService.h',root/'src/Runtime/DeviceThread.h']
for path in headers:
    if not path.exists(): continue
    text=path.read_text()
    assert not re.search(r'#\s*(?:include|import)\s*[<"](?:Q[A-Z]|Qt|vulkan/|Metal/|Foundation/)',text),path
for path in (root/'src').rglob('*'):
    if path.suffix not in ('.h','.cpp','.mm'): continue
    assert not re.search(r'#\s*(?:include|import)\s*[<"]iiSDKCore/',path.read_text()),path
for path,command in ((root/'CMakeLists.txt','package'),(root/'cmake/iiGPUConfig.cmake.in','dependency')):
    text=path.read_text()
    assert re.search(rf'find_{command}\s*\(\s*iiSDKCore\s+0\.20\s+CONFIG[^)]*COMPONENTS\s+Contracts',text),path
    assert not re.search(r'iiSDKCore::(?!Contracts\b)',text),path
bootstrap=ast.parse((root/'tools/fetch_dawn.py').read_text())
for node in ast.walk(bootstrap):
    if isinstance(node,ast.Import):
        assert all(not alias.name.startswith('ii_file_provider') for alias in node.names)
    if isinstance(node,ast.ImportFrom) and node.module:
        assert not node.module.startswith('ii_file_provider')
assert not (root/'include').exists(),'source headers must remain beside implementation'
source=root/'example/Acceleration/transform.comp'
assert hashlib.sha256(source.read_bytes()).hexdigest() in (root/'example/Acceleration/Shader.h').read_text()
assert 'vkQueueSubmit' in (root/'src/Backends/Vulkan.cpp').read_text()
assert '[command commit]' in (root/'src/Backends/Metal.mm').read_text()
print('public boundary and shader provenance passed')
