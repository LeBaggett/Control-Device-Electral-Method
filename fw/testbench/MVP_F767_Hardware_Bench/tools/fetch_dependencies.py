from pathlib import Path
import subprocess

VENDOR = Path(__file__).resolve().parents[1] / "Build" / "vendor"
DEPENDENCIES = {
    "hal": ("stm32f7xx-hal-driver", "e87904585ac637409e7697a1992d3ff7a7c13586"),
    "device": ("cmsis-device-f7", "52e4aad017cd5daa760cb5803f96dfa77a0d6d85"),
}


def git(directory, *args):
    return subprocess.check_output(["git", "-C", str(directory), *args], text=True).strip()


for name, (repository, revision) in DEPENDENCIES.items():
    destination = VENDOR / name
    destination.mkdir(parents=True, exist_ok=True)
    if (destination / ".git").is_dir():
        try:
            if git(destination, "rev-parse", "--verify", "--quiet", "HEAD") == revision:
                continue
        except subprocess.CalledProcessError:
            pass
    else:
        git(destination, "init", "--quiet")

    url = f"https://github.com/STMicroelectronics/{repository}.git"
    git(destination, "fetch", "--depth", "1", url, revision)
    git(destination, "checkout", "--detach", revision)
