#!/usr/bin/env python3
"""Hermetic PyPI `pre-commit` task runner for the `fortran-ecosystem` monorepo.

@file precommit_tasks.py
@module fortran_ecosystem_precommit
@brief Orchestrates hygiene, build, lint, and test hooks across
`cdd-fortran`, `fortran-orm`, `fortran-serde`, and `fortran-abstract-http`.
"""

from __future__ import annotations

import argparse
import ast
import json
import os
import pathlib
import py_compile
import re
import shutil
import subprocess
import sys
import tempfile

SUBPROJECTS = (
    "cdd-fortran",
    "fortran-orm",
    "fortran-serde",
    "fortran-abstract-http",
)
ROOT_MARKDOWN_FILES = ("README.md", "ARCHITECTURE.md", "USAGE.md")
README_CI_BADGE = (
    "[![CI & Release](https://github.com/SamuelMarks/fortran-ecosystem/actions/workflows/ci.yml/badge.svg)]"
    "(https://github.com/SamuelMarks/fortran-ecosystem/actions/workflows/ci.yml)"
)
NUL = chr(0)
CONFLICT_MARKERS = ("<" * 7 + " ", "=" * 7, ">" * 7 + " ")


def _import_yaml() -> object | None:
    """Import PyYAML lazily when installed in the active Python environment.

    @return Imported `yaml` module, or `None` if PyYAML is unavailable.
    """
    try:
        import yaml  # type: ignore[import-untyped]
    except ImportError:
        return None
    return yaml


def _run_checked(cmd: list[str], cwd: pathlib.Path, env: dict[str, str] | None = None) -> None:
    """Execute a subprocess command and raise `CalledProcessError` on failure.

    @param cmd Command argv sequence to execute.
    @param cwd Working directory for the subprocess.
    @param env Optional environment dictionary override.
    @return None.
    """
    subprocess.run(cmd, cwd=str(cwd), env=env, check=True)


def _require_tool(name: str) -> str:
    """Locate a mandatory CLI tool on `PATH` or raise `RuntimeError`.

    @param name Executable name to look up via `shutil.which`.
    @return Resolved absolute path to the executable.
    """
    resolved = shutil.which(name)
    if not resolved:
        msg = f"Required executable '{name}' not found on PATH."
        raise RuntimeError(msg)
    return resolved


def find_sibling_repo(
    monorepo_root: pathlib.Path,
    name: str,
    marker: str = "CMakeLists.txt",
) -> pathlib.Path | None:
    """Locate an upstream C89 sibling repository in CI or local checkout layouts.

    @param monorepo_root Root directory of `fortran-ecosystem`.
    @param name Sibling repository directory name (e.g. `c-orm`, `cdd-c`).
    @param marker Relative file or directory inside the sibling used to validate it.
    @return Resolved sibling `Path` if found, otherwise `None`.
    """
    for base in (monorepo_root, monorepo_root.parent):
        candidate = base / name
        if (candidate / marker).exists():
            return candidate.resolve()
    return None


def find_cdd_c_binary(monorepo_root: pathlib.Path, project_dir: pathlib.Path) -> pathlib.Path | None:
    """Locate an executable `cdd-c` CLI binary across env vars, siblings, build trees, and `PATH`.

    @param monorepo_root Root directory of `fortran-ecosystem`.
    @param project_dir Active subproject directory.
    @return Resolved path to the `cdd-c` executable, or `None` when unavailable.
    """
    for env_var in ("FORTRAN_ORM_CDD_C_BIN", "FORTRAN_SERDE_CDD_C_BIN", "CDD_C_BIN"):
        raw = os.environ.get(env_var, "").strip()
        if raw:
            cand = pathlib.Path(raw)
            if cand.is_file() and os.access(cand, os.X_OK):
                return cand.resolve()

    candidates = [
        monorepo_root / "cdd-c" / "bin" / "cdd-c",
        monorepo_root.parent / "cdd-c" / "bin" / "cdd-c",
        project_dir / "build" / "bin" / "cdd-c",
        project_dir / "build" / "_deps" / "cdd_c-build" / "bin" / "cdd-c",
        project_dir / "build" / "cdd-c",
        project_dir / "build-cov" / "bin" / "cdd-c",
    ]
    for cand in candidates:
        if cand.is_file() and os.access(cand, os.X_OK):
            return cand.resolve()

    from_path = shutil.which("cdd-c")
    return pathlib.Path(from_path).resolve() if from_path else None


