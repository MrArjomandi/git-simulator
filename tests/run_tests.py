#!/usr/bin/env python3
"""Dependency-free integration tests for the C++11 Git simulator."""

from __future__ import annotations

import argparse
import pathlib
import subprocess
import sys
import tempfile
from typing import List, Optional, Tuple

ROOT = pathlib.Path(__file__).resolve().parents[1]
SOURCE = ROOT / "main.cpp"


def base_commands() -> List[str]:
    return [
        'git config user.name "Test User"',
        'git config user.email "test@example.com"',
    ]


def case(name: str, commands: List[str], must_contain: List[str], must_not_contain: Optional[List[str]] = None) -> Tuple[str, str]:
    script = "\n".join(commands + ["exit", ""])
    return name, script + "\0" + "\n".join(must_contain) + "\0" + "\n".join(must_not_contain or [])


def build_cases() -> List[Tuple[str, str]]:
    cases: List[Tuple[str, str]] = []

    cases.append(case(
        "phase1_basic_commit_status_and_log",
        base_commands() + [
            "git init", 'echo "first" > a.txt', "git add a.txt",
            'git commit -m "first commit"', 'echo "second" >> a.txt',
            "git status", "git add a.txt", 'git commit -m "second commit"', "git log", "git status",
        ],
        ["[main 1] first commit", "[main 2] second commit", "commit 2", "commit 1", "nothing to commit, working tree clean"],
    ))

    cases.append(case(
        "git_reset_new_file_returns_to_untracked",
        base_commands() + [
            "git init", 'echo "new" > new.txt', "git add new.txt", "git reset new.txt", "git status",
        ],
        ["Untracked files:", "new.txt"],
        ["Staged changes:"],
    ))

    cases.append(case(
        "git_reset_modified_file_keeps_working_content",
        base_commands() + [
            "git init", 'echo "base" > a.txt', "git add a.txt", 'git commit -m "base"',
            'echo "changed" > a.txt', "git add a.txt", "git reset a.txt", "git status", "cat a.txt",
        ],
        ["Modified (not staged):", "modified: a.txt", "changed"],
        ["Staged changes:"],
    ))

    cases.append(case(
        "git_add_dot_stages_nested_files_and_deletions",
        base_commands() + [
            "git init", "mkdir folder", "cd folder", 'echo "one" > a.txt', 'echo "two" > b.txt',
            "cd /", "git add .", 'git commit -m "nested files"', "cd folder", "rm a.txt", "git add .", "git status",
        ],
        ["Staged changes:", "deleted: folder/a.txt"],
    ))

    cases.append(case(
        "ordinary_empty_commit_is_rejected",
        base_commands() + [
            "git init", 'echo "one" > a.txt', "git add .", 'git commit -m "one"',
            'git commit -m "empty commit"', "git log",
        ],
        ["nothing to commit, working tree clean", "commit 1"],
        ["empty commit", "commit 2"],
    ))

    cases.append(case(
        "checkout_file_to_nested_directory_and_back",
        base_commands() + [
            "git init", 'echo "root-file" > a', "git add .", 'git commit -m "file version"', "git branch fileVersion",
            "rm a", "mkdir a", "cd a", "mkdir b", "cd b", 'echo "deep" > c.txt', "cd /",
            "git add .", 'git commit -m "directory version"', "git checkout fileVersion", "cat a",
            "git status", "git checkout main", "cd a/b", "cat c.txt", "git status",
        ],
        ["[main 2] directory version", "Switched to branch 'fileVersion'", "root-file", "Switched to branch 'main'", "deep", "nothing to commit, working tree clean"],
    ))

    cases.append(case(
        "checkout_does_not_partially_change_tree_when_current_directory_would_be_replaced",
        base_commands() + [
            "git init", 'echo "root-file" > a', "git add .", 'git commit -m "file version"', "git branch fileVersion",
            "rm a", "mkdir a", "cd a", "mkdir b", "cd b", 'echo "deep" > c.txt', "cd /",
            "git add .", 'git commit -m "directory version"', "cd a/b", "git checkout fileVersion",
            "pwd", "cat c.txt", "git status",
        ],
        ["Error: destination would replace the current working directory: a", "/a/b", "deep", "nothing to commit, working tree clean"],
        ["Switched to branch 'fileVersion'"],
    ))

    cases.append(case(
        "checkout_blocks_untracked_exact_collision_without_losing_file",
        base_commands() + [
            "git init", 'echo "base" > common.txt', "git add .", 'git commit -m "base"', "git branch feature",
            "git checkout feature", 'echo "target" > collision.txt', "git add .", 'git commit -m "add collision"',
            "git checkout main", 'echo "local data" > collision.txt', "git checkout feature", "cat collision.txt", "git status",
        ],
        ["Error: untracked file would be overwritten by destination path: collision.txt", "local data", "Untracked files:", "collision.txt"],
    ))

    cases.append(case(
        "checkout_blocks_untracked_file_directory_overlap",
        base_commands() + [
            "git init", 'echo "base" > common.txt', "git add .", 'git commit -m "base"', "git branch feature",
            "git checkout feature", 'echo "target file" > docs', "git add .", 'git commit -m "add docs file"',
            "git checkout main", "mkdir docs", "cd docs", 'echo "local child" > local.txt', "cd /", "git checkout feature",
            "cd docs", "cat local.txt", "cd /", "git status",
        ],
        ["Error: untracked file would be overwritten by destination path: docs/local.txt", "local child", "Untracked files:", "docs/local.txt"],
    ))

    cases.append(case(
        "checkout_rejects_staged_and_modified_changes_without_switching",
        base_commands() + [
            "git init", 'echo "base" > a.txt', "git add .", 'git commit -m "base"', "git branch feature",
            'echo "local staged" > a.txt', "git add a.txt", "git checkout feature", "cat a.txt", "git status",
            "git reset a.txt", 'echo "local unstaged" > a.txt', "git checkout feature", "cat a.txt", "git status",
        ],
        ["Error: you have uncommitted changes; commit or discard them first", "local staged", "local unstaged", "On branch main", "Modified (not staged):"],
    ))

    cases.append(case(
        "checkout_preserves_unrelated_untracked_file",
        base_commands() + [
            "git init", 'echo "base" > common.txt', "git add .", 'git commit -m "base"', "git branch feature",
            "git checkout feature", 'echo "feature" > feature.txt', "git add .", 'git commit -m "feature file"',
            "git checkout main", 'echo "local" > local.txt', "git checkout feature", "cat local.txt", "cat feature.txt", "git status",
        ],
        ["Switched to branch 'feature'", "local", "feature", "Untracked files:", "local.txt"],
    ))

    cases.append(case(
        "detached_head_disallows_commit_and_can_return_to_branch",
        base_commands() + [
            "git init", 'echo "one" > a.txt', "git add .", 'git commit -m "one"',
            'echo "two" > a.txt', "git add .", 'git commit -m "two"', "git checkout 1",
            'echo "detached change" > a.txt', "git add .", 'git commit -m "not allowed"',
            'echo "one" > a.txt', "git reset a.txt", "git checkout main", "cat a.txt",
        ],
        ["HEAD is now at 1", "Error: cannot commit while HEAD is detached", "Switched to branch 'main'", "two"],
    ))

    cases.append(case(
        "pre_init_git_command_and_nested_init_errors_do_not_exit_program",
        ["git status", "mkdir a", "git init", "cd a", "git init", "cd /", "pwd"],
        ["Error: not a git repository", "Initialized empty Git repository in /", "Error: cannot initialize a nested or overlapping repository", "/"],
    ))

    cases.append(case(
        "checkout_rejects_out_of_range_numeric_commit_id",
        base_commands() + [
            "git init", 'echo "one" > a.txt', "git add .", 'git commit -m "one"',
            "git checkout 999999999999999999999999999999999999", "git status",
        ],
        ["Error: commit ID is out of range", "On branch main", "nothing to commit, working tree clean"],
    ))

    cases.append(case(
        "invalid_numeric_branch_name_and_current_branch_deletion",
        base_commands() + [
            "git init", 'echo "one" > a.txt', "git add .", 'git commit -m "one"',
            "git branch 123", "git branch -d main", "git branch",
        ],
        ["Error: invalid branch name", "Error: cannot delete the current branch", "* main"],
    ))

    cases.append(case(
        "diff_line_changes_and_untracked_diff_error",
        base_commands() + [
            "git init", 'echo "first" > a.txt', 'echo "second" >> a.txt', "git add .", 'git commit -m "base"',
            'echo "changed" > a.txt', 'echo "new line" >> a.txt', "git diff a.txt", 'echo "untracked" > b.txt', "git diff b.txt",
        ],
        ["Line 1:", "- first", "+ changed", "Line 2:", "+ new line", "Error: file is untracked or not present in Staging: b.txt"],
    ))

    return cases


