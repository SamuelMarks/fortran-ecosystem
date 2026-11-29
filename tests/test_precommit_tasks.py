#!/usr/bin/env python3
"""Comprehensive 100%-coverage unit test suite for `scripts/precommit_tasks.py`.

@file test_precommit_tasks.py
@module fortran_ecosystem_precommit_tests
@brief Verifies monorepo hygiene, linting, CMake configuration, and per-project
pre-commit dispatch with 100% statement and branch coverage.
"""

from __future__ import annotations

import builtins
import io
import os
import pathlib
import stat
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

MONOREPO_ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(MONOREPO_ROOT / "scripts"))

import precommit_tasks  # noqa: E402


class TestPrecommitTasksHelpers(unittest.TestCase):
    """Verify sibling discovery, YAML import fallback, tool checks, and Markdown/Python audits."""

    def test_import_yaml_available_and_missing(self) -> None:
        """`_import_yaml` returns the yaml module when present and `None` on `ImportError`.

        @return None.
        """
        self.assertIsNotNone(precommit_tasks._import_yaml())
        real_import = builtins.__import__

        def fake_import(name: str, *args: object, **kwargs: object) -> object:
            """Raise `ImportError` specifically for `yaml`.

            @param name Target module name.
            @param args Positional import arguments.
            @param kwargs Keyword import arguments.
            @return Imported module object.
            """
            if name == "yaml":
                raise ImportError("no yaml")
            return real_import(name, *args, **kwargs)

        with mock.patch("builtins.__import__", side_effect=fake_import):
            self.assertIsNone(precommit_tasks._import_yaml())

    def test_require_tool_found_and_missing(self) -> None:
        """`_require_tool` returns resolved path when present and raises `RuntimeError` otherwise.

        @return None.
        """
        with mock.patch("shutil.which", return_value="/usr/bin/cmake"):
            self.assertEqual(precommit_tasks._require_tool("cmake"), "/usr/bin/cmake")
        with mock.patch("shutil.which", return_value=None):
            with self.assertRaises(RuntimeError):
                precommit_tasks._require_tool("missing_tool")

    def test_find_sibling_repo_ci_local_and_missing(self) -> None:
        """`find_sibling_repo` resolves monorepo child first, then parent sibling, then `None`.

        @return None.
        """
        with tempfile.TemporaryDirectory() as tmp:
            base = pathlib.Path(tmp)
            mono = base / "fortran-ecosystem"
            mono.mkdir()
            self.assertIsNone(precommit_tasks.find_sibling_repo(mono, "c-orm"))

            parent_sib = base / "c-orm"
            parent_sib.mkdir()
            (parent_sib / "CMakeLists.txt").write_text("", encoding="utf-8")
            self.assertEqual(precommit_tasks.find_sibling_repo(mono, "c-orm"), parent_sib.resolve())

            ci_sib = mono / "c-orm"
            ci_sib.mkdir()
            (ci_sib / "CMakeLists.txt").write_text("", encoding="utf-8")
            self.assertEqual(precommit_tasks.find_sibling_repo(mono, "c-orm"), ci_sib.resolve())

    def test_find_cdd_c_binary_precedence(self) -> None:
        """`find_cdd_c_binary` checks env var, sibling/build paths, `PATH`, and returns `None`.

        @return None.
        """
        with tempfile.TemporaryDirectory() as tmp:
            base = pathlib.Path(tmp)
            mono = base / "mono"
            proj = mono / "fortran-orm"
            proj.mkdir(parents=True)

            env_bin = base / "env-cdd-c"
            env_bin.write_text("#!/bin/sh\n", encoding="utf-8")
            env_bin.chmod(0o755)
            with mock.patch.dict(os.environ, {"FORTRAN_ORM_CDD_C_BIN": str(env_bin)}, clear=False):
                self.assertEqual(precommit_tasks.find_cdd_c_binary(mono, proj), env_bin.resolve())

            non_exec = base / "non-exec"
            non_exec.write_text("", encoding="utf-8")
            non_exec.chmod(0o644)

            clean_env = {
                k: v
                for k, v in os.environ.items()
                if k not in {"FORTRAN_ORM_CDD_C_BIN", "FORTRAN_SERDE_CDD_C_BIN", "CDD_C_BIN"}
            }
            with mock.patch.dict(os.environ, {**clean_env, "CDD_C_BIN": str(non_exec)}, clear=True):
                sib_bin = mono / "cdd-c" / "bin" / "cdd-c"
                sib_bin.parent.mkdir(parents=True)
                sib_bin.write_text("#!/bin/sh\n", encoding="utf-8")
                sib_bin.chmod(0o755)
                self.assertEqual(precommit_tasks.find_cdd_c_binary(mono, proj), sib_bin.resolve())

                sib_bin.unlink()
                with mock.patch("shutil.which", return_value=str(env_bin)):
                    self.assertEqual(precommit_tasks.find_cdd_c_binary(mono, proj), env_bin.resolve())
                with mock.patch("shutil.which", return_value=None):
                    self.assertIsNone(precommit_tasks.find_cdd_c_binary(mono, proj))

    def test_check_markdown_docs_clean_and_errors(self) -> None:
        """`check_markdown_docs` validates anchors, duplicate headings, relative paths, and fences.

        @return None.
        """
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            (root / "exists.md").write_text("# Ok\n", encoding="utf-8")
            (root / "README.md").write_text(
                "# Title\n"
                "## Section\n"
                "## Section\n"
                "```sh\n"
                "[ignored](missing_in_code.md)\n"
                "```\n"
                "[ext](https://example.com) [good](#section-1) [ok](exists.md#top)\n"
                "[bad_anchor](#nope) [bad_path](missing.md)\n"
                "```text\n"
                "unclosed\n",
                encoding="utf-8",
            )
            errs = precommit_tasks.check_markdown_docs(root, ("README.md", "exists.md", "ABSENT.md"))
            self.assertEqual(len(errs), 4)
            self.assertTrue(any("missing required CI & Release workflow badge" in e for e in errs))
            self.assertTrue(any("unclosed fenced code block" in e for e in errs))
            self.assertTrue(any("broken anchor #nope" in e for e in errs))
            self.assertTrue(any("missing path missing.md" in e for e in errs))

            (root / "README.md").write_text(f"# Title\n\n{precommit_tasks.README_CI_BADGE}\n", encoding="utf-8")
            self.assertEqual(
                precommit_tasks.check_markdown_docs(root, ("README.md", "exists.md")),
                [],
            )

    def test_check_python_docstrings_clean_and_gaps(self) -> None:
        """`check_python_docstrings` accepts 100% documented modules and reports every gap type.

        @return None.
        """
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            good = root / "good.py"
            good.write_text(
                '"""\n@file good.py\n@module good\n@brief Good.\n"""\n'
                "class C:\n"
                '    """Class doc."""\n'
                "    def m(self, x, *args, **kwargs):\n"
                '        """Method.\n\n        @param x Val.\n        @param args Rest.\n'
                '        @param kwargs Kw.\n        @return None.\n        """\n'
                "        return None\n"
                "def plain(y):\n"
                '    """Plain function.\n\n    @param y Input.\n    @return Output.\n    """\n'
                "    return y\n",
                encoding="utf-8",
            )
            self.assertEqual(precommit_tasks.check_python_docstrings(root, [good]), [])

            bad = root / "bad.py"
            bad.write_text(
                "class Undoc:\n"
                "    pass\n"
                "def no_doc():\n"
                "    pass\n"
                "def bad_doc(a, *va, **kw):\n"
                '    """Missing tags."""\n'
                "    return a\n",
                encoding="utf-8",
            )
            gaps = precommit_tasks.check_python_docstrings(root, [bad])
            self.assertTrue(any("missing `@file`" in g for g in gaps))
            self.assertTrue(any("class `Undoc` missing docstring" in g for g in gaps))
            self.assertTrue(any("function `no_doc` missing docstring" in g for g in gaps))
            self.assertTrue(any("missing `@param a`" in g for g in gaps))
            self.assertTrue(any("missing `@param va`" in g for g in gaps))
            self.assertTrue(any("missing `@param kw`" in g for g in gaps))
            self.assertTrue(any("missing `@return`" in g for g in gaps))