def git_tracked_files(repo_root: pathlib.Path) -> list[str]:
    """List tracked and non-ignored repository file paths relative to `repo_root`.

    @param repo_root Repository root directory.
    @return Sorted list of unique POSIX-style relative file paths.
    """
    proc = subprocess.run(
        ["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard"],
        cwd=str(repo_root),
        check=True,
        capture_output=True,
    )
    return sorted({entry for entry in proc.stdout.decode("utf-8").split(NUL) if entry})


def _gh_slug(text: str) -> str:
    """Compute a GitHub-compatible Markdown heading anchor slug.

    @param text Raw Markdown heading text without leading `#` characters.
    @return Lowercase hyphenated heading anchor identifier.
    """
    cleaned = re.sub(r"`", "", text.strip())
    cleaned = re.sub(r"\[([^\]]+)\]\([^\)]+\)", r"\1", cleaned).lower()
    cleaned = re.sub(r"[^\w\s-]", "", cleaned)
    return re.sub(r"\s", "-", cleaned)


def check_markdown_docs(
    repo_root: pathlib.Path,
    files: tuple[str, ...] = ROOT_MARKDOWN_FILES,
) -> list[str]:
    """Verify Markdown links, `#anchor` targets, required CI badge, and code fences.

    @param repo_root Repository root directory.
    @param files Tuple of Markdown filenames relative to `repo_root`.
    @return List of human-readable diagnostic error strings (empty when clean).
    """
    errors: list[str] = []
    for fname in files:
        fpath = repo_root / fname
        if not fpath.is_file():
            continue
        text = fpath.read_text(encoding="utf-8")
        if fname == "README.md" and README_CI_BADGE not in text:
            errors.append("README.md: missing required CI & Release workflow badge")
        lines = text.splitlines()
        slugs: set[str] = set()
        counts: dict[str, int] = {}
        in_code = False
        for line in lines:
            if line.strip().startswith("```"):
                in_code = not in_code
                continue
            if not in_code:
                heading = re.match(r"^#{1,6}\s+(.+)$", line)
                if heading:
                    base = _gh_slug(heading.group(1))
                    cnt = counts.get(base, 0)
                    slugs.add(base if cnt == 0 else f"{base}-{cnt}")
                    counts[base] = cnt + 1
        if in_code:
            errors.append(f"{fname}: unclosed fenced code block")

        in_code = False
        for idx, line in enumerate(lines, 1):
            if line.strip().startswith("```"):
                in_code = not in_code
                continue
            if in_code:
                continue
            for match in re.finditer(r"!?\[([^\]]*)\]\(([^)]+)\)", line):
                target = match.group(2).strip()
                if target.startswith(("http://", "https://", "mailto:")):
                    continue
                if target.startswith("#"):
                    if target[1:] not in slugs:
                        errors.append(f"{fname}:{idx}: broken anchor {target}")
                else:
                    path_part = target.partition("#")[0]
                    if not (repo_root / path_part).exists():
                        errors.append(f"{fname}:{idx}: missing path {target}")
    return errors


