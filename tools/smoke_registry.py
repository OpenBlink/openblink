import argparse
import re
import shutil
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from ruamel.yaml import YAML


ROOT = Path(__file__).resolve().parents[1]
PRODUCTION = "https://components.espressif.com"
STAGING = "https://components-staging.espressif.com"
VM = "openblink/mrubyc-esp32"


def registry_source(lock, name, version, registry):
    dependency = lock["dependencies"][name]
    source = dependency["source"]
    if (dependency["version"] != version or source["type"] != "service"
            or source.get("registry_url", source.get("service_url", "")).rstrip("/") != registry):
        raise SystemExit(f"Expected {name} =={version} from {registry}")
    print(f"Verified {name} =={version} from {registry}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("mode", choices=["staging", "production"])
    parser.add_argument("version")
    parser.add_argument("target", choices=["esp32", "esp32s3"])
    parser.add_argument("--namespace", default="openblink")
    args = parser.parse_args()
    if not re.fullmatch(r"[a-z0-9][a-z0-9_-]*", args.namespace):
        parser.error("invalid Registry namespace")
    if args.mode == "production" and args.namespace != "openblink":
        parser.error("production namespace must be openblink")
    registry = STAGING if args.mode == "staging" else PRODUCTION
    component = f"{args.namespace}/openblink"
    yaml = YAML(typ="safe")
    source_manifest = yaml.load(ROOT / "idf_component.yml")
    floor = source_manifest["dependencies"][VM]["version"].removeprefix("^")
    with TemporaryDirectory() as working_dir:
        project = Path(working_dir) / "consumer"
        shutil.copytree(ROOT / "samples/esp-idf", project)
        yaml.dump({"dependencies": {
            component: {"version": f"=={args.version}", "registry_url": registry},
            VM: {"version": f"=={floor}", "registry_url": PRODUCTION},
        }}, project / "main/idf_component.yml")
        subprocess.run(["idf.py", "-C", str(project), "-D", f"IDF_TARGET={args.target}", "build"], check=True)
        lock = yaml.load(project / "dependencies.lock")
        registry_source(lock, component, args.version, registry)
        registry_source(lock, VM, floor, PRODUCTION)


if __name__ == "__main__":
    main()
