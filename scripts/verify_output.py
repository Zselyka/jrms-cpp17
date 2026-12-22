#!/usr/bin/env python3
"""Validate structural and scoring integrity of JRMS CSV output."""

import argparse
import csv
import sys
from pathlib import Path


def verify_output(path: Path, expected_top: int = 10) -> int:
    if not path.exists():
        print(f"[ERROR] File not found: {path}", file=sys.stderr)
        return 2

    current_job = None
    count = 0
    total_jobs = 0
    errors: list[str] = []
    duplicate_jobs: set[str] = set()
    seen_jobs: set[str] = set()
    last_job = None

    with path.open(encoding="utf-8", newline="") as handle:
        reader = csv.reader(handle)
        header = next(reader, None)
        if not header:
            print("[ERROR] Empty CSV file.", file=sys.stderr)
            return 2

        hmap = {col.strip().lower(): idx for idx, col in enumerate(header)}
        job_idx = hmap.get("job", 0)
        score_idx = hmap.get("score", len(header) - 1)

        for row_num, row in enumerate(reader, start=2):
            if len(row) <= score_idx:
                errors.append(f"Line {row_num}: incomplete row {row}")
                continue
            job = row[job_idx].strip()
            raw_score = row[score_idx].strip()

            if job != current_job:
                if current_job is not None and count != expected_top:
                    errors.append(f"Job '{current_job}' has {count} entries (expected {expected_top}).")
                if current_job is not None:
                    total_jobs += 1
                current_job = job
                count = 1
            else:
                count += 1

            try:
                score = float(raw_score)
                if not (0.0 <= score <= 100.0):
                    errors.append(f"Line {row_num}: score out of [0, 100]: {score}")
            except ValueError:
                errors.append(f"Line {row_num}: non-numeric score '{raw_score}'")

            if job in seen_jobs and job != last_job:
                duplicate_jobs.add(job)
            seen_jobs.add(job)
            last_job = job

        if current_job is not None:
            total_jobs += 1
            if count != expected_top:
                errors.append(f"Job '{current_job}' has {count} entries (expected {expected_top}).")

    print(f"Verified: {path}")
    print(f"Total job groups: {total_jobs}")
    print(f"Non-contiguous duplicate job labels: {len(duplicate_jobs)}")
    if errors:
        print(f"Warnings/errors ({len(errors)}):")
        for msg in errors[:15]:
            print(f"  - {msg}")
        return 1
    print("Status: PASS (all rows valid)")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description="Verify JRMS output CSV integrity.")
    parser.add_argument("csv_path", type=Path, nargs="?", default=Path("top10_per_job.csv"))
    parser.add_argument("--expected-top", type=int, default=10)
    args = parser.parse_args()
    return verify_output(args.csv_path, args.expected_top)


if __name__ == "__main__":
    raise SystemExit(main())