def check_python_docstrings(repo_root: pathlib.Path, paths: list[pathlib.Path]) -> list[str]:
    """Audit 100% Python module, class, function, `@param`, and `@return` docstring coverage.

    @param repo_root Repository root directory for relative diagnostic formatting.
    @param paths List of Python source file paths to audit.
    @return List of documentation gap strings (empty when 100% documented).
    """
    gaps: list[str] = []
    for py_path in paths:
        rel = py_path.resolve().relative_to(repo_root.resolve()).as_posix()
        mod = ast.parse(py_path.read_text(encoding="utf-8"), filename=rel)
        mod_doc = ast.get_docstring(mod) or ""
        for tag in ("@file", "@module", "@brief"):
            if tag not in mod_doc:
                gaps.append(f"{rel}:1: module docstring missing `{tag}`")
        for node in ast.walk(mod):
            if isinstance(node, ast.ClassDef):
                if not (ast.get_docstring(node) or "").strip():
                    gaps.append(f"{rel}:{node.lineno}: class `{node.name}` missing docstring")
            elif isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)):
                fdoc = ast.get_docstring(node) or ""
                if not fdoc.strip():
                    gaps.append(f"{rel}:{node.lineno}: function `{node.name}` missing docstring")
                    continue
                all_args = list(node.args.posonlyargs) + list(node.args.args) + list(node.args.kwonlyargs)
                if node.args.vararg:
                    all_args.append(node.args.vararg)
                if node.args.kwarg:
                    all_args.append(node.args.kwarg)
                for arg in all_args:
                    if arg.arg in ("self", "cls"):
                        continue
                    if not re.search(r"@param(?:\[[^\]]*\])?\s+" + re.escape(arg.arg) + r"\b", fdoc):
                        gaps.append(f"{rel}:{node.lineno}: `{node.name}` missing `@param {arg.arg}`")
                if "@return" not in fdoc:
                    gaps.append(f"{rel}:{node.lineno}: `{node.name}` missing `@return`")
    return gaps


def check_monorepo_hygiene(repo_root: pathlib.Path) -> list[str]:
    """Verify merge conflicts, case collisions, symlinks, shebangs, JSON/YAML, and git whitespace.

    @param repo_root Repository root directory.
    @return List of hygiene error messages (empty when clean).
    """
    errors: list[str] = []
    yaml_mod = _import_yaml()
    seen_lower: dict[str, str] = {}

    for rel in git_tracked_files(repo_root):
        low = rel.lower()
        if low in seen_lower and seen_lower[low] != rel:
            errors.append(f"{rel}: case-insensitive filename collision with {seen_lower[low]}")
        else:
            seen_lower[low] = rel

        path = repo_root / rel
        if path.is_symlink() and not path.exists():
            errors.append(f"{rel}: broken symbolic link")
            continue
        if not path.is_file():
            continue

        raw = path.read_bytes()
        is_exec = os.name != "nt" and bool(path.stat().st_mode & 0o111)
        if is_exec and not raw.startswith(b"#!"):
            errors.append(f"{rel}: executable file is missing a #! shebang")

        try:
            text = raw.decode("utf-8")
        except UnicodeDecodeError:
            continue

        for lineno, line in enumerate(text.splitlines(), 1):
            if (
                line.startswith(CONFLICT_MARKERS[0])
                or line == CONFLICT_MARKERS[1]
                or line.startswith(CONFLICT_MARKERS[2])
            ):
                errors.append(f"{rel}:{lineno}: unresolved git merge-conflict marker")

        ext = path.suffix.lower()
        if ext == ".json":
            try:
                json.loads(text)
            except json.JSONDecodeError as exc:
                errors.append(f"{rel}: invalid JSON ({exc})")
        elif ext in {".yml", ".yaml"} and yaml_mod is not None:
            try:
                yaml_mod.safe_load(text)  # type: ignore[attr-defined]
            except Exception as exc:  # noqa: BLE001
                errors.append(f"{rel}: invalid YAML ({exc})")

    for diff_cmd in (
        ["git", "diff", "--check"],
        ["git", "diff", "--cached", "--check"],
    ):
        proc = subprocess.run(diff_cmd, cwd=str(repo_root), check=False, capture_output=True, text=True)
        if proc.returncode != 0:
            detail = (proc.stdout + "\n" + proc.stderr).strip()
            errors.append(f"{' '.join(diff_cmd)} failed: {detail}")

    return errors


def _collect_yaml_configs(repo_root: pathlib.Path) -> list[pathlib.Path]:
    """Collect root and subproject pre-commit YAML configs plus root GitHub Actions workflows.

    @param repo_root Repository root directory.
    @return Sorted list of existing YAML config file paths.
    """
    targets: list[pathlib.Path] = []
    root_cfg = repo_root / ".pre-commit-config.yaml"
    if root_cfg.is_file():
        targets.append(root_cfg)
    for sub in SUBPROJECTS:
        sub_cfg = repo_root / sub / ".pre-commit-config.yaml"
        if sub_cfg.is_file():
            targets.append(sub_cfg)
    wf_dir = repo_root / ".github" / "workflows"
    if wf_dir.is_dir():
        targets.extend(sorted(wf_dir.glob("*.yml")))
        targets.extend(sorted(wf_dir.glob("*.yaml")))
    return targets


