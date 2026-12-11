"""Exercise strict vocal configuration against the actual native exporter."""

import argparse
import json
import os
import pathlib
import subprocess
import tempfile
import unittest
from typing import ClassVar


class VocalMixTests(unittest.TestCase):
    """Each invalid mix must fail before video rendering."""

    app: ClassVar[pathlib.Path]
    score: ClassVar[pathlib.Path]
    vocal: ClassVar[pathlib.Path]

    def test_refusals(self) -> None:
        """Missing stems, gains, entries and invalid JSON roots remain errors."""
        with tempfile.TemporaryDirectory(prefix="mslite-vocal-") as temporary:
            folder = pathlib.Path(temporary)
            video = str(folder / "refused.mp4")
            job = folder / "job.json"
            job.write_text(json.dumps([{"in": str(self.score), "out": video}]), encoding="utf-8")
            cases = [
                ("missing-stem", {video: {"file": str(folder / "absent.wav"), "gain_db": 0}},
                 "Vocal file and finite gain"),
                ("missing-gain", {video: {"file": str(self.vocal)}}, "Vocal file and finite gain"),
                ("invalid-gain", {video: {"file": str(self.vocal), "gain_db": "NaN"}}, "Vocal file and finite gain"),
                ("invalid-root", [], "Vocal mix entry missing or invalid"),
                ("missing-entry", {}, "Vocal mix entry missing or invalid"),
                ("boolean-gain", {video: {"file": str(self.vocal), "gain_db": True}}, "Vocal file and finite gain"),
                ("missing-config", None, "Cannot open vocal mix configuration"),
                ("empty-config", None, "Cannot open vocal mix configuration"),
            ]
            for label, data, expected in cases:
                with self.subTest(case=label):
                    config = folder / f"{label}.json"
                    if data is not None:
                        config.write_text(json.dumps(data), encoding="utf-8")
                    result = subprocess.run(
                        [str(self.app), "--view-mode", "practice", "-j", str(job)],
                        capture_output=True,
                        check=False,
                        env={**os.environ, "MUSE_VOCAL_MIXES": "" if label == "empty-config" else str(config)},
                        text=True,
                        timeout=180,
                    )
                    self.assertNotEqual(result.returncode, 0, label)
                    self.assertIn(expected, result.stdout + result.stderr, label)
                    self.assertFalse(pathlib.Path(video).exists(), label)
                    print(f"{label}: refused", flush=True)


def main() -> None:
    """Run tests with explicit app, score and real stem paths."""
    parser = argparse.ArgumentParser()
    parser.add_argument("--app", type=pathlib.Path, required=True)
    parser.add_argument("--score", type=pathlib.Path, required=True)
    parser.add_argument("--vocal", type=pathlib.Path, required=True)
    args = parser.parse_args()
    for path in (args.app, args.score, args.vocal):
        if not path.is_file():
            parser.error(f"required input missing: {path}")
    VocalMixTests.app, VocalMixTests.score, VocalMixTests.vocal = (
        args.app.resolve(), args.score.resolve(), args.vocal.resolve(),
    )
    unittest.main(argv=[__file__], verbosity=2)


if __name__ == "__main__":
    main()