class TestHygieneAndRepoLint(unittest.TestCase):
    """Verify monorepo hygiene checks, repo linting, and root unit test invocation."""

    def test_check_monorepo_hygiene_detects_all_violation_classes(self) -> None:
        """`check_monorepo_hygiene` catches collisions, broken links, shebangs, markers, JSON/YAML, and diff.

        @return None.
        """
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            (root / "Foo.txt").write_text("<<<<<<< HEAD\n=======\n>>>>>>> x\n", encoding="utf-8")
            (root / "binfile").write_text("echo hi\n", encoding="utf-8")
            (root / "binfile").chmod(stat.S_IRWXU)
            (root / "bad.json").write_text("{bad", encoding="utf-8")
            (root / "good.json").write_text('{"ok": true}\n', encoding="utf-8")
            (root / "bad.yaml").write_text("a: [1, 2\n", encoding="utf-8")
            (root / "good.yml").write_text("ok: true\n", encoding="utf-8")
            (root / "raw.bin").write_bytes(b"\xff\xfe\x00\x01")
            (root / "broken.lnk").symlink_to(root / "does_not_exist")
            (root / "adir").mkdir()

            fake_ls = [
                "Foo.txt",
                "foo.txt",
                "binfile",
                "bad.json",
                "good.json",
                "bad.yaml",
                "good.yml",
                "raw.bin",
                "broken.lnk",
                "adir",
            ]
            bad_diff = subprocess.CompletedProcess(["git", "diff", "--check"], 2, "ws error", "")
            with (
                mock.patch.object(precommit_tasks, "git_tracked_files", return_value=fake_ls),
                mock.patch("subprocess.run", return_value=bad_diff),
            ):
                errs = precommit_tasks.check_monorepo_hygiene(root)

            self.assertTrue(any("case-insensitive filename collision" in e for e in errs))
            self.assertTrue(any("broken symbolic link" in e for e in errs))
            self.assertTrue(any("missing a #! shebang" in e for e in errs))
            self.assertTrue(any("unresolved git merge-conflict marker" in e for e in errs))
            self.assertTrue(any("invalid JSON" in e for e in errs))
            self.assertTrue(any("invalid YAML" in e for e in errs))
            self.assertTrue(any("git diff --check failed" in e for e in errs))

            ok_diff = subprocess.CompletedProcess(["git", "diff", "--check"], 0, "", "")
            with (
                mock.patch.object(
                    precommit_tasks,
                    "git_tracked_files",
                    return_value=["good.json", "good.yml"],
                ),
                mock.patch("subprocess.run", return_value=ok_diff),
            ):
                self.assertEqual(precommit_tasks.check_monorepo_hygiene(root), [])

    def test_run_hygiene_pass_and_fail(self) -> None:
        """`run_hygiene` returns `0` when clean and `1` with stderr output on errors.

        @return None.
        """
        with mock.patch.object(precommit_tasks, "check_monorepo_hygiene", return_value=[]):
            with mock.patch("sys.stdout", new_callable=io.StringIO):
                self.assertEqual(precommit_tasks.run_hygiene(MONOREPO_ROOT), 0)
        with mock.patch.object(precommit_tasks, "check_monorepo_hygiene", return_value=["bad"]):
            with mock.patch("sys.stderr", new_callable=io.StringIO) as err_io:
                self.assertEqual(precommit_tasks.run_hygiene(MONOREPO_ROOT), 1)
            self.assertIn("HYGIENE ERROR: bad", err_io.getvalue())

    def test_git_tracked_files_parses_nul_output(self) -> None:
        """`git_tracked_files` splits NUL-separated `git ls-files` output into sorted paths.

        @return None.
        """
        proc = subprocess.CompletedProcess(["git"], 0, stdout=b"b.txt\x00a.txt\x00a.txt\x00")
        with mock.patch("subprocess.run", return_value=proc):
            self.assertEqual(precommit_tasks.git_tracked_files(MONOREPO_ROOT), ["a.txt", "b.txt"])

    def test_run_lint_repo_all_branches(self) -> None:
        """`run_lint_repo` exercises ruff, shellcheck, yamllint, actionlint, doc gaps, and md errors.

        @return None.
        """
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            (root / "scripts").mkdir()
            (root / "tests").mkdir()
            (root / ".github" / "workflows").mkdir(parents=True)
            (root / ".pre-commit-config.yaml").write_text("repos: []\n", encoding="utf-8")
            (root / ".github" / "workflows" / "ci.yml").write_text("name: CI\n", encoding="utf-8")
            (root / "scripts" / "tool.sh").write_text("#!/bin/sh\necho ok\n", encoding="utf-8")
            (root / "scripts" / "ok.py").write_text('"""\n@file ok.py\n@module ok\n@brief Ok.\n"""\n', encoding="utf-8")
            (root / "README.md").write_text(f"# Ok\n\n{precommit_tasks.README_CI_BADGE}\n", encoding="utf-8")
            empty_root = root / "empty"
            empty_root.mkdir()
            self.assertEqual(precommit_tasks._collect_yaml_configs(empty_root), [])
            self.assertEqual(precommit_tasks._collect_shell_scripts(empty_root), [])
            for sub in precommit_tasks.SUBPROJECTS:
                (root / sub / "scripts").mkdir(parents=True)
                (root / sub / ".pre-commit-config.yaml").write_text("repos: []\n", encoding="utf-8")

            with (
                mock.patch("shutil.which", side_effect=lambda name: f"/usr/bin/{name}"),
                mock.patch.object(precommit_tasks, "_run_checked") as run_mock,
                mock.patch("sys.stdout", new_callable=io.StringIO),
            ):
                self.assertEqual(precommit_tasks.run_lint_repo(root), 0)
                self.assertEqual(run_mock.call_count, 5)

            with (
                mock.patch.object(precommit_tasks, "check_python_docstrings", return_value=["gap"]),
                mock.patch("sys.stderr", new_callable=io.StringIO) as err_io,
            ):
                self.assertEqual(precommit_tasks.run_lint_repo(root), 1)
                self.assertIn("DOC GAP: gap", err_io.getvalue())

            with (
                mock.patch("shutil.which", return_value=None),
                mock.patch.object(precommit_tasks, "check_markdown_docs", return_value=["broken"]),
                mock.patch("sys.stderr", new_callable=io.StringIO) as err_io,
            ):
                self.assertEqual(precommit_tasks.run_lint_repo(root), 1)
                self.assertIn("MARKDOWN ERROR: broken", err_io.getvalue())

    def test_run_test_repo_invokes_unittest_discover(self) -> None:
        """`run_test_repo` delegates to `python -B -m unittest discover`.

        @return None.
        """
        with mock.patch.object(precommit_tasks, "_run_checked") as run_mock:
            self.assertEqual(precommit_tasks.run_test_repo(MONOREPO_ROOT), 0)
            cmd = run_mock.call_args[0][0]
            self.assertIn("unittest", cmd)
            self.assertIn("discover", cmd)