def _collect_shell_scripts(repo_root: pathlib.Path) -> list[pathlib.Path]:
    """Collect POSIX/Bash shell scripts under root and subproject `scripts/` directories.

    @param repo_root Repository root directory.
    @return Sorted list of existing `.sh` script paths.
    """
    scripts: list[pathlib.Path] = []
    for base in (repo_root, *(repo_root / sub for sub in SUBPROJECTS)):
        sdir = base / "scripts"
        if sdir.is_dir():
            scripts.extend(sorted(sdir.glob("*.sh")))
    return scripts


def run_hygiene(repo_root: pathlib.Path) -> int:
    """Execute monorepo hygiene verification and print diagnostics on error.

    @param repo_root Repository root directory.
    @return `0` on success, `1` when any hygiene violation is detected.
    """
    errors = check_monorepo_hygiene(repo_root)
    if errors:
        for err in errors:
            print(f"HYGIENE ERROR: {err}", file=sys.stderr)
        return 1
    print("[OK] Monorepo hygiene checks passed.")
    return 0


def run_lint_repo(repo_root: pathlib.Path) -> int:
    """Lint root Python scripts, shell scripts, YAML/Actions configs, and Markdown docs.

    @param repo_root Repository root directory.
    @return `0` on success, `1` when any lint error is detected.
    """
    py_files = sorted((repo_root / "scripts").glob("*.py")) + sorted((repo_root / "tests").glob("*.py"))
    with tempfile.TemporaryDirectory() as pyc_tmp:
        for idx, py_file in enumerate(py_files):
            py_compile.compile(
                str(py_file),
                cfile=str(pathlib.Path(pyc_tmp) / f"chk_{idx}.pyc"),
                doraise=True,
            )

    doc_gaps = check_python_docstrings(repo_root, py_files)
    if doc_gaps:
        for gap in doc_gaps:
            print(f"DOC GAP: {gap}", file=sys.stderr)
        return 1

    ruff_bin = shutil.which("ruff")
    if ruff_bin and py_files:
        py_args = [str(p) for p in py_files]
        _run_checked(
            [
                ruff_bin,
                "format",
                "--no-cache",
                "--check",
                "--line-length",
                "120",
                *py_args,
            ],
            repo_root,
        )
        _run_checked(
            [
                ruff_bin,
                "check",
                "--no-cache",
                "--select",
                "E,F,W,I,B,UP,D",
                "--ignore",
                "D203,D213",
                "--line-length",
                "120",
                *py_args,
            ],
            repo_root,
        )

    shellcheck_bin = shutil.which("shellcheck")
    sh_files = _collect_shell_scripts(repo_root)
    if shellcheck_bin and sh_files:
        _run_checked(
            [
                shellcheck_bin,
                "--severity=warning",
                "-e",
                "SC2115",
                *(str(p) for p in sh_files),
            ],
            repo_root,
        )

    yamllint_bin = shutil.which("yamllint")
    yaml_files = _collect_yaml_configs(repo_root)
    if yamllint_bin and yaml_files:
        _run_checked(
            [
                yamllint_bin,
                "-d",
                "{extends: default, rules: {document-start: disable, line-length: disable, "
                "truthy: {check-keys: false}}}",
                *(str(p) for p in yaml_files),
            ],
            repo_root,
        )

    actionlint_bin = shutil.which("actionlint")
    wf_files = sorted((repo_root / ".github" / "workflows").glob("*.yml"))
    if actionlint_bin and wf_files:
        _run_checked([actionlint_bin, *(str(p) for p in wf_files)], repo_root)

    md_errors = check_markdown_docs(repo_root)
    if md_errors:
        for err in md_errors:
            print(f"MARKDOWN ERROR: {err}", file=sys.stderr)
        return 1

    print("[OK] Monorepo lint checks passed.")
    return 0


