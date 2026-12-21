import argparse
import json
import os
import re
import subprocess
from urllib.parse import urlencode
from urllib.request import Request, urlopen


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("archive")
    parser.add_argument("--staging-namespace")
    args = parser.parse_args()
    if args.staging_namespace is None:
        registry, namespace = "https://components.espressif.com", "openblink"
    else:
        if not re.fullmatch(r"[a-z0-9][a-z0-9_-]*", args.staging_namespace):
            parser.error("invalid staging namespace")
        registry = "https://components-staging.espressif.com"
        namespace = args.staging_namespace
    query = urlencode({"audience": registry})
    request = Request(
        f"{os.environ['ACTIONS_ID_TOKEN_REQUEST_URL']}&{query}",
        headers={"Authorization": f"Bearer {os.environ['ACTIONS_ID_TOKEN_REQUEST_TOKEN']}"},
    )
    with urlopen(request, timeout=10) as response:
        token = json.load(response)["value"]
    print(f"::add-mask::{token}", flush=True)
    subprocess.run(
        ["compote", "component", "upload", "--namespace", namespace,
         "--name", "openblink", "--archive", args.archive],
        env={**os.environ, "IDF_COMPONENT_API_TOKEN": token, "IDF_COMPONENT_REGISTRY_URL": registry},
        check=True,
    )
