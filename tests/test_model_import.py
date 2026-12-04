from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT / "extras"))
from make_IGRF_coefficients import read_table, render_metadata, render_table


class ModelImportTests(unittest.TestCase):
    source_path = ROOT / "extras/models/igrfcoeffs.txt"
    source = source_path.read_text(encoding="utf-8")

    def test_generated_files_match_bundled_source(self):
        model = read_table(self.source_path)
        self.assertEqual(render_table(model),
                         (ROOT / "src/IGRFGeneratedCoefficients.inc").read_text(encoding="utf-8"))
        self.assertEqual(render_metadata(model),
                         (ROOT / "src/IGRFModelMetadata.inc").read_text(encoding="utf-8"))

    def test_new_epoch_moves_prediction_boundary(self):
        lines = []
        for line in self.source.splitlines():
            fields = line.split()
            if fields[:3] == ["g/h", "n", "m"]:
                start = int(float(fields[-2])) + 5
                fields[-1:] = [f"{start}.0", f"{start}-{start + 5}"]
            elif fields and fields[0] in ("g", "h"):
                fields.insert(-1, fields[-2])
            else:
                lines.append(line)
                continue
            lines.append(" ".join(fields))

        with TemporaryDirectory() as directory:
            path = Path(directory) / "new-igrf.txt"
            path.write_text("\n".join(lines) + "\n", encoding="utf-8")
            current = read_table(self.source_path)
            future = read_table(path)
            self.assertEqual(future.epochs, current.epochs + [current.end])
            self.assertEqual(future.end, current.end + 5)
            self.assertIn(f"predictionEndYear = {future.end};", render_metadata(future))

    def test_rejects_missing_declared_degree_and_invalid_columns(self):
        lines = self.source.splitlines()
        degree = str(read_table(self.source_path).max_degree)
        missing_degree = [line for line in lines if line.split()[:2] not in (["g", degree], ["h", degree])]
        missing_coefficient = [line for line in lines if line.split()[:3] != ["g", "1", "0"]]
        invalid_heading = [line.replace("-", "_") if line.split()[:3] == ["g/h", "n", "m"] else line
                           for line in lines]
        with TemporaryDirectory() as directory:
            path = Path(directory) / "broken-igrf.txt"
            for data in (missing_degree, missing_coefficient, invalid_heading):
                path.write_text("\n".join(data) + "\n", encoding="utf-8")
                with self.assertRaises(ValueError):
                    read_table(path)


if __name__ == "__main__":
    unittest.main()