def run_test_repo(repo_root: pathlib.Path) -> int:
    """Execute root monorepo pre-commit automation unit tests.

    @param repo_root Repository root directory.
    @return `0` when all root unit tests pass.
    """
    _run_checked(
        [
            sys.executable,
            "-B",
            "-m",
            "unittest",
            "discover",
            "-s",
            "tests",
            "-p",
            "test_*.py",
            "-v",
        ],
        repo_root,
    )
    return 0


def cmake_configure_args(
    monorepo_root: pathlib.Path,
    project: str,
    build_dir: pathlib.Path,
) -> list[str]:
    """Construct the CMake configure argv for a C89+Fortran subproject with sibling auto-wiring.

    @param monorepo_root Root directory of `fortran-ecosystem`.
    @param project Subproject name (`fortran-orm`, `fortran-serde`, or `fortran-abstract-http`).
    @param build_dir CMake binary build directory inside the subproject.
    @return Full CMake command-line argument list.
    """
    cmake_bin = _require_tool("cmake")
    project_dir = monorepo_root / project
    cmd = [cmake_bin, "-S", str(project_dir), "-B", str(build_dir)]
    if shutil.which("ninja"):
        cmd.extend(["-G", "Ninja"])

    if project == "fortran-orm":
        cmd.extend(
            [
                "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
                "-DFORTRAN_ORM_BUILD_TESTS=ON",
                "-DFORTRAN_ORM_BUILD_EXAMPLES=ON",
            ]
        )
        c_orm_dir = find_sibling_repo(monorepo_root, "c-orm")
        if c_orm_dir is not None:
            cmd.append(f"-DFORTRAN_ORM_C_ORM_DIR={c_orm_dir}")
    elif project == "fortran-serde":
        cmd.extend(["-DFORTRAN_SERDE_BUILD_TESTS=ON", "-DFORTRAN_SERDE_BUILD_EXAMPLES=ON"])
        for var_name, repo_name in (
            ("FORTRAN_SERDE_CDD_C_DIR", "cdd-c"),
            ("FORTRAN_SERDE_C_ORM_DIR", "c-orm"),
            ("FETCHCONTENT_SOURCE_DIR_CFS", "c-fs"),
            ("FETCHCONTENT_SOURCE_DIR_C89STRINGUTILS", "c89stringutils"),
            ("FETCHCONTENT_SOURCE_DIR_C_STR_SPAN", "c-str-span"),
            ("FETCHCONTENT_SOURCE_DIR_GREATEST", "greatest"),
        ):
            sib = find_sibling_repo(monorepo_root, repo_name)
            if sib is not None:
                cmd.append(f"-D{var_name}={sib}")
    elif project == "fortran-abstract-http":
        cmd.extend(
            [
                "-DCMAKE_BUILD_TYPE=RelWithDebInfo",
                "-DBUILD_TESTING=ON",
                "-DFAH_BUILD_TESTING=ON",
            ]
        )
        c_http_dir = find_sibling_repo(monorepo_root, "c-abstract-http")
        if c_http_dir is not None:
            cmd.append(f"-DC_ABSTRACT_HTTP_SOURCE_DIR={c_http_dir}")
    else:
        msg = f"Unsupported CMake configure project: {project}"
        raise ValueError(msg)
    return cmd


def ensure_project_configured(
    monorepo_root: pathlib.Path,
    project: str,
    build_dir: pathlib.Path,
) -> None:
    """Ensure `build_dir` is configured with CMake for `project`, upgrading stale generators cleanly.

    @param monorepo_root Root directory of `fortran-ecosystem`.
    @param project Subproject name (`fortran-orm`, `fortran-serde`, or `fortran-abstract-http`).
    @param build_dir CMake binary build directory inside the subproject.
    @return None.
    """
    cache_file = build_dir / "CMakeCache.txt"
    want_ninja = shutil.which("ninja") is not None
    needs_configure = not cache_file.is_file()
    if cache_file.is_file():
        cache_txt = cache_file.read_text(encoding="utf-8", errors="replace")
        if want_ninja and "CMAKE_GENERATOR:INTERNAL=Ninja" not in cache_txt:
            cache_file.unlink()
            shutil.rmtree(build_dir / "CMakeFiles", ignore_errors=True)
            needs_configure = True
    if needs_configure:
        _run_checked(
            cmake_configure_args(monorepo_root, project, build_dir),
            monorepo_root / project,
        )


