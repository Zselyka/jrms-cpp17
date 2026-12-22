#!/usr/bin/env python3
"""Deterministic synthetic job/resume CSV generator for JRMS benchmarking."""

from __future__ import annotations

import argparse
import csv
import random
import sys
import time
from pathlib import Path

ROLE_TEMPLATES: tuple[tuple[str, tuple[str, ...]], ...] = (
    (
        "Data Analyst",
        ("Data Cleaning", "SQL", "Excel", "Power BI", "Tableau", "Reporting", "Statistics", "Python", "Pandas"),
    ),
    (
        "Machine Learning Engineer",
        ("Python", "Machine Learning", "Deep Learning", "PyTorch", "TensorFlow", "Keras", "MLOps", "Docker", "Cloud", "NLP", "Computer Vision"),
    ),
    (
        "Software Engineer",
        ("Java", "Spring Boot", "REST APIs", "System Design", "SQL", "C++", "C#", "Docker", "Linux", "Git", "Security", "Cloud"),
    ),
    (
        "Product Manager",
        ("Stakeholder Management", "Product Roadmap", "User Stories", "Agile", "Scrum", "Reporting", "SQL", "Power BI", "Excel"),
    ),
    (
        "Data Scientist",
        ("Python", "Statistics", "Machine Learning", "Deep Learning", "NLP", "Pandas", "SQL", "Tableau", "Computer Vision", "Cloud"),
    ),
)

SENIORITY_LEVELS: tuple[str, ...] = (
    "Junior",
    "Mid-Level",
    "Senior",
    "Lead",
    "Staff",
    "Principal",
)

DOMAIN_CONTEXTS: tuple[str, ...] = (
    "for fintech analytics platforms",
    "for high-throughput cloud infrastructure",
    "for enterprise e-commerce systems",
    "for real-time telemetry pipelines",
    "for distributed microservices teams",
    "for automated quality and security operations",
    "for healthcare data intelligence",
    "for supply-chain forecasting workflows",
)

CROSS_DOMAIN_SKILLS: tuple[str, ...] = (
    "Python",
    "SQL",
    "Git",
    "Docker",
    "Linux",
    "Cloud",
    "Security",
    "Agile",
    "Scrum",
    "System Design",
    "REST APIs",
    "C++",
    "C#",
    "Java",
    "Statistics",
    "Data Cleaning",
    "Machine Learning",
    "Reporting",
)


def _format_skill_list(skills: list[str]) -> str:
    if len(skills) == 1:
        return skills[0]
    if len(skills) == 2:
        return f"{skills[0]} and {skills[1]}"
    return ", ".join(skills[:-1]) + f", and {skills[-1]}"


def _sample_skills(rng: random.Random, core_pool: tuple[str, ...], min_k: int, max_k: int) -> list[str]:
    k = rng.randint(min_k, min(max_k, len(core_pool)))
    chosen = rng.sample(core_pool, k)
    if rng.random() < 0.45:
        extra = rng.choice(CROSS_DOMAIN_SKILLS)
        if extra not in chosen:
            chosen.append(extra)
    rng.shuffle(chosen)
    return chosen


def generate_jobs(rng: random.Random, count: int) -> list[str]:
    rows: list[str] = []
    for idx in range(1, count + 1):
        role, pool = rng.choice(ROLE_TEMPLATES)
        level = rng.choice(SENIORITY_LEVELS)
        domain = rng.choice(DOMAIN_CONTEXTS)
        skills = _sample_skills(rng, pool, 4, 6)
        desc = (
            f"{level} {role} #{idx:05d} needed {domain} with experience in "
            f"{_format_skill_list(skills)}."
        )
        rows.append(desc)
    return rows


def generate_resumes(rng: random.Random, count: int) -> list[str]:
    rows: list[str] = []
    for idx in range(1, count + 1):
        role, pool = rng.choice(ROLE_TEMPLATES)
        years = rng.randint(1, 12)
        year_unit = "year" if years == 1 else "years"
        skills = _sample_skills(rng, pool, 5, 7)
        resume = (
            f"Experienced professional skilled in {_format_skill_list(skills)} "
            f"with {years} {year_unit} as a {role} (profile {idx:05d})."
        )
        rows.append(resume)
    return rows


def write_single_column_csv(path: Path, header: str, values: list[str]) -> None:
    with path.open("w", encoding="utf-8", newline="") as handle:
        handle.write(f"{header}\n")
        writer = csv.writer(handle, quoting=csv.QUOTE_ALL, lineterminator="\n")
        for value in values:
            writer.writerow([value])


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Generate deterministic synthetic jobs.csv and resumes.csv for JRMS benchmarks."
    )
    parser.add_argument("--seed", type=int, default=42, help="PRNG seed for reproducibility (default: 42)")
    parser.add_argument("--jobs", type=int, default=1000, help="Number of synthetic job descriptions (default: 1000)")
    parser.add_argument("--resumes", type=int, default=1000, help="Number of synthetic resumes (default: 1000)")
    parser.add_argument(
        "--out-dir",
        type=Path,
        default=Path("data/generated"),
        help="Destination directory for jobs.csv and resumes.csv (default: data/generated)",
    )
    return parser.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv)
    if args.jobs < 1 or args.resumes < 1:
        print("[ERROR] --jobs and --resumes must be positive integers.", file=sys.stderr)
        return 2

    start = time.perf_counter()
    rng = random.Random(args.seed)

    args.out_dir.mkdir(parents=True, exist_ok=True)
    jobs_path = args.out_dir / "jobs.csv"
    resumes_path = args.out_dir / "resumes.csv"

    jobs = generate_jobs(rng, args.jobs)
    resumes = generate_resumes(rng, args.resumes)

    write_single_column_csv(jobs_path, "job_description", jobs)
    write_single_column_csv(resumes_path, "resume", resumes)

    elapsed_ms = (time.perf_counter() - start) * 1000.0
    print(
        f"Generated {len(jobs)} jobs -> {jobs_path} and {len(resumes)} resumes -> {resumes_path} "
        f"(seed={args.seed}, {elapsed_ms:.1f} ms)"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
