"""Verify the CPack archive and consume the SDK from a temporary location."""

import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def run(*args, cwd=None):
    subprocess.run(args, cwd=cwd, check=True)


def verify(folder, generator):
    archives = [*folder.glob("*.zip"), *folder.glob("*.tar.gz")]
    if len(archives) != 1:
        raise SystemExit(f"Expected one archive in {folder}, found {len(archives)}")
    archive = archives[0]
    checksum = archive.with_name(archive.name + ".sha256")
    expected = checksum.read_text(encoding="utf-8").split()[0].lower()
    if hashlib.sha256(archive.read_bytes()).hexdigest() != expected:
        raise SystemExit("Archive SHA-256 mismatch")

    if os.getenv("GITHUB_REF_TYPE") == "tag":
        tag = os.environ["GITHUB_REF_NAME"]
        if not archive.name.startswith(f"libtitan-{tag[1:]}-"):
            raise SystemExit(f"Tag {tag} must match the CMake project version")

    with tempfile.TemporaryDirectory(prefix="Titan SDK ") as temp:
        root = Path(temp)
        run("cmake", "-E", "tar", "xf", archive, cwd=root)
        prefixes = list(root.iterdir())
        if len(prefixes) != 1 or not prefixes[0].is_dir():
            raise SystemExit("Expected one SDK directory in archive")
        sdk = prefixes[0]
        for path in ["include/Titan/Titan.hpp", "share/Titan/LICENSE"]:
            if not (sdk / path).is_file():
                raise SystemExit(f"Missing {path}")
        build = root / "consumer-build"
        run("cmake", "-S", Path(__file__).resolve().parent, "-B", build,
            "-G", generator, "-DCMAKE_BUILD_TYPE=Release", f"-DSDK_ROOT={sdk}")
        run("cmake", "--build", build, "--config", "Release")
        run("ctest", "--test-dir", build, "-C", "Release",
            "--output-on-failure", "--no-tests=error")
        print(f"Verified {archive.name}")


if __name__ == "__main__":
    verify(Path(sys.argv[1]).resolve(), sys.argv[2])