def run_project_build(
    monorepo_root: pathlib.Path,
    project: str,
    build_dir: pathlib.Path,
) -> int:
    """Configure and compile all libraries, binaries, tests, and examples for `project`.

    @param monorepo_root Root directory of `fortran-ecosystem`.
    @param project Subproject identifier in `SUBPROJECTS`.
    @param build_dir Build directory for the subproject.
    @return `0` on successful build.
    """
    project_dir = monorepo_root / project
    if project == "cdd-fortran":
        _run_checked(
            [
                sys.executable,
                "-B",
                "scripts/precommit_tasks.py",
                "build",
                "--build-dir",
                str(build_dir),
            ],
            project_dir,
        )
        return 0

    ensure_project_configured(monorepo_root, project, build_dir)
    cmake_bin = _require_tool("cmake")
    _run_checked([cmake_bin, "--build", str(build_dir), "--parallel"], project_dir)
    return 0


def _collect_c_files(project_dir: pathlib.Path, patterns: tuple[str, ...]) -> list[str]:
    """Expand sorted relative glob patterns to existing C header/source file paths.

    @param project_dir Subproject root directory.
    @param patterns Tuple of glob patterns relative to `project_dir`.
    @return Sorted list of matching POSIX file path strings relative to `project_dir`.
    """
    matched: set[str] = set()
    for pat in patterns:
        for path in project_dir.glob(pat):
            if path.is_file():
                matched.add(path.relative_to(project_dir).as_posix())
    return sorted(matched)


def _lint_fortran_orm(monorepo_root: pathlib.Path, project_dir: pathlib.Path) -> None:
    """Run all `fortran-orm` formatting, static analysis, AST, 12-era, doc, and FFI checks.

    @param monorepo_root Root directory of `fortran-ecosystem`.
    @param project_dir Path to `fortran-orm/`.
    @return None.
    """
    cf_bin = _require_tool("clang-format")
    cpp_bin = _require_tool("cppcheck")
    c_files = _collect_c_files(project_dir, ("include/*.h", "src/*.h", "src/*.c", "tests/c/*.c", "tests/c/*.h"))
    _run_checked([cf_bin, "--dry-run", "--Werror", *c_files], project_dir)
    _run_checked(
        [
            cpp_bin,
            "--enable=warning,style,performance,portability",
            "--error-exitcode=1",
            "--inline-suppr",
            "--suppress=missingIncludeSystem",
            "-Iinclude",
            "-Isrc",
            "include",
            "src",
        ],
        project_dir,
    )
    _run_checked([sys.executable, "-B", "scripts/generate_undercovered.py", "--doc"], project_dir)
    _run_checked([sys.executable, "-B", "scripts/check_enum_returns_clang.py"], project_dir)
    _run_checked([sys.executable, "-B", "scripts/check_fortran_era_compliance.py"], project_dir)

    cdd_bin = find_cdd_c_binary(monorepo_root, project_dir)
    if cdd_bin is not None:
        env = dict(os.environ, FORTRAN_ORM_CDD_C_BIN=str(cdd_bin))
        _run_checked(["bash", "scripts/generate_bindings.sh", "--check"], project_dir, env=env)
    else:
        print("[SKIP] fortran-orm FFI drift check: cdd-c binary not found.")


