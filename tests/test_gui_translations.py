"""Check GUI source coverage and the exact catalogs embedded by the Qt targets."""

from collections import Counter
import json
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest
import xml.etree.ElementTree as ET


ROOT = Path(__file__).resolve().parents[2]
SOURCES = {
    "appearance": [
        "qt/widgets/src", "qt/widgets/include", "qt/studio/src", "qt/studio/include",
        "qt/presets/src", "qt/presets/include", "qt/demo/src", "qt/graphics/src", "qt/graphics/include", "translations/qt_widgets.ts",
    ],
    "chess": ["qt/src", "qt/include", "qt/qml"],
    "yodau": ["qt/src", "qt/include"],
    "kcuckoounter": [
        "qt/trainer/src", "qt/trainer/include", "qt/gameplay/src/settings/custom_strategies.cpp",
    ],
}


def tool(name):
    for query in ("qmake6", "qtpaths6"):
        if shutil.which(query):
            option = "-query" if query == "qmake6" else "--query"
            directory = subprocess.check_output([query, option, "QT_HOST_BINS"], text=True).strip()
            if (Path(directory) / name).is_file():
                return Path(directory) / name
    return name


def dynamic_labels(root):
    # Only shipped data that is presented to the player. Never translate
    # user-authored names, identifiers, bibliography or stored configuration.
    if root.name == "chess":
        for path in (root / "assets/sets/themes").glob("*/theme.json"):
            theme = json.loads(path.read_text(encoding="utf-8"))
            for key in ("display_name", "description"):
                if theme.get(key):
                    yield "ChessWorld", theme[key]
            for label in theme.get("names", {}).values():
                yield "ChessWorld", label
    if root.name == "yodau":
        catalog = root / "google/src/analysis/processing_algorithm_catalog.cpp"
        for label in re.findall(r'\.display_name\s*=\s*"([^"]+)"', catalog.read_text()):
            yield "yodau_ui", label
        settings = (root / "qt/src/shell/app_settings_lines.cpp").read_text()
        for option in ("width", "length", "response"):
            body = settings.split(f"suggested_line_{option}_texts() {{")[1].split("}")[0]
            for label in re.findall(r'QStringLiteral\("([^"]+)"\)', body):
                yield "yodau_ui", label
    if root.name == "kcuckoounter":
        assets = root / "assets/sets"
        for card in json.loads((assets / "cards/cards.json").read_text())["sets"]:
            yield "Strategy", card["name"]
        # Current comparison pages translate their captions directly. Metric
        # identifiers are storage keys. lupdate collects the visible labels.
        for item in json.loads((assets / "strategies.json").read_text())["strategies"]:
            for label in [item["description"], *item["games"]]:
                yield "Strategy", label
            for key, value in item.get("unique_fields", {}).items():
                yield "Strategy", key
                yield "Strategy", value


def messages(path):
    result = {}
    for context in ET.parse(path).findall("context"):
        for message in context.findall("message"):
            key = (context.findtext("name"), message.findtext("source"), message.get("numerus") == "yes")
            if key in result:
                raise ValueError(f"{path}: duplicate {key}")
            result[key] = message.find("translation")
    return result


class GuiTranslations(unittest.TestCase):
    def check_project(self, root, inputs, work):
        extracted = work / "strings.ts"
        subprocess.run(
            [tool("lupdate"), *inputs, "-locations", "none", "-no-obsolete", "-ts", extracted],
            cwd=root, check=True,
        )
        expected = set(messages(extracted))
        expected.update((context, value, False) for context, value in dynamic_labels(root))
        if root.name != "appearance":
            # Application menus can reference shared platform actions directly.
            expected -= messages(ROOT / "appearance/translations/qt_widgets.ts").keys()
        for code, count in (("en", 2), ("de", 2), ("ru", 3)):
            ts = root / "translations" / f"{code}.ts"
            data = messages(ts)
            self.assertEqual(ET.parse(ts).getroot().get("language"), code)
            # KDE installs a system-language translator before main(). Its
            # actions need explicit English entries even in the default UI.
            required = {k for k in expected if code != "en" or k[2] or k[0] == "KStandardActions"}
            self.assertEqual(set(data), required, ts)
            for (context, source, plural), translation in data.items():
                key = (code, context, source)
                self.assertIsNotNone(translation, key)
                self.assertIsNone(translation.get("type"), key)
                forms = translation.findall("numerusform") if plural else [translation]
                self.assertEqual(len(forms), count if plural else 1, key)
                for form in forms:
                    self.assertTrue(form.text and form.text.strip(), key)
                    pattern = r"%L?(?:[1-9]\d*|n)"
                    self.assertEqual(Counter(re.findall(pattern, source)),
                                     Counter(re.findall(pattern, form.text)), key)
            qm = work / f"{code}.qm"
            subprocess.run([tool("lrelease"), "-nounfinished", ts, "-qm", qm], check=True)
            shipped = root / "assets/brand/i18n" / qm.name
            self.assertTrue(qm.read_bytes() == shipped.read_bytes(), f"Recompile {ts} into {shipped}")

    def test_gui_catalogs(self):
        for name, inputs in SOURCES.items():
            with self.subTest(project=name), tempfile.TemporaryDirectory() as work:
                self.check_project(ROOT / name, inputs, Path(work))


if __name__ == "__main__":
    unittest.main()
