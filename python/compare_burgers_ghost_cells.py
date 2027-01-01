#!/usr/bin/env python3
"""
Compare a historical Burgers sine-wave baseline against a run produced by
the ghost-cell-enabled solver.

Expected directory layout:

comparison/
    burgers_sinewave_old/
        rusanov_muscl_minmod_ssprk3/
            final.dat
            solution_0000.dat
            ...
        ...
    burgers_sinewave_ghost_cells/
        rusanov_muscl_minmod_ssprk3/
            final.dat
            solution_0000.dat
            ...
        ...

The script uses only the Python standard library.
"""

from __future__ import annotations

import argparse
import math
import re
import sys
from pathlib import Path


CASES = (
    "rusanov_muscl_minmod_ssprk3",
    "rusanov_muscl_superbee_ssprk3",
    "rusanov_muscl_unlimited_ssprk3",
    "rusanov_muscl_vanleer_ssprk3",
)

SNAPSHOT_PATTERN = re.compile(r"solution_.*\.dat$", re.IGNORECASE)


def read_numeric_data(path: Path) -> list[list[float]]:
    """Read numeric rows from a Tecplot-style ASCII file.

    Header lines such as TITLE, VARIABLES and ZONE are ignored. Every
    non-empty numeric row is retained, including all numeric columns.
    """
    rows: list[list[float]] = []

    with path.open("r", encoding="utf-8-sig") as file:
        for line_number, line in enumerate(file, start=1):
            stripped = line.strip()

            if not stripped:
                continue

            # Tecplot headers and comments are not numeric data rows.
            if stripped[0].isalpha() or stripped.startswith(("#", "!")):
                continue

            parts = stripped.replace(",", " ").split()

            try:
                row = [float(value) for value in parts]
            except ValueError:
                # Ignore non-data header/metadata lines.
                continue

            if row:
                rows.append(row)

    if not rows:
        raise ValueError(f"No numeric data found in {path}")

    column_count = len(rows[0])
    for row_number, row in enumerate(rows, start=1):
        if len(row) != column_count:
            raise ValueError(
                f"Inconsistent column count in {path}: "
                f"row {row_number} has {len(row)} columns; "
                f"expected {column_count}"
            )

    return rows


def compare_data_files(
    baseline_file: Path,
    current_file: Path,
    tolerance: float,
) -> tuple[bool, str]:
    """Compare coordinates and all remaining numeric columns."""
    baseline = read_numeric_data(baseline_file)
    current = read_numeric_data(current_file)

    if len(baseline) != len(current):
        return False, (
            f"row-count mismatch: baseline={len(baseline)}, "
            f"current={len(current)}"
        )

    if len(baseline[0]) != len(current[0]):
        return False, (
            f"column-count mismatch: baseline={len(baseline[0])}, "
            f"current={len(current[0])}"
        )

    nrows = len(baseline)
    ncols = len(baseline[0])

    coordinate_max = 0.0
    solution_differences: list[float] = []

    for row_index in range(nrows):
        # Column 0 is assumed to be the x-coordinate.
        coordinate_max = max(
            coordinate_max,
            abs(baseline[row_index][0] - current[row_index][0]),
        )

        # Compare every dependent-variable column.
        for column_index in range(1, ncols):
            solution_differences.append(
                baseline[row_index][column_index]
                - current[row_index][column_index]
            )

    solution_max = max(
        (abs(value) for value in solution_differences),
        default=0.0,
    )
    solution_rms = math.sqrt(
        sum(value * value for value in solution_differences)
        / max(1, len(solution_differences))
    )

    passed = coordinate_max <= tolerance and solution_max <= tolerance

    message = (
        f"rows={nrows}, columns={ncols}, "
        f"max |dx-coordinate|={coordinate_max:.6e}, "
        f"max |du|={solution_max:.6e}, "
        f"RMS(du)={solution_rms:.6e}"
    )

    return passed, message


