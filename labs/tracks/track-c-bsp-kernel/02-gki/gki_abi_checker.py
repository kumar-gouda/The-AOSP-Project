#!/usr/bin/env python3
"""
gki_abi_checker.py - Real Module.symvers CRC comparator for Android GKI/KMI checks.

Usage:
    python3 gki_abi_checker.py <baseline.symvers> <candidate.symvers> [--kmi-list <symbols.txt>]
    python3 gki_abi_checker.py --self-test

Exit codes:
    0  No KMI-breaking changes (or --self-test passed)
    1  Missing symbols or CRC mismatches detected
    2  Invalid invocation / unreadable input file
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path


def parse_symvers_lines(lines: list[str]) -> dict[str, str]:
    """Parse Linux Module.symvers lines: <crc> <symbol> <module> <export_type>."""
    symbols: dict[str, str] = {}
    for line in lines:
        stripped = line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        parts = stripped.split()
        if len(parts) < 4:
            raise ValueError(f"Malformed Module.symvers line (expected >=4 columns): {stripped!r}")
        crc, name = parts[0].lower(), parts[1]
        if not crc.startswith("0x"):
            raise ValueError(f"Invalid CRC token {parts[0]!r} in line: {stripped!r}")
        try:
            int(crc, 16)
        except ValueError as exc:
            raise ValueError(f"Non-hex CRC token {parts[0]!r} in line: {stripped!r}") from exc
        if name in symbols:
            raise ValueError(f"Duplicate symbol {name!r} in Module.symvers")
        symbols[name] = crc
    return symbols


def parse_kmi_list_lines(lines: list[str]) -> set[str]:
    """Parse a newline-delimited KMI symbol list (ignoring comments/section headers)."""
    result: set[str] = set()
    for line in lines:
        stripped = line.strip()
        if not stripped or stripped.startswith("#") or stripped.startswith("["):
            continue
        result.add(stripped.split()[0])
    return result


def compare_symvers(
    baseline: dict[str, str],
    candidate: dict[str, str],
    kmi_filter: set[str] | None = None,
) -> tuple[list[str], list[tuple[str, str, str]], list[str]]:
    """Return (missing_symbols, crc_mismatches, added_symbols)."""
    checked = sorted(baseline.keys() if kmi_filter is None else (baseline.keys() & kmi_filter))
    missing: list[str] = []
    mismatches: list[tuple[str, str, str]] = []

    for sym in checked:
        if sym not in candidate:
            missing.append(sym)
        elif candidate[sym] != baseline[sym]:
            mismatches.append((sym, baseline[sym], candidate[sym]))

    added = sorted(candidate.keys() - baseline.keys())
    return missing, mismatches, added


def run_self_test() -> int:
    """Exercise real CRC comparison cases in memory."""
    base = parse_symvers_lines([
        "0x12345678\tkmalloc\tvmlinux\tEXPORT_SYMBOL",
        "0xdeadbeef\tdevice_register\tvmlinux\tEXPORT_SYMBOL_GPL",
        "0x00001111\tinternal_helper\tvmlinux\tEXPORT_SYMBOL",
    ])
    same = dict(base)
    m, c, a = compare_symvers(base, same)
    assert (m, c, a) == ([], [], []), f"Expected clean match, got {(m, c, a)}"

    crc_broken = dict(base)
    crc_broken["kmalloc"] = "0x99999999"
    m, c, _ = compare_symvers(base, crc_broken)
    assert m == [] and c == [("kmalloc", "0x12345678", "0x99999999")], f"CRC diff failed: {(m, c)}"

    removed = {"kmalloc": "0x12345678", "internal_helper": "0x00001111"}
    m, c, _ = compare_symvers(base, removed, kmi_filter={"kmalloc", "device_register"})
    assert m == ["device_register"] and c == [], f"Missing KMI check failed: {(m, c)}"

    non_kmi_changed = dict(base)
    non_kmi_changed["internal_helper"] = "0x22223333"
    m, c, _ = compare_symvers(base, non_kmi_changed, kmi_filter={"kmalloc", "device_register"})
    assert m == [] and c == [], f"Non-KMI symbol should be ignored: {(m, c)}"

    added_sym = dict(base)
    added_sym["new_symbol"] = "0xabcdef01"
    m, c, a = compare_symvers(base, added_sym)
    assert m == [] and c == [] and a == ["new_symbol"], f"Added symbol check failed: {(m, c, a)}"

    empty_res = compare_symvers({}, {"kmalloc": "0x12345678"})
    assert empty_res == ([], [], ["kmalloc"])

    ok_empty, _ = validate_non_empty_baseline({}, None)
    assert not ok_empty, "Empty baseline must fail validation"
    ok_zero_overlap, _ = validate_non_empty_baseline(base, {"nonexistent_sym"})
    assert not ok_zero_overlap, "Zero-overlap KMI list must fail validation"
    ok_valid, _ = validate_non_empty_baseline(base, {"kmalloc"})
    assert ok_valid, "Non-empty matching baseline must pass validation"

    for bad_input in (
        ["0x12345678\tkmalloc"],
        ["nothex\tkmalloc\tvmlinux\tEXPORT_SYMBOL"],
        ["0x12345678\tkmalloc\tvmlinux\tEXPORT_SYMBOL", "0xdeadbeef\tkmalloc\tvmlinux\tEXPORT_SYMBOL"],
    ):
        try:
            parse_symvers_lines(bad_input)
        except ValueError:
            pass
        else:
            raise AssertionError(f"Expected ValueError for bad symvers input: {bad_input!r}")

    print("gki_abi_checker self-test PASSED (12/12 assertions).")
    return 0


def validate_non_empty_baseline(
    base_syms: dict[str, str],
    kmi_filter: set[str] | None,
) -> tuple[bool, str]:
    """Return (ok, error_message) ensuring the checker actually validates >= 1 symbol."""
    if not base_syms:
        return False, "Baseline Module.symvers is empty (0 symbols loaded)."
    if kmi_filter is not None and not (base_syms.keys() & kmi_filter):
        return False, "KMI symbol list has zero overlap with baseline Module.symvers."
    return True, ""


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Compare two Module.symvers files for KMI ABI breaks.")
    parser.add_argument("baseline", nargs="?", help="Baseline Module.symvers path")
    parser.add_argument("candidate", nargs="?", help="Candidate Module.symvers path")
    parser.add_argument("--kmi-list", help="Optional KMI symbol list file to scope checks")
    parser.add_argument("--allow-empty", action="store_true", help="Allow empty baseline or zero matched symbols")
    parser.add_argument("--self-test", action="store_true", help="Run built-in CRC comparison unit tests")
    args = parser.parse_args(argv)

    if args.self_test:
        return run_self_test()

    if not args.baseline or not args.candidate:
        parser.print_usage(sys.stderr)
        print("Error: both <baseline.symvers> and <candidate.symvers> are required (or use --self-test).", file=sys.stderr)
        return 2

    try:
        base_syms = parse_symvers_lines(Path(args.baseline).read_text(encoding="utf-8").splitlines())
        cand_syms = parse_symvers_lines(Path(args.candidate).read_text(encoding="utf-8").splitlines())
        kmi_filter = None
        if args.kmi_list:
            kmi_filter = parse_kmi_list_lines(Path(args.kmi_list).read_text(encoding="utf-8").splitlines())
    except (OSError, ValueError) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 2

    if not args.allow_empty:
        ok, err_msg = validate_non_empty_baseline(base_syms, kmi_filter)
        if not ok:
            print(f"Error: {err_msg}", file=sys.stderr)
            return 2

    missing, mismatches, added = compare_symvers(base_syms, cand_syms, kmi_filter)
    print(f"Checked {len(base_syms) if kmi_filter is None else len(base_syms.keys() & kmi_filter)} symbol(s); "
          f"missing={len(missing)}, crc_mismatches={len(mismatches)}, added={len(added)}")

    for sym in missing:
        print(f"  [MISSING] {sym}")
    for sym, old_crc, new_crc in mismatches:
        print(f"  [CRC MISMATCH] {sym}: {old_crc} -> {new_crc}")

    if missing or mismatches:
        print("FAIL: KMI ABI breakage detected.")
        return 1

    print("PASS: No KMI ABI breakage detected.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
