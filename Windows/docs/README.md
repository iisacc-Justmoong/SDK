# Windows Documentation

## Windows build configuration

The project inventory includes the independent `ii3DGen` and `iiJob` CMake
projects. A user's SDK directory can be absent on a first installation. The
build driver uses the current Python interpreter and retains caller-supplied
CMake search paths and `Qt6_DIR`. `VCPKG_ROOT` selects the x64 package prefix,
toolchain and verification fingerprint; set custom values after sourcing the
development-shell helper, which initializes defaults. It forwards `DOKAN_ROOT` only for
iiSocietyContainer when provided; otherwise that project's own discovery and
errors apply. Existing test and installation failure conditions are unchanged.
LVRS and LVRS-Svelte are archived under `SDK/.Deprecated/` and excluded from
the active Windows build procedure. Legacy LVRS view checks are opt-in.

개발 셸은 현재 콘솔에서 UTF-8 코드 페이지를 사용하여 지역화된 MSVC의 헤더
의존성을 CMake와 Ninja가 같은 인코딩으로 읽게 한다. Windows 시스템 로캘은
변경하지 않는다. 코드 페이지 변경 전에 구성한 빌드는 새로 구성해야 하며,
`tests/dev_environment_dependencies.ps1`은 실제 헤더 변경 후 재빌드를 검증한다.

The default build inventory orders iiJson before iiActorObject and
iiAccountManager, iiJob before iiSocietyContainer, and iiColorManager before
LVUI and iiGUI. These entries record dependencies already required by their
current configurations. iiAccountManager and iiPhotoLibrary require iiSDKCore
for their presentation components. Optional features can require additional packages.
`iiSocialPublish` is a compatibility symlink to iiSocialIntegration and is
built through that canonical project rather than as a duplicate installation.

The current Society monitoring configuration requires the separately built
iiFileProvider Core I/O adapter. In a complete run, its C++ consumer project
is configured, built, tested and installed after iiFileProvider and iiSDKCore
and before iiSocietyHelper. Failure blocks that consumer and its dependents.
Partial runs that omit the adapter prerequisites continue to use whatever
adapter installation the selected consumer can discover.

The ii3DGen test-enabled configuration requires the prepared mlx-swift CPU
port; select its directory with `II3DGEN_MLX_TEST_SOURCE` before configuring,
or set the CMake cache path explicitly. The optional inference backend and its
model weights have additional separate requirements. iiSDKBuilder's HLS tests
discover clang from `LLVM_ROOT/bin`, common Windows LLVM installations, the
Visual Studio toolchain or `PATH`; `IISDK_HLS_CLANG` remains an explicit
override. Neither prerequisite is downloaded by the build driver.

On 2026-11-03 the isolated iiVirtualizer test host was stopped, so the Windows
guest build did not start. Previously observed storage stalls and memory
fluctuations were not established as resolved. These changes have no Windows
compilation, test, or installation result; project-specific dependencies and
actual execution remain separate prerequisites.

## Windows 애플리케이션 빌드 진입점

`BuildApplication.py`는 사용자가 초기화한 MSVC x64 환경에서 제품별 Windows iiSDKBuilder manifest를 실행한다. `CMAKE_PREFIX_PATH`의 절대 경로를 대상 키트의 `prefixes`로 전달하고, 빌더가 초기화하는 `PKG_CONFIG_PATH`와 `PKG_CONFIG_LIBDIR`은 명시된 경우 복원한다. `WindowsMsvcPrefix.cmake`를 지정하며, 존재하는 `VCPKG_ROOT` 도구체인은 `x64-windows`로 사용한다. 빌더 실행 파일이 PATH에 없으면 `--builder`에 지정한다. 원본 manifest 옆에 만든 고유 임시 manifest는 실행 종료 후 제거한다.

Workspace 루트에서 Society 또는 Dreamscapes의 `resources/iiSDKBuilder/windows-x64.json`을 인수로 전달한다. 제품별 전제 조건과 알려진 미구현 기능은 각 프로젝트의 `docs/WindowsValidation.md`를 따른다. 이 manifest는 패키지 생성과 앱 실행을 요청하지 않는다. 이 변경에 대한 Windows 빌드와 시험은 수행하지 않았다.

<!-- workspace-docs:document-map:start -->
## Human and agent document map

Markdown is the maintained human source. Agent JSON is a structured, source-traceable projection.

- Document: [`AGENT.md`](../AGENT.md); Agent JSON: [JSON](Entrypoints/AGENT.agent.json)
- Document: [`Publication-20261025.md`](../Publication-20261025.md); Agent JSON: [JSON](Entrypoints/Publication-20261025.agent.json)
- Document: [`README.md`](../README.md); Agent JSON: [JSON](Entrypoints/README.agent.json)
- Document: [`Verification-20261020.md`](../Verification-20261020.md); Agent JSON: [JSON](Entrypoints/Verification-20261020.agent.json)
- Document: [`Verification-20261024.md`](../Verification-20261024.md); Agent JSON: [JSON](Entrypoints/Verification-20261024.agent.json)
- Document: [`docs/GPU.md`](GPU.md); Agent JSON: [JSON](GPU.agent.json)
- Document: [`docs/Publication-20261025.md`](Publication-20261025.md); Agent JSON: [JSON](Publication-20261025.agent.json)
- Document: [`docs/RuntimeRetirement.md`](RuntimeRetirement.md); Agent JSON: [JSON](RuntimeRetirement.agent.json)
- Document: [`docs/Verification-20261020.md`](Verification-20261020.md); Agent JSON: [JSON](Verification-20261020.agent.json)
- Document: [`docs/Verification-20261024.md`](Verification-20261024.md); Agent JSON: [JSON](Verification-20261024.agent.json)
- Document: [`docs/documentation-structure.md`](documentation-structure.md); Agent JSON: [JSON](documentation-structure.agent.json)
<!-- workspace-docs:document-map:end -->

---

## 작성·변경 기록

- 변경: Codex | 2026-12-12T17:40:10+09:00 | iiSDKBuilder 기반 Windows 앱 빌드 진입점과 범위를 기록함.
