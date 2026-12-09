"""Execution contracts for the SDK installer with resource-owned fixtures."""
import importlib.util
import contextlib
import io
import json
import os
import re
from pathlib import Path
import subprocess
import sys
import resource_workspace
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("install_all", ROOT / "install_all.py")
installer = importlib.util.module_from_spec(spec)
spec.loader.exec_module(installer)


class InstallAllTest(unittest.TestCase):
    def test_independent_modules_do_not_require_obsolete_gpu_edges(self):
        projects, _ = installer.discover(ROOT)
        self.assertNotIn('iiSDKCore', projects['iiGPU']['dependencies'])
        self.assertNotIn('iiGPU', projects['iiDecision']['dependencies'])
        order = installer.installation_order(projects)
        self.assertEqual(order[0], 'iiFileProvider')
        self.assertLess(order.index('iiFileProvider'), order.index('iiSDKBuilder'))
        self.assertLess(order.index('iiSDKCore'), order.index('iiSDKBuilder'))

    @unittest.skipUnless(os.name == "nt", "Windows shell selection")
    def test_windows_shell_selection_never_starts_wsl(self):
        with self.assertRaisesRegex(ValueError, "not WSL"):
            installer.installer_bash({"BASH_BINARY": "C:/Windows/System32/bash.exe"})
        bash = installer.installer_bash({"PATH": "C:/Windows/System32"})
        self.assertIsNotNone(bash)
        self.assertNotEqual(Path(bash).parent.name.lower(), "system32")
        result = subprocess.run([bash, "--version"], capture_output=True, text=True, check=True)
        self.assertIn("GNU bash", result.stdout)

    def test_windows_drive_prefixes_are_preserved(self):
        self.project("Native")
        with patch.dict(os.environ, {"CMAKE_PREFIX_PATH": "C:/SDK;D:/Qt"}), \
             patch.object(installer.os, "pathsep", ";"), \
             patch.object(installer, "install_project", return_value={}) as install:
            self.assertEqual(installer.main(["--root", str(self.root)]), 0)
        prefixes = install.call_args.args[4]["CMAKE_PREFIX_PATH"].split(";")
        self.assertIn("C:/SDK", prefixes)
        self.assertIn("D:/Qt", prefixes)

    def test_utf8_project_sources_are_discovered(self):
        path = self.project("Unicode")
        (path / "CMakeLists.txt").write_bytes("# 한국어 주석\nproject(Unicode)\n".encode("utf-8"))
        self.assertIn("Unicode", installer.discover(self.root)[0])

    def setUp(self):
        self.temp = resource_workspace.temporary("installer-test-")
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)

    def project(self, name, dependencies=(), fail=False):
        path = self.root / name
        path.mkdir()
        (path / "install.sh").write_text("#!/bin/sh\n" + ("exit 7\n" if fail else "printf '%s\\n' installed > installed.txt\n"), encoding="utf-8", newline="\n")
        if dependencies:
            (path / "install-dependencies.txt").write_text("\n".join(dependencies))
        return path

    def test_new_sdk_is_discovered_and_dependency_is_installed_first(self):
        self.project("A Consumer", ["Z Foundation"])
        self.project("Z Foundation")
        self.project("New Library")
        (self.root / "Empty Placeholder").mkdir()
        (self.root / ".private").mkdir()
        self.assertEqual(installer.main(["--root", str(self.root)]), 0)
        report_path = next((self.root / "resources/.state/install-all").glob("*/report.json"))
        report = json.loads(report_path.read_text())
        self.assertFalse((report_path.parent / "New Library.log").exists())
        self.assertNotIn("log", report["projects"]["New Library"])
        self.assertFalse((self.root / "build/install-all").exists())
        self.assertLess(report["order"].index("Z Foundation"), report["order"].index("A Consumer"))
        self.assertEqual(report["skipped_directories"], ["Empty Placeholder"])
        self.assertEqual(report["projects"]["New Library"]["status"], "installed")

    def test_failure_blocks_dependents_but_runs_independent_projects(self):
        self.project("A", fail=True)
        self.project("B", ["A"])
        self.project("C")
        self.assertEqual(installer.main(["--root", str(self.root)]), 1)
        self.assertFalse((self.root / "B/installed.txt").exists())
        self.assertTrue((self.root / "C/installed.txt").exists())

    def test_install_state_rejects_a_resource_symlink(self):
        self.project("A")
        other = self.root / "other-state"
        other.mkdir()
        resources = self.root / "resources"
        if os.name == "nt":
            resources.mkdir()
            with patch.object(Path, "is_symlink", autospec=True, side_effect=lambda path: path == resources):
                with self.assertRaisesRegex(ValueError, "cannot be a symlink"):
                    installer.main(["--root", str(self.root)])
        else:
            resources.symlink_to(other, target_is_directory=True)
            with self.assertRaisesRegex(ValueError, "cannot be a symlink"):
                installer.main(["--root", str(self.root)])
        self.assertEqual(list(other.iterdir()), [])

    def test_cycle_fails_before_installation(self):
        self.project("A", ["B"])
        self.project("B", ["A"])
        with self.assertRaisesRegex(ValueError, "cycle"):
            installer.main(["--root", str(self.root)])
        self.assertFalse((self.root / "A/installed.txt").exists())

    def test_targeted_retry_reuses_verified_dependencies(self):
        self.project("Consumer", ["Foundation"])
        self.project("Foundation", fail=True)
        self.assertEqual(installer.main(["--root", str(self.root), "--only", "Consumer", "--no-dependencies"]), 0)
        self.assertTrue((self.root / "Consumer/installed.txt").exists())
        self.assertFalse((self.root / "Foundation/installed.txt").exists())

    def test_cmake_dependencies_and_dry_run(self):
        a, b = self.project("FolderA"), self.project("FolderB")
        (a / "CMakeLists.txt").write_text("project(PackageA)\nfind_package(PackageB CONFIG REQUIRED)\n")
        (b / "CMakeLists.txt").write_text("project(PackageB)\n")
        projects, _ = installer.discover(self.root)
        self.assertEqual(projects["FolderA"]["dependencies"], {"FolderB"})
        self.assertEqual(installer.main(["--root", str(self.root), "--dry-run"]), 0)
        self.assertFalse((a / "installed.txt").exists())

    def test_provider_and_its_prerequisites_bootstrap_before_targeted_install(self):
        self.project("A Consumer")
        self.project("A Unselected")
        self.project("iiFileProvider", ["Z Foundation"])
        self.project("Z Foundation")
        prefix = self.root / ".installation"
        calls = []
        provider_calls = []

        def install(name, project, projects, args, environment, log, definitions, installer_args):
            calls.append(name)
            if name != "A Consumer":
                self.assertEqual(provider_calls, [])
            log.write(f"built {name}\n")
            if name == "iiFileProvider":
                library_name = ("iiFileProviderNative.dll" if os.name == "nt" else
                                "libiiFileProviderNative.dylib" if sys.platform == "darwin" else
                                "libiiFileProviderNative.so")
                library = prefix / name / "lib" / library_name
                library.parent.mkdir(parents=True)
                library.write_bytes(b"test provider")
            return {}

        def provider(operation, path, content="", native_library=None):
            self.assertIn("iiFileProvider", calls)
            self.assertIsNotNone(native_library)
            self.assertTrue(Path(native_library).is_relative_to(prefix / "iiFileProvider"))
            provider_calls.append(operation)
            if operation == "mkdir":
                path.mkdir(parents=True, exist_ok=True)
            elif operation == "create":
                path.touch(exist_ok=False)
            elif operation == "write":
                path.write_text(content, encoding="utf-8")
            else:
                self.fail(operation)

        with patch.object(installer, "install_project", side_effect=install), \
             patch.object(installer, "provider_operation", side_effect=provider):
            self.assertEqual(installer.main(["--root", str(self.root), "--prefix-root", str(prefix),
                                             "--only", "A Consumer", "--keep-logs"]), 0)
        self.assertEqual(calls, ["Z Foundation", "iiFileProvider", "A Consumer"])
        report_path = next((self.root / "resources/.state/install-all").glob("*/report.json"))
        report = json.loads(report_path.read_text())
        self.assertEqual(report["order"], calls)
        self.assertTrue(report["success"])
        self.assertEqual((report_path.parent / "iiFileProvider.log").read_text(), "built iiFileProvider\n")

    def test_failed_provider_prerequisite_reports_without_using_provider(self):
        self.project("Consumer")
        self.project("iiFileProvider", ["Foundation"])
        self.project("Foundation")
        calls = []
        stderr = io.StringIO()

        def install(name, project, projects, args, environment, log, definitions, installer_args):
            calls.append(name)
            log.write("bootstrap diagnostics\n")
            raise ValueError("foundation failed")

        with patch.object(installer, "install_project", side_effect=install), \
             patch.object(installer, "provider_operation") as provider, \
             contextlib.redirect_stderr(stderr):
            self.assertEqual(installer.main(["--root", str(self.root), "--only", "Consumer"]), 1)
        self.assertEqual(calls, ["Foundation"])
        provider.assert_not_called()
        self.assertIn("bootstrap diagnostics", stderr.getvalue())
        self.assertIn('"status": "blocked"', stderr.getvalue())
        self.assertIn('"success": false', stderr.getvalue())
        self.assertFalse((self.root / "resources/.state/install-all").exists())

    def test_failed_provider_install_stops_other_projects(self):
        self.project("Consumer")
        self.project("iiFileProvider")
        stderr = io.StringIO()
        calls = []

        def install(name, project, projects, args, environment, log, definitions, installer_args):
            calls.append(name)
            log.write("provider diagnostics\n")
            raise ValueError("provider build failed")

        with patch.object(installer, "install_project", side_effect=install), \
             patch.object(installer, "provider_operation") as provider, \
             contextlib.redirect_stderr(stderr):
            self.assertEqual(installer.main(["--root", str(self.root)]), 1)
        self.assertEqual(calls, ["iiFileProvider"])
        provider.assert_not_called()
        self.assertIn("provider diagnostics", stderr.getvalue())
        self.assertIn("provider build failed", stderr.getvalue())

    def test_targeted_retry_can_reuse_provider_without_reinstalling_it(self):
        self.project("Consumer")
        self.project("iiFileProvider")
        projects, _ = installer.discover(self.root)
        self.assertEqual(installer.installation_order(projects, ["Consumer"], True), ["Consumer"])
        self.assertEqual(installer.installation_order(projects, ["Consumer"]), ["iiFileProvider", "Consumer"])

    def test_buffered_command_keeps_output_on_failure(self):
        log = io.StringIO()
        with self.assertRaises(subprocess.CalledProcessError):
            installer.run([sys.executable, "-c", "import sys; print('diagnostic'); sys.exit(3)"],
                          self.root, os.environ.copy(), log)
        self.assertIn("diagnostic", log.getvalue())

    def test_provider_worker_uses_the_new_install_prefix(self):
        library = self.root / "custom-prefix/lib/provider"
        result = subprocess.CompletedProcess([], 0, stdout="", stderr="")
        with patch.object(installer.subprocess, "run", return_value=result) as run:
            installer.provider_operation("mkdir", self.root / "logs", native_library=library)
        self.assertEqual(run.call_args.kwargs["env"]["IIFILEPROVIDER_NATIVE_LIBRARY"], str(library))

    def test_provider_worker_accepts_the_selected_native_library(self):
        library = Path(resource_workspace.provider._native()._name)
        logs = self.root / "selected-provider-logs"
        installer.provider_operation("mkdir", logs, native_library=library)
        installer.provider_operation("write", logs / "report.json", "selected\n", native_library=library)
        self.assertEqual((logs / "report.json").read_text(), "selected\n")

    def test_provider_worker_rejects_a_fallback_library(self):
        adapter = self.root / "iiFileProvider/python/ii_file_provider.py"
        adapter.parent.mkdir(parents=True)
        adapter.write_text('''from types import SimpleNamespace
def _native():
    return SimpleNamespace(_name=__file__ + ".old-library")
def mkdir(path, parents=False, exist_ok=False):
    raise AssertionError("must not write with the fallback")
''', encoding="utf-8")
        with patch.object(installer, "__file__", str(self.root / "install_all.py")):
            with self.assertRaisesRegex(ValueError, "did not load the selected native library"):
                installer.provider_operation("mkdir", self.root / "logs",
                                             native_library=self.root / "new-library")
        self.assertFalse((self.root / "logs").exists())

    def test_old_provider_library_is_not_accepted_as_the_current_install(self):
        project = self.project("iiFileProvider")
        (project / "CMakeLists.txt").write_text("project(iiFileProvider NONE)\n")
        build = project / "build"
        build.mkdir()
        (build / "install_manifest.txt").write_text("/unrelated/current-install\n")
        prefix = self.root / ".installation"
        library_name = ("iiFileProviderNative.dll" if os.name == "nt" else
                        "libiiFileProviderNative.dylib" if sys.platform == "darwin" else
                        "libiiFileProviderNative.so")
        stale = prefix / "iiFileProvider/lib" / library_name
        stale.parent.mkdir(parents=True)
        stale.write_bytes(b"old provider")
        stderr = io.StringIO()
        with patch.object(installer, "run"), \
             patch.object(installer, "check_manifest", return_value=1), \
             patch.object(installer, "provider_operation") as provider, \
             contextlib.redirect_stderr(stderr):
            self.assertEqual(installer.main(["--root", str(self.root), "--prefix-root", str(prefix),
                                             "--no-tests"]), 1)
        provider.assert_not_called()
        self.assertIn("absent from the current install manifest", stderr.getvalue())
        self.assertEqual(stale.read_bytes(), b"old provider")

    def test_cmake_fallback_really_builds_tests_and_installs(self):
        path = self.root / "NewNative"
        path.mkdir()
        (path / "main.cpp").write_text("int main() { return 0; }\n")
        (path / "CMakeLists.txt").write_text('''cmake_minimum_required(VERSION 3.21)
project(NewNative LANGUAGES CXX)
include(CTest)
add_executable(probe main.cpp)
add_test(NAME probe COMMAND probe)
install(TARGETS probe RUNTIME DESTINATION bin)
''')
        prefix = self.root / ".installation"
        self.assertEqual(installer.main(["--root", str(self.root), "--prefix-root", str(prefix)]), 0)
        subprocess.run([str(prefix / "NewNative/bin/probe")], check=True)
        # Recover a cached path to a removed build tool.
        cache = path / "build/CMakeCache.txt"
        cache.write_text(re.sub(r"(CMAKE_MAKE_PROGRAM:[^=]+=).*", r"\1/deleted IDE/bin/build-tool", cache.read_text()))
        self.assertEqual(installer.main(["--root", str(self.root), "--prefix-root", str(prefix)]), 0)
        subprocess.run([str(prefix / "NewNative/bin/probe")], check=True)

    def test_no_tests_builds_and_installs_without_running_application(self):
        path = self.root / "Native"
        path.mkdir()
        (path / "CMakeLists.txt").write_text('''cmake_minimum_required(VERSION 3.21)
project(Native NONE)
include(CTest)
option(NATIVE_BUILD_EXAMPLES "Build examples" ON)
if(BUILD_TESTING)
  add_custom_target(unwanted_test ALL COMMAND "${CMAKE_COMMAND}" -E touch "${CMAKE_BINARY_DIR}/test-built")
endif()
if(NATIVE_BUILD_EXAMPLES)
  add_custom_target(unwanted_example ALL COMMAND "${CMAKE_COMMAND}" -E touch "${CMAKE_BINARY_DIR}/example-built")
endif()
add_test(NAME must_not_run COMMAND "${CMAKE_COMMAND}" -E false)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt" DESTINATION share)
''')
        prefix = self.root / ".installation"
        self.assertEqual(installer.main(["--root", str(self.root), "--prefix-root", str(prefix), "--no-tests"]), 0)
        report = json.loads(next((self.root / "resources/.state/install-all").glob("*/report.json")).read_text())
        self.assertEqual(report["projects"]["Native"]["tests"], "not_run")
        self.assertTrue((prefix / "Native/share/CMakeLists.txt").exists())
        self.assertFalse((path / "build/test-built").exists())
        self.assertFalse((path / "build/example-built").exists())

    def test_default_cmake_build_includes_tests_but_not_examples(self):
        path = self.root / "Native"
        path.mkdir()
        (path / "CMakeLists.txt").write_text('''cmake_minimum_required(VERSION 3.21)
project(Native NONE)
include(CTest)
option(NATIVE_BUILD_EXAMPLES "Build examples" ON)
if(BUILD_TESTING)
  add_custom_target(test_target ALL COMMAND "${CMAKE_COMMAND}" -E touch "${CMAKE_BINARY_DIR}/test-built")
  add_test(NAME native_contract COMMAND "${CMAKE_COMMAND}" -E true)
endif()
if(NATIVE_BUILD_EXAMPLES)
  add_custom_target(example ALL COMMAND "${CMAKE_COMMAND}" -E touch "${CMAKE_BINARY_DIR}/example-built")
endif()
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt" DESTINATION share)
''')
        self.assertEqual(installer.main(["--root", str(self.root), "--prefix-root", str(self.root / ".installation")]), 0)
        self.assertTrue((path / "build/test-built").exists())
        self.assertFalse((path / "build/example-built").exists())

    def test_running_status_is_persisted_before_installer(self):
        self.project("Native")
        def check_report(*args):
            report = json.loads(next((self.root / "resources/.state/install-all").glob("*/report.json")).read_text())
            self.assertEqual(report["projects"]["Native"]["status"], "running")
            return {}
        with patch.object(installer, "install_project", side_effect=check_report):
            self.assertEqual(installer.main(["--root", str(self.root)]), 0)

    def test_report_and_log_creation_uses_provider(self):
        self.project("Native")
        with patch.object(installer, "provider_operation", wraps=installer.provider_operation) as provider:
            self.assertEqual(installer.main(["--root", str(self.root)]), 0)
        operations = [call.args[0] for call in provider.call_args_list]
        self.assertIn("mkdir", operations)
        self.assertIn("create", operations)
        self.assertIn("write", operations)

    def test_provider_log_creation_failure_is_reported(self):
        self.project("Native")
        original = installer.provider_operation
        def fail_create(operation, path, content=""):
            if operation == "create":
                raise ValueError("provider unavailable")
            return original(operation, path, content)
        with patch.object(installer, "provider_operation", side_effect=fail_create):
            self.assertEqual(installer.main(["--root", str(self.root)]), 1)
        report = json.loads(next((self.root / "resources/.state/install-all").glob("*/report.json")).read_text())
        self.assertEqual(report["projects"]["Native"]["status"], "failed")
        self.assertIn("provider unavailable", report["projects"]["Native"]["error"])

    def test_existing_host_profile_is_preserved_without_explicit_refresh(self):
        path = self.root / "Native"
        path.mkdir()
        (path / "CMakeLists.txt").write_text('''cmake_minimum_required(VERSION 3.21)
project(Native NONE)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt" DESTINATION share)
''')
        host = {"Darwin": "macos", "Linux": "linux", "Windows": "windows"}[installer.platform.system()]
        prefix = self.root / ".installation"
        profile = prefix / "Native/platforms" / host / "share"
        profile.mkdir(parents=True)
        marker = profile / "CMakeLists.txt"
        marker.write_text("preserve different backend")
        os.utime(marker, (1, 1))
        self.assertEqual(installer.main(["--root", str(self.root), "--prefix-root", str(prefix), "--no-tests"]), 0)
        self.assertEqual(marker.read_text(), "preserve different backend")
        self.assertEqual(installer.main(["--root", str(self.root), "--prefix-root", str(prefix), "--no-tests", "--refresh-host-prefix"]), 0)
        self.assertNotEqual(marker.read_text(), "preserve different backend")

    def test_manifest_must_contain_a_file_in_the_requested_prefix(self):
        build = self.root / "build"
        build.mkdir(exist_ok=True)
        elsewhere = self.root / "unrelated"
        elsewhere.write_text("old installation")
        (build / "install_manifest.txt").write_text(str(elsewhere) + "\n")
        with self.assertRaisesRegex(ValueError, "requested prefix"):
            installer.check_manifest(build, "Native", self.root / "prefix")

    def test_lvrs_defaults_to_cmake_even_when_custom_installer_exists(self):
        path = self.project("LVRS", fail=True)
        (path / "CMakeLists.txt").write_text('''cmake_minimum_required(VERSION 3.21)
project(LVRS NONE)
include(CTest)
add_test(NAME probe COMMAND "${CMAKE_COMMAND}" -E true)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt" DESTINATION share)
''')
        self.assertEqual(installer.main(["--root", str(self.root), "--prefix-root", str(self.root / ".installation")]), 0)

    def test_sdk_package_cache_variants_are_cleared_before_explicit_overrides(self):
        path = self.root / "ProviderFixture"
        path.mkdir()
        (path / "CMakeLists.txt").write_text('''cmake_minimum_required(VERSION 3.21)
project(iiFileProvider NONE)
include(CTest)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt" DESTINATION share)
''')
        commands = []
        def record(command, directory, environment, log):
            commands.append(command)
        with patch.object(installer, "run", side_effect=record), patch.object(installer, "check_manifest", return_value=1):
            self.assertEqual(installer.main(["--root", str(self.root), "--prefix-root", str(self.root / ".installation"), "--no-tests", "--define=ProviderFixture=-DiiFileProviderNative_DIR=/explicit"]), 0)
        configure = commands[0]
        self.assertIn("-Uii*_DIR", configure)
        self.assertLess(configure.index("-UiiFileProvider*_DIR"), configure.index("-DiiFileProviderNative_DIR=/explicit"))

    def test_stale_variant_cache_selects_current_installed_package(self):
        dependency = self.root / "iiDep"
        dependency.mkdir()
        (dependency / "CMakeLists.txt").write_text("project(iiDep NONE)\n")
        consumer = self.root / "Consumer"
        consumer.mkdir()
        (consumer / "CMakeLists.txt").write_text('''cmake_minimum_required(VERSION 3.21)
project(Consumer NONE)
find_package(iiDepNative CONFIG REQUIRED)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/selected.txt" "${DEP_SELECTION}")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/selected.txt" DESTINATION share)
''')
        old = self.root / "old-package"
        old.mkdir()
        (old / "iiDepNativeConfig.cmake").write_text('set(DEP_SELECTION "old")\n')
        prefix = self.root / ".installation"
        current = prefix / "iiDep/lib/cmake/iiDepNative"
        current.mkdir(parents=True)
        (current / "iiDepNativeConfig.cmake").write_text('set(DEP_SELECTION "current")\n')
        subprocess.run(["cmake", "-S", str(consumer), "-B", str(consumer / "build"),
                        f"-DiiDepNative_DIR={old}"], check=True, capture_output=True)
        self.assertEqual((consumer / "build/selected.txt").read_text(), "old")
        self.assertEqual(installer.main(["--root", str(self.root), "--prefix-root", str(prefix),
                                         "--only", "Consumer", "--no-dependencies", "--no-tests"]), 0)
        self.assertEqual((prefix / "Consumer/share/selected.txt").read_text(), "current")


if __name__ == "__main__":
    unittest.main()