class TestProjectBuildLintTestAndCli(unittest.TestCase):
    """Verify per-project CMake configure/build/lint/test dispatch and CLI argument handling."""

    def test_cmake_configure_args_all_projects_and_error(self) -> None:
        """`cmake_configure_args` builds flags for all C89+Fortran projects and rejects invalid names.

        @return None.
        """
        with tempfile.TemporaryDirectory() as tmp:
            base = pathlib.Path(tmp)
            mono = base / "mono"
            mono.mkdir()
            for dep in (
                "c-orm",
                "cdd-c",
                "c-abstract-http",
                "c-fs",
                "c89stringutils",
                "c-str-span",
                "greatest",
            ):
                (base / dep).mkdir()
                (base / dep / "CMakeLists.txt").write_text("", encoding="utf-8")

            with mock.patch("shutil.which", side_effect=lambda name: f"/usr/bin/{name}"):
                orm_cmd = precommit_tasks.cmake_configure_args(mono, "fortran-orm", mono / "fortran-orm" / "build")
                self.assertIn("-G", orm_cmd)
                self.assertTrue(any(a.startswith("-DFORTRAN_ORM_C_ORM_DIR=") for a in orm_cmd))

                serde_cmd = precommit_tasks.cmake_configure_args(
                    mono, "fortran-serde", mono / "fortran-serde" / "build"
                )
                self.assertTrue(any(a.startswith("-DFORTRAN_SERDE_CDD_C_DIR=") for a in serde_cmd))
                self.assertTrue(any(a.startswith("-DFETCHCONTENT_SOURCE_DIR_CFS=") for a in serde_cmd))

                http_cmd = precommit_tasks.cmake_configure_args(
                    mono,
                    "fortran-abstract-http",
                    mono / "fortran-abstract-http" / "build",
                )
                self.assertTrue(any(a.startswith("-DC_ABSTRACT_HTTP_SOURCE_DIR=") for a in http_cmd))

                with self.assertRaises(ValueError):
                    precommit_tasks.cmake_configure_args(mono, "unknown", mono / "build")

            # Also verify no-ninja and no-sibling fallback branches.
            empty_mono = base / "isolated" / "mono"
            empty_mono.mkdir(parents=True)
            with mock.patch(
                "shutil.which",
                side_effect=lambda name: "/usr/bin/cmake" if name == "cmake" else None,
            ):
                orm_plain = precommit_tasks.cmake_configure_args(empty_mono, "fortran-orm", empty_mono / "b")
                self.assertNotIn("-G", orm_plain)
                serde_plain = precommit_tasks.cmake_configure_args(empty_mono, "fortran-serde", empty_mono / "b")
                self.assertFalse(any("CDD_C_DIR" in a for a in serde_plain))
                http_plain = precommit_tasks.cmake_configure_args(empty_mono, "fortran-abstract-http", empty_mono / "b")
                self.assertFalse(any("C_ABSTRACT_HTTP_SOURCE_DIR" in a for a in http_plain))

    def test_ensure_project_configured_fresh_stale_and_cached(self) -> None:
        """`ensure_project_configured` configures fresh trees, upgrades stale Makefiles caches, and reuses Ninja.

        @return None.
        """
        with tempfile.TemporaryDirectory() as tmp:
            mono = pathlib.Path(tmp)
            proj = mono / "fortran-orm"
            bdir = proj / "build"
            (bdir / "CMakeFiles").mkdir(parents=True)
            cache = bdir / "CMakeCache.txt"
            cache.write_text("CMAKE_GENERATOR:INTERNAL=Unix Makefiles\n", encoding="utf-8")

            with (
                mock.patch("shutil.which", side_effect=lambda name: f"/usr/bin/{name}"),
                mock.patch.object(precommit_tasks, "_run_checked") as run_mock,
            ):
                precommit_tasks.ensure_project_configured(mono, "fortran-orm", bdir)
                self.assertFalse(cache.exists())
                self.assertEqual(run_mock.call_count, 1)

                cache.write_text("CMAKE_GENERATOR:INTERNAL=Ninja\n", encoding="utf-8")
                precommit_tasks.ensure_project_configured(mono, "fortran-orm", bdir)
                self.assertEqual(run_mock.call_count, 1)

    def test_build_lint_test_all_subprojects(self) -> None:
        """`run_project_build`, `run_project_lint`, and `run_project_test` dispatch cleanly for all 4 projects.

        @return None.
        """
        with tempfile.TemporaryDirectory() as tmp:
            mono = pathlib.Path(tmp)
            for sub in precommit_tasks.SUBPROJECTS:
                (mono / sub / "include").mkdir(parents=True)
                (mono / sub / "include" / "a.h").write_text("/* h */\n", encoding="utf-8")
                (mono / sub / "include" / "dir.h").mkdir()

            fake_cdd = mono / "cdd-c" / "bin" / "cdd-c"
            fake_cdd.parent.mkdir(parents=True)
            fake_cdd.write_text("#!/bin/sh\n", encoding="utf-8")
            fake_cdd.chmod(0o755)
            fake_http = mono / "c-abstract-http" / "include" / "c_abstract_http"
            fake_http.mkdir(parents=True)

            with (
                mock.patch("shutil.which", side_effect=lambda name: f"/usr/bin/{name}"),
                mock.patch.object(precommit_tasks, "_run_checked") as run_mock,
            ):
                # cdd-fortran build, lint, test
                self.assertEqual(
                    precommit_tasks.run_project_build(mono, "cdd-fortran", mono / "cdd-fortran" / "b"),
                    0,
                )
                self.assertEqual(
                    precommit_tasks.run_project_lint(mono, "cdd-fortran", mono / "cdd-fortran" / "b"),
                    0,
                )
                self.assertEqual(
                    precommit_tasks.run_project_test(mono, "cdd-fortran", mono / "cdd-fortran" / "b"),
                    0,
                )

                # fortran-orm build, lint (with & without cdd-c), test (uncached -> auto-builds)
                orm_b = mono / "fortran-orm" / "build"
                self.assertEqual(precommit_tasks.run_project_build(mono, "fortran-orm", orm_b), 0)
                self.assertEqual(precommit_tasks.run_project_lint(mono, "fortran-orm", orm_b), 0)
                self.assertEqual(precommit_tasks.run_project_test(mono, "fortran-orm", orm_b), 0)

                # fortran-serde lint & test (with cached build dir)
                serde_b = mono / "fortran-serde" / "build"
                serde_b.mkdir(parents=True)
                (serde_b / "CMakeCache.txt").write_text("CMAKE_GENERATOR:INTERNAL=Ninja\n", encoding="utf-8")
                self.assertEqual(precommit_tasks.run_project_lint(mono, "fortran-serde", serde_b), 0)
                self.assertEqual(precommit_tasks.run_project_test(mono, "fortran-serde", serde_b), 0)

                # fortran-abstract-http lint & test
                http_b = mono / "fortran-abstract-http" / "build"
                http_b.mkdir(parents=True)
                (http_b / "CMakeCache.txt").write_text("CMAKE_GENERATOR:INTERNAL=Ninja\n", encoding="utf-8")
                self.assertEqual(
                    precommit_tasks.run_project_lint(mono, "fortran-abstract-http", http_b),
                    0,
                )
                self.assertEqual(
                    precommit_tasks.run_project_test(mono, "fortran-abstract-http", http_b),
                    0,
                )

                # Skip branches when cdd-c is absent
                with (
                    mock.patch.object(precommit_tasks, "find_cdd_c_binary", return_value=None),
                    mock.patch("sys.stdout", new_callable=io.StringIO) as out_io,
                ):
                    self.assertEqual(precommit_tasks.run_project_lint(mono, "fortran-orm", orm_b), 0)
                    self.assertEqual(
                        precommit_tasks.run_project_lint(mono, "fortran-serde", serde_b),
                        0,
                    )
                    self.assertEqual(
                        precommit_tasks.run_project_lint(mono, "fortran-abstract-http", http_b),
                        0,
                    )
                    self.assertIn("[SKIP] fortran-orm", out_io.getvalue())
                    self.assertIn("[SKIP] fortran-serde", out_io.getvalue())
                    self.assertIn("[SKIP] fortran-abstract-http", out_io.getvalue())

                self.assertGreater(run_mock.call_count, 20)

    def test_run_checked_delegates_to_subprocess(self) -> None:
        """`_run_checked` invokes `subprocess.run(..., check=True)`.

        @return None.
        """
        with mock.patch("subprocess.run") as sub_mock:
            precommit_tasks._run_checked(["echo", "ok"], MONOREPO_ROOT)
            sub_mock.assert_called_once_with(["echo", "ok"], cwd=str(MONOREPO_ROOT), env=None, check=True)

    def test_cli_parse_args_and_main_dispatch(self) -> None:
        """`parse_args` and `main` route all tasks and handle failures cleanly.

        @return None.
        """
        with mock.patch("sys.stderr", new_callable=io.StringIO):
            with self.assertRaises(SystemExit):
                precommit_tasks.parse_args(["build"])

        with mock.patch.object(precommit_tasks, "run_hygiene", return_value=0):
            self.assertEqual(precommit_tasks.main(["hygiene"]), 0)
        with mock.patch.object(precommit_tasks, "run_lint_repo", return_value=0):
            self.assertEqual(precommit_tasks.main(["lint-repo"]), 0)
        with mock.patch.object(precommit_tasks, "run_test_repo", return_value=0):
            self.assertEqual(precommit_tasks.main(["test-repo"]), 0)
        with mock.patch.object(precommit_tasks, "run_project_build", return_value=0):
            self.assertEqual(precommit_tasks.main(["build", "--project", "cdd-fortran"]), 0)
        with mock.patch.object(precommit_tasks, "run_project_lint", return_value=0):
            self.assertEqual(precommit_tasks.main(["lint", "--project", "fortran-orm"]), 0)
        with mock.patch.object(precommit_tasks, "run_project_test", return_value=0):
            self.assertEqual(
                precommit_tasks.main(["test", "--project", "fortran-serde", "--build-dir", "/tmp/b"]),
                0,
            )

        with (
            mock.patch.object(precommit_tasks, "run_project_build", side_effect=RuntimeError("boom")),
            mock.patch("sys.stderr", new_callable=io.StringIO) as err_io,
        ):
            self.assertEqual(precommit_tasks.main(["build", "--project", "cdd-fortran"]), 1)
            self.assertIn("PRE-COMMIT BUILD FAILED: boom", err_io.getvalue())

        import runpy

        with (
            mock.patch.object(sys, "argv", ["precommit_tasks.py", "test-repo"]),
            mock.patch("subprocess.run"),
        ):
            with self.assertRaises(SystemExit) as ctx:
                runpy.run_path(
                    str(MONOREPO_ROOT / "scripts" / "precommit_tasks.py"),
                    run_name="__main__",
                )
            self.assertEqual(ctx.exception.code, 0)


if __name__ == "__main__":
    unittest.main()