def _lint_fortran_serde(monorepo_root: pathlib.Path, project_dir: pathlib.Path) -> None:
    """Run all `fortran-serde` formatting, static analysis, panic, AST, 12-era, doc, and FFI checks.

    @param monorepo_root Root directory of `fortran-ecosystem`.
    @param project_dir Path to `fortran-serde/`.
    @return None.
    """
    cf_bin = _require_tool("clang-format")
    cpp_bin = _require_tool("cppcheck")
    c_files = _collect_c_files(project_dir, ("include/*.h", "src/*.h", "src/*.c", "tests/c/*.c"))
    _run_checked([cf_bin, "--dry-run", "--Werror", *c_files], project_dir)
    _run_checked(
        [
            cpp_bin,
            "--error-exitcode=1",
            "--enable=warning,performance,portability",
            "--std=c89",
            "--inline-suppr",
            "-Iinclude",
            "-Isrc",
            "src",
        ],
        project_dir,
    )
    _run_checked([sys.executable, "-B", "scripts/generate_undercovered.py", "--doc"], project_dir)
    _run_checked([sys.executable, "-B", "scripts/check_fortran_era_compliance.py"], project_dir)
    _run_checked([sys.executable, "-B", "scripts/check_no_panics.py"], project_dir)
    _run_checked([sys.executable, "-B", "scripts/check_enum_returns_clang.py"], project_dir)

    cdd_bin = find_cdd_c_binary(monorepo_root, project_dir)
    if cdd_bin is not None:
        env = dict(os.environ, FORTRAN_SERDE_CDD_C_BIN=str(cdd_bin))
        _run_checked(["bash", "scripts/generate_bindings.sh", "--check"], project_dir, env=env)
    else:
        print("[SKIP] fortran-serde FFI drift check: cdd-c binary not found.")


def _lint_fortran_abstract_http(monorepo_root: pathlib.Path, project_dir: pathlib.Path) -> None:
    """Run all `fortran-abstract-http` formatting, 12-era, F-III, doc, panic, and FFI checks.

    @param monorepo_root Root directory of `fortran-ecosystem`.
    @param project_dir Path to `fortran-abstract-http/`.
    @return None.
    """
    cf_bin = _require_tool("clang-format")
    dox_bin = _require_tool("doxygen")
    c_files = _collect_c_files(
        project_dir,
        (
            "include/*.h",
            "include/*.c",
            "src/*.h",
            "src/*.c",
            "src/*/*.h",
            "src/*/*.c",
            "tests/*.h",
            "tests/*.c",
            "tests/*/*.h",
            "tests/*/*.c",
            "generated/*.h",
            "generated/*.c",
        ),
    )
    _run_checked([cf_bin, "--dry-run", "--Werror", "--style=LLVM", *c_files], project_dir)
    _run_checked([sys.executable, "-B", "tools/fah_dialect_lint.py", "--check-all"], project_dir)
    _run_checked(
        [
            sys.executable,
            "-B",
            "tools/fah_f3_preproc.py",
            "--check",
            "src/legacy/fah_f60.f",
        ],
        project_dir,
    )
    (project_dir / "docs" / "doxygen").mkdir(parents=True, exist_ok=True)
    _run_checked([dox_bin, "Doxyfile"], project_dir)
    _run_checked([sys.executable, "-B", "tools/fah_doc_check.py", "--check-all"], project_dir)
    _run_checked([sys.executable, "-B", "tools/fah_lint.py", "--check-all"], project_dir)

    cdd_bin = find_cdd_c_binary(monorepo_root, project_dir)
    c_http_dir = find_sibling_repo(monorepo_root, "c-abstract-http", "include/c_abstract_http")
    if cdd_bin is not None and c_http_dir is not None:
        env = dict(os.environ, CDD_C_BIN=str(cdd_bin), C_ABSTRACT_HTTP_DIR=str(c_http_dir))
        _run_checked(["sh", "scripts/regen-ffi.sh", "--check"], project_dir, env=env)
    else:
        print("[SKIP] fortran-abstract-http FFI drift check: cdd-c or c-abstract-http not found.")


