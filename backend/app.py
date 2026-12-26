
"""Flask wrapper: runs the original C DNA Matcher and parses its output."""

import os
import re
import subprocess

from flask import Flask, request, jsonify

HERE = os.path.dirname(os.path.abspath(__file__))

SRC = os.path.join(HERE, "dna_matcher.c")
EXE = os.path.join(HERE, "dna_matcher.exe")

app = Flask(
    __name__,
    static_folder=os.path.join(HERE, "..", "frontend"),
    static_url_path=""
)

DNA = re.compile(r"^[ACGT]+$")


def ensure_compiled():
    if not os.path.exists(EXE) or os.path.getmtime(EXE) < os.path.getmtime(SRC):
        subprocess.run(
            ["gcc", "-O2", "-Wall", "-o", EXE, SRC],
            check=True,
            cwd=HERE
        )


@app.route("/")
def index():
    return app.send_static_file("index.html")


@app.route("/api/analyze", methods=["POST"])
def analyze():

    d = request.get_json(force=True, silent=True)

    if not isinstance(d, dict):
        return jsonify(error="Invalid JSON request."), 400

    ref = str(d.get("reference", "")).strip().upper()
    qs = d.get("queries", [])

    if not DNA.fullmatch(ref) or len(ref) > 1_000_000:
        return jsonify(
            error="Reference must be 1-1,000,000 characters from A, C, G, T."
        ), 400

    if not isinstance(qs, list) or not 1 <= len(qs) <= 10000:
        return jsonify(error="Provide 1-10,000 queries."), 400

    lines = [ref, str(len(qs))]

    for i, q in enumerate(qs, 1):

        if not isinstance(q, dict):
            return jsonify(error=f"Query {i}: invalid query format."), 400

        p = str(q.get("pattern", "")).strip().upper()
        mode = q.get("mode")

        if not DNA.fullmatch(p) or len(p) > 1000:
            return jsonify(
                error=f"Query {i}: pattern must be 1-1000 characters from A, C, G, T."
            ), 400

        if mode == "approx":

            k = q.get("mismatches")

            if type(k) is not int or not 0 <= k <= 3:
                return jsonify(
                    error=f"Query {i}: mismatches must be 0-3."
                ), 400

            lines.append(f"A {p} {k}")

        elif mode == "exact":

            lines.append(f"E {p}")

        else:
            return jsonify(error=f"Query {i}: invalid mode."), 400

    try:

        ensure_compiled()

        process = subprocess.run(
            [EXE],
            input="\n".join(lines) + "\n",
            capture_output=True,
            text=True,
            timeout=120,
            cwd=HERE,
            check=True
        )

        out = process.stdout

    except subprocess.CalledProcessError as e:
        return jsonify(
            error="C engine execution failed.",
            details=e.stderr[:2000]
        ), 500

    except (subprocess.SubprocessError, OSError) as e:
        return jsonify(error=f"C engine failed: {e}"), 500

    try:

        def extract(pattern, cast=float):
            match = re.search(pattern, out)

            if not match:
                raise AttributeError("Output field not found.")

            return cast(match.group(1))

        results = [
            {
                "query": int(number),
                "pattern": pattern,
                "occurrences": int(count),
                "positions": [
                    int(x)
                    for x in positions.split(",")
                    if x.strip()
                ]
            }

            for number, pattern, positions, count in re.findall(
                r"Query (\d+)\n.*?Pattern: (\S+)\n"
                r"Matching positions: \[([^\]]*)\]\n"
                r"Occurrences: (\d+)",
                out,
                re.DOTALL
            )
        ]

        bench = {
            "referenceLength": extract(
                r"Reference length: (\d+)", int
            ),

            "pattern": re.search(
                r"Benchmark pattern: (\S+)", out
            ).group(1),

            "optimizedMs": extract(
                r"Optimized time: ([\d.]+)"
            ),

            "naiveMs": extract(
                r"Naive time: ([\d.]+)"
            ),

            "optimizedOccurrences": extract(
                r"Optimized occurrences: (\d+)", int
            ),

            "naiveOccurrences": extract(
                r"Naive occurrences: (\d+)", int
            ),

            "matched": "Benchmark result: MATCHED" in out
        }

        if len(results) != len(qs):
            return jsonify(
                error="C engine returned an unexpected number of results.",
                raw=out[:2000]
            ), 500

        return jsonify(
            results=results,
            total=extract(r"TOTAL OCCURRENCES: (\d+)", int),
            preprocessingMs=extract(
                r"Preprocessing time: ([\d.]+) ms"
            ),
            benchmark=bench
        )

    except (AttributeError, ValueError) as e:

        return jsonify(
            error="Could not parse C output.",
            details=str(e),
            raw=out[:2000]
        ), 500


if __name__ == "__main__":
    ensure_compiled()

    app.run(
        host="0.0.0.0",
        port=int(os.environ.get("PORT", 10000)),
        debug=False
    )