def main() -> int:
    parser = argparse.ArgumentParser(description="Compile and run Git simulator integration tests")
    parser.add_argument("--compiler", default="g++", help="C++ compiler (default: g++)")
    parser.add_argument("--sanitizers", action="store_true", help="also enable AddressSanitizer and UndefinedBehaviorSanitizer")
    args = parser.parse_args()

    with tempfile.TemporaryDirectory(prefix="git-sim-tests-") as temp_dir:
        binary = pathlib.Path(temp_dir) / "git_simulator"
        compile_command = [args.compiler, "-std=c++11", "-Wall", "-Wextra", "-pedantic", "-O2"]
        if args.sanitizers:
            compile_command += ["-fsanitize=address,undefined", "-fno-omit-frame-pointer", "-g"]
        compile_command += [str(SOURCE), "-o", str(binary)]
        compile_result = subprocess.run(
            compile_command,
            text=True,
            capture_output=True,
        )
        if compile_result.returncode != 0:
            print("[FAIL] compile")
            print(compile_result.stdout)
            print(compile_result.stderr)
            return 1
        if compile_result.stderr.strip():
            print("[INFO] compiler output:")
            print(compile_result.stderr)
        else:
            compiler_mode = " with ASan/UBSan" if args.sanitizers else ""
            print("[PASS] compile: C++11, -Wall -Wextra -pedantic -O2" + compiler_mode + " (no warnings)")

        passed = 0
        failed = 0
        mode = "AddressSanitizer + UndefinedBehaviorSanitizer" if args.sanitizers else "normal"
        results: List[str] = [
            "Test mode: " + mode,
            "Compiler: " + args.compiler,
            "Standard: C++11",
            "",
            "PASS | compile",
        ]
        for name, packed in build_cases():
            script, expected_text, forbidden_text = packed.split("\0")
            expected = [line for line in expected_text.splitlines() if line]
            forbidden = [line for line in forbidden_text.splitlines() if line]
            run = subprocess.run([str(binary)], input=script, text=True, capture_output=True)
            output = run.stdout + run.stderr

            missing = [item for item in expected if item.replace("\u23ce", "\n") not in output]
            unexpected = [item for item in forbidden if item.replace("\u23ce", "\n") in output]
            success = run.returncode == 0 and not missing and not unexpected

            if success:
                passed += 1
                results.append("PASS | " + name)
                print("[PASS] " + name)
            else:
                failed += 1
                results.append("FAIL | " + name)
                print("[FAIL] " + name)
                if run.returncode != 0:
                    print("  exit code:", run.returncode)
                for item in missing:
                    print("  missing:", repr(item))
                for item in unexpected:
                    print("  unexpected:", repr(item))
                print("  output tail:")
                print("\n".join(output.splitlines()[-30:]))

        summary = [
            "",
            f"Integration test summary: {passed} passed, {failed} failed, {passed + failed} total.",
        ]
        print("\n".join(summary))
        report_path = ROOT / "tests" / "LAST_TEST_RUN.txt"
        report_path.write_text("\n".join(results + summary) + "\n", encoding="utf-8")
        return 0 if failed == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
