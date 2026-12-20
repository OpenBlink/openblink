import argparse
import tarfile
from pathlib import PurePosixPath


EXPECTED = {
    "CMakeLists.txt", "LICENSE", "VERSION", "SECURITY.md", "idf_component.yml",
    "cmake/core_sources.cmake",
    "include/openblink/openblink.h", "include/openblink/port.h",
    "include/openblink/protocol.h", "include/openblink/vm.h",
    "samples/esp-idf/CMakeLists.txt", "samples/esp-idf/sdkconfig.defaults",
    "samples/esp-idf/main/CMakeLists.txt", "samples/esp-idf/main/main.c",
    "src/openblink.c", "src/openblink_internal.h", "src/protocol.c", "src/vm.c",
    "src/vm_control.rb", "src/vm_control_bytecode.h", "src/vm_reload.h",
    "zephyr/CMakeLists.txt", "zephyr/Kconfig", "zephyr/module.yml",
    *(f"{name}{suffix}.md" for name in ("README", "doc/integration")
      for suffix in ("", ".ja", ".zh-CN")),
}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("archive")
    args = parser.parse_args()
    files = set()
    with tarfile.open(args.archive, "r:gz") as archive:
        for member in archive:
            path = PurePosixPath(member.name)
            if path.is_absolute() or ".." in path.parts:
                raise SystemExit(f"Unsafe archive path: {member.name}")
            if member.isdir():
                continue
            if not member.isfile() or str(path) in files:
                raise SystemExit(f"Unexpected archive entry: {member.name}")
            files.add(str(path))
    if files != EXPECTED:
        raise SystemExit(f"Missing: {sorted(EXPECTED - files)}; unexpected: {sorted(files - EXPECTED)}")
    print(f"Verified core-only Registry archive: {len(files)} files")


if __name__ == "__main__":
    main()
