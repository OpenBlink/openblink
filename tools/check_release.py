import argparse
import re
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SEMVER = r"(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)"


def check_release(tag, publishing):
    manifest = (ROOT / "idf_component.yml").read_text()
    versions = re.findall(r'^version: "(' + SEMVER + r')"$', manifest, re.M)
    expected = tag.removeprefix("v")
    if versions != [expected] or tag != f"v{expected}":
        raise SystemExit(f"Tag {tag!r} does not match the Registry manifest version")
    fields = dict(re.findall(r"^(\w+) *= *([^\n]*?) *$", (ROOT / "VERSION").read_text(), re.M))
    version = ".".join(fields.get(name, "") for name in ("VERSION_MAJOR", "VERSION_MINOR", "PATCHLEVEL"))
    if version != expected or fields.get("VERSION_TWEAK") != "0" or fields.get("EXTRAVERSION") != "":
        raise SystemExit(f"Tag {tag!r} does not match VERSION")
    if publishing:
        if (ROOT / ".github/release-status").read_text().strip() != "ready":
            raise SystemExit("Release held until the fixed mruby/c dependencies are available")
        floor = re.findall(
            r'^  openblink/mrubyc-esp32:\n    version: "\^(' + SEMVER
            + r')"\n    registry_url: "https://components\.espressif\.com"$',
            manifest,
            re.M,
        )
        if len(floor) != 1 or tuple(map(int, floor[0].split("."))) <= (4, 0, 0):
            raise SystemExit("Release requires a fixed production mrubyc-esp32 dependency floor")
    return version


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("tag")
    parser.add_argument("--publish", action="store_true")
    args = parser.parse_args()
    print(check_release(args.tag, args.publish))
