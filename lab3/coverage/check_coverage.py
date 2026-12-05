"""Report GCC executable-line coverage for the Lab 3 domain model."""

import gzip
import json
from collections import defaultdict
from pathlib import Path
import subprocess
import sys
import tempfile


def collect(gcov, notes, root):
    hits = defaultdict(dict)
    with tempfile.TemporaryDirectory() as directory:
        temp = Path(directory)
        for note in notes:
            subprocess.run([gcov, "--json-format", str(note)], cwd=temp,
                           check=True, stdout=subprocess.DEVNULL)
            for report in temp.glob("*.gcov.json.gz"):
                with gzip.open(report, "rt", encoding="utf-8") as stream:
                    data = json.load(stream)
                report.unlink()
                for entry in data["files"]:
                    source = (Path(data["current_working_directory"]) / entry["file"]).resolve()
                    if not source.is_relative_to(root):
                        continue
                    relative = source.relative_to(root)
                    if relative.parts[0] not in ("include", "src") or relative == Path("src/main.cpp"):
                        continue
                    for line in entry["lines"]:
                        number = line["line_number"]
                        hits[relative][number] = hits[relative].get(number, 0) + line["count"]
    return hits


def main(gcov, build_dir, report_name):
    root = Path.cwd()
    build = Path(build_dir).resolve()
    sources = {path.relative_to(root) for path in (root / "src").glob("*.cpp") if path.name != "main.cpp"}
    expected_notes = {build / path.with_suffix(".gcno") for path in sources}
    if not sources or not all(note.is_file() for note in expected_notes):
        raise SystemExit("Missing instrumentation for one or more model sources. Run make coverage.")
    test_notes = set((build / "tests").glob("*.gcno"))
    if not test_notes:
        raise SystemExit("Missing test coverage instrumentation.")

    hits = collect(gcov, sorted(expected_notes | test_notes), root)
    missing = sources - hits.keys()
    if missing:
        raise SystemExit("Coverage data is missing for: " + ", ".join(map(str, sorted(missing))))

    covered = total = 0
    summary = ["Lab 3 unit-test coverage"]
    for name, lines in sorted(hits.items()):
        count = sum(value > 0 for value in lines.values())
        covered += count
        total += len(lines)
        summary.append(f"{str(name):35} {count:4}/{len(lines):4}  ({100 * count / len(lines):6.2f}%)")
    summary.append(f"Total line coverage: {covered}/{total} ({100 * covered / total:.2f}%)")
    report = "\n".join(summary) + "\n"
    (build / report_name).write_text(report, encoding="utf-8")
    print(report, end="")
    if covered * 100 <= total * 90:
        raise SystemExit("Coverage must be strictly greater than 90%.")


if __name__ == "__main__":
    main(*sys.argv[1:])