def run_project_lint(
    monorepo_root: pathlib.Path,
    project: str,
    build_dir: pathlib.Path,
) -> int:
    """Execute the full static analysis, formatting, doc, and FFI drift lint suite for `project`.

    @param monorepo_root Root directory of `fortran-ecosystem`.
    @param project Subproject identifier in `SUBPROJECTS`.
    @param build_dir Build directory for the subproject.
    @return `0` on full lint compliance.
    """
    project_dir = monorepo_root / project
    if project == "cdd-fortran":
        _run_checked([sys.executable, "-B", "scripts/precommit_tasks.py", "hygiene"], project_dir)
        _run_checked([sys.executable, "-B", "scripts/format_code.py", "--check"], project_dir)
        _run_checked(
            [
                sys.executable,
                "-B",
                "scripts/precommit_tasks.py",
                "lint",
                "--build-dir",
                str(build_dir),
            ],
            project_dir,
        )
    elif project == "fortran-orm":
        _lint_fortran_orm(monorepo_root, project_dir)
    elif project == "fortran-serde":
        _lint_fortran_serde(monorepo_root, project_dir)
    else:
        _lint_fortran_abstract_http(monorepo_root, project_dir)
    return 0


def run_project_test(
    monorepo_root: pathlib.Path,
    project: str,
    build_dir: pathlib.Path,
) -> int:
    """Ensure `project` is built and execute its complete `CTest` test suite.

    @param monorepo_root Root directory of `fortran-ecosystem`.
    @param project Subproject identifier in `SUBPROJECTS`.
    @param build_dir Build directory for the subproject.
    @return `0` when all CTest suites pass.
    """
    project_dir = monorepo_root / project
    if project == "cdd-fortran":
        _run_checked(
            [
                sys.executable,
                "-B",
                "scripts/precommit_tasks.py",
                "test",
                "--build-dir",
                str(build_dir),
            ],
            project_dir,
        )
        return 0

    if not (build_dir / "CMakeCache.txt").is_file():
        run_project_build(monorepo_root, project, build_dir)

    ctest_bin = _require_tool("ctest")
    cmd = [ctest_bin, "--test-dir", str(build_dir), "--output-on-failure"]
    if project in {"fortran-orm", "fortran-serde"}:
        cmd.append("-j4")
    _run_checked(cmd, project_dir)
    return 0


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    """Parse command-line options for the monorepo pre-commit task runner.

    @param argv Optional argument list (defaults to `sys.argv[1:]`).
    @return Parsed `argparse.Namespace`.
    """
    parser = argparse.ArgumentParser(
        description="Execute fortran-ecosystem pre-commit hygiene, build, lint, and test hooks."
    )
    parser.add_argument(
        "task",
        choices=("hygiene", "lint-repo", "test-repo", "build", "lint", "test"),
        help="Hook task to execute.",
    )
    parser.add_argument(
        "--project",
        choices=SUBPROJECTS,
        help="Target subproject for build/lint/test tasks.",
    )
    parser.add_argument(
        "--root",
        type=pathlib.Path,
        default=pathlib.Path(__file__).resolve().parent.parent,
        help="Monorepo root directory.",
    )
    parser.add_argument(
        "--build-dir",
        type=pathlib.Path,
        default=pathlib.Path("build"),
        help="CMake build directory (relative to subproject or absolute).",
    )
    args = parser.parse_args(argv)
    if args.task in {"build", "lint", "test"} and not args.project:
        parser.error(f"--project is required for task '{args.task}'")
    return args


def main(argv: list[str] | None = None) -> int:
    """CLI entry point dispatching monorepo pre-commit tasks.

    @param argv Optional argument list (defaults to `sys.argv[1:]`).
    @return Process exit status (`0` on success, `1` on failure).
    """
    args = parse_args(argv)
    repo_root = args.root.resolve()
    try:
        if args.task == "hygiene":
            return run_hygiene(repo_root)
        if args.task == "lint-repo":
            return run_lint_repo(repo_root)
        if args.task == "test-repo":
            return run_test_repo(repo_root)

        project_dir = repo_root / args.project
        build_dir = args.build_dir if args.build_dir.is_absolute() else (project_dir / args.build_dir)
        if args.task == "build":
            return run_project_build(repo_root, args.project, build_dir)
        if args.task == "lint":
            return run_project_lint(repo_root, args.project, build_dir)
        return run_project_test(repo_root, args.project, build_dir)
    except (
        RuntimeError,
        ValueError,
        subprocess.CalledProcessError,
        py_compile.PyCompileError,
    ) as exc:
        print(f"PRE-COMMIT {args.task.upper()} FAILED: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