def compare_case(
    baseline_dir: Path,
    current_dir: Path,
    tolerance: float,
) -> tuple[bool, int, int]:
    """Compare final.dat and all snapshots present in either case folder."""
    all_passed = True
    compared = 0
    failed = 0

    baseline_final = baseline_dir / "final.dat"
    current_final = current_dir / "final.dat"

    print("  final.dat:")
    if not baseline_final.is_file():
        print(f"    FAIL: baseline file not found: {baseline_final}")
        return False, compared, failed + 1
    if not current_final.is_file():
        print(f"    FAIL: current file not found: {current_final}")
        return False, compared, failed + 1

    try:
        passed, message = compare_data_files(
            baseline_final, current_final, tolerance
        )
        compared += 1
        print(f"    {'PASS' if passed else 'FAIL'}: {message}")
        all_passed &= passed
        failed += int(not passed)
    except (OSError, ValueError) as error:
        print(f"    FAIL: {error}")
        all_passed = False
        failed += 1

    baseline_snapshots = {
        path.name for path in baseline_dir.iterdir()
        if path.is_file() and SNAPSHOT_PATTERN.fullmatch(path.name)
    }
    current_snapshots = {
        path.name for path in current_dir.iterdir()
        if path.is_file() and SNAPSHOT_PATTERN.fullmatch(path.name)
    }

    missing_current = sorted(baseline_snapshots - current_snapshots)
    extra_current = sorted(current_snapshots - baseline_snapshots)

    if missing_current:
        print(f"  FAIL: {len(missing_current)} baseline snapshot(s) missing "
              f"from current run: {', '.join(missing_current[:5])}")
        all_passed = False
        failed += len(missing_current)

    if extra_current:
        print(f"  NOTE: current run has {len(extra_current)} additional "
              f"snapshot(s): {', '.join(extra_current[:5])}")

    common_snapshots = sorted(baseline_snapshots & current_snapshots)

    for filename in common_snapshots:
        baseline_file = baseline_dir / filename
        current_file = current_dir / filename

        try:
            passed, message = compare_data_files(
                baseline_file, current_file, tolerance
            )
            compared += 1
            if not passed:
                failed += 1
                all_passed = False
                print(f"  FAIL: {filename}: {message}")
        except (OSError, ValueError) as error:
            failed += 1
            all_passed = False
            print(f"  FAIL: {filename}: {error}")

    if common_snapshots and all_passed:
        print(f"  PASS: all {len(common_snapshots)} matching snapshots")

    return all_passed, compared, failed


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Compare Burgers sine-wave results before/after "
                    "the ghost-cell refactoring."
    )
    parser.add_argument(
        "--baseline",
        type=Path,
        default=Path("comparison/burgers_sinewave_old"),
        help="historical baseline directory",
    )
    parser.add_argument(
        "--current",
        type=Path,
        default=Path("comparison/burgers_sinewave_ghost_cells"),
        help="directory containing results from the current solver",
    )
    parser.add_argument(
        "--tolerance",
        type=float,
        default=1.0e-12,
        help="absolute tolerance for coordinates and solution values "
             "(default: 1e-12)",
    )
    args = parser.parse_args()

    if args.tolerance < 0.0:
        parser.error("--tolerance must be non-negative")

    if not args.baseline.is_dir():
        parser.error(f"baseline directory does not exist: {args.baseline}")
    if not args.current.is_dir():
        parser.error(f"current directory does not exist: {args.current}")

    total_compared = 0
    total_failed = 0
    overall_passed = True

    print(f"Baseline : {args.baseline}")
    print(f"Current  : {args.current}")
    print(f"Tolerance: {args.tolerance:.3e}")

    for case in CASES:
        baseline_case = args.baseline / case
        current_case = args.current / case

        print(f"\n[{case}]")

        if not baseline_case.is_dir():
            print(f"  FAIL: baseline case directory missing: {baseline_case}")
            overall_passed = False
            total_failed += 1
            continue

        if not current_case.is_dir():
            print(f"  FAIL: current case directory missing: {current_case}")
            overall_passed = False
            total_failed += 1
            continue

        passed, compared, failed = compare_case(
            baseline_case, current_case, args.tolerance
        )
        overall_passed &= passed
        total_compared += compared
        total_failed += failed

    print("\n" + "=" * 72)
    print(f"Files compared: {total_compared}")
    print(f"Failures      : {total_failed}")
    print("RESULT        : " + ("PASS" if overall_passed else "FAIL"))

    return 0 if overall_passed else 1


if __name__ == "__main__":
    sys.exit(main())
