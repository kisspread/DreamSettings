"""Install the selected DreamSettings upscaler companions into a UE 5.8 project."""

import argparse
import hashlib
import json
import os
import shutil
import sys
import tempfile
import urllib.error
import urllib.request
import zipfile
from pathlib import Path


HERE = Path(__file__).resolve().parent


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def default_cache_dir():
    local_app_data = os.environ.get("LOCALAPPDATA")
    root = Path(local_app_data) if local_app_data else Path.home() / "AppData" / "Local"
    return root / "DreamSettings" / "Upscalers"


def filesystem_path(path):
    """Windows SDKs contain paths that can exceed MAX_PATH after installation."""
    absolute = str(path.resolve())
    if os.name != "nt" or absolute.startswith("\\\\?\\"):
        return Path(absolute)
    if absolute.startswith("\\\\"):
        return Path("\\\\?\\UNC\\" + absolute[2:])
    return Path("\\\\?\\" + absolute)


def display_path(path):
    value = str(path)
    if value.startswith("\\\\?\\UNC\\"):
        return "\\\\" + value[8:]
    return value.removeprefix("\\\\?\\")


def verify_archive(path, package):
    if not path.is_file() or path.stat().st_size != package["size"]:
        raise ValueError(f"Archive missing or wrong size: {display_path(path)}. Expected {package['name']}.")
    with path.open("rb") as stream:
        checksum = hashlib.file_digest(stream, "sha256").hexdigest()
    if checksum != package["sha256"]:
        raise ValueError(f"SHA-256 mismatch: {display_path(path)}. Replace it with the official {package['name']}.")


def obtain_archive(package, cache, local_archive):
    if local_archive:
        verify_archive(local_archive, package)
        return local_archive

    archive = cache / package["name"]
    if archive.exists():
        verify_archive(archive, package)
        return archive

    cache.mkdir(parents=True, exist_ok=True)
    print(f"Downloading {package['name']} to {display_path(cache)}", flush=True)
    try:
        with tempfile.TemporaryDirectory(prefix=".download-", dir=cache) as temp:
            partial = Path(temp) / archive.name
            with urllib.request.urlopen(package["url"], timeout=60) as response, partial.open("xb") as output:
                shutil.copyfileobj(response, output, length=1024 * 1024)
            verify_archive(partial, package)
            partial.replace(archive)
    except (OSError, urllib.error.URLError, ValueError) as error:
        raise ValueError(
            f"Couldn't download and verify {archive.name}: {error}\n"
            f"Get the matching archive from {package['download_page']} and pass --archive <zip>."
        ) from error
    return archive


def needs_install(target, validate):
    if not os.path.lexists(target):
        return True
    try:
        validate(target)
    except (OSError, ValueError) as error:
        raise ValueError(
            f"Found an existing installation at {display_path(target)}: {error}\n"
            "It was preserved. If you want the locked version, move that folder out of the plugin "
            "search paths after reviewing it, then rerun the installer."
        ) from error
    print(f"Using existing {display_path(target)}")
    return False


def verify_sdk(target, spec):
    descriptor = read_json(target / f"{target.name}.uplugin")
    for key, expected in spec["descriptor"].items():
        if descriptor.get(key) != expected:
            raise ValueError(f"Expected {key}={expected!r}, found {descriptor.get(key)!r}.")
    for relative in spec["required"]:
        if not (target / relative).is_file():
            raise ValueError(f"Missing {relative}.")


def companion_files(source):
    descriptor = source / f"{source.name}.uplugin"
    return [descriptor, *sorted(path for path in (source / "Source").rglob("*") if path.is_file())]


def verify_companion(target, sources):
    for source in companion_files(sources):
        relative = source.relative_to(sources)
        installed = target / relative
        if source.suffix == ".uplugin":
            same = read_json(source) == read_json(installed)
        else:
            # Windows Git checkouts may use CRLF.
            same = source.read_text(encoding="utf-8-sig") == installed.read_text(encoding="utf-8-sig")
        if not same:
            raise ValueError(f"Companion source differs: {relative}.")


def stage_companion(target, source):
    for file in companion_files(source):
        output = target / file.relative_to(source)
        output.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(file, output)
    shutil.copyfile(HERE.parents[1] / "LICENSE", target / "LICENSE")


def write_member(archive, entry, root, relative):
    parts = relative.split("/")
    if any(part in ("", ".", "..") or "\\" in part or ":" in part for part in parts):
        raise ValueError(f"Unsafe archive member: {entry.filename}")
    output = root.joinpath(*parts)
    if not output.resolve().is_relative_to(root.resolve()):
        raise ValueError(f"Unsafe archive member: {entry.filename}")
    output.parent.mkdir(parents=True, exist_ok=True)
    with archive.open(entry) as source, output.open("xb") as destination:
        shutil.copyfileobj(source, destination, length=1024 * 1024)


def stage_sdk(staged, package, missing, archive_path):
    with zipfile.ZipFile(archive_path) as archive:
        entries = archive.infolist()
        for name in missing:
            spec = package["plugins"][name]
            prefix = spec["prefix"]
            target = staged / name
            target.mkdir()
            for entry in entries:
                if not entry.filename.startswith(prefix) or entry.is_dir():
                    continue
                relative = entry.filename[len(prefix):]
                if "intermediate" in relative.lower().split("/") or relative.lower().endswith(".pdb"):
                    continue
                write_member(archive, entry, target, relative)
            for source, destination in package.get("notices", {}).items():
                plugin, relative = destination.split("/", 1)
                if plugin == name:
                    write_member(archive, archive.getinfo(source), target, relative)
            verify_sdk(target, spec)


def publish(staged, plugins):
    plugins.mkdir(exist_ok=True)
    installed = []
    try:
        for source in sorted(staged.iterdir()):
            target = plugins / source.name
            if os.path.lexists(target):
                raise ValueError(f"Another process created {display_path(target)}. Existing files were preserved.")
            source.rename(target)
            installed.append(target)
    except BaseException:
        for target in reversed(installed):
            target.rename(staged / target.name)
        raise

    for target in installed:
        print(f"Installed {display_path(target)}")


def main():
    lock = read_json(HERE / "upscalers.lock.json")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--project", required=True, type=Path, help="Consuming project's .uproject file")
    parser.add_argument("--vendor", required=True, action="append", choices=lock, help="Vendor to install. Repeat for more than one.")
    parser.add_argument("--cache-dir", default=default_cache_dir(), type=Path, help="Directory for official ZIPs (default: %%LOCALAPPDATA%%/DreamSettings/Upscalers)")
    parser.add_argument("--archive", type=Path, help="Use a local matching official ZIP with a single --vendor")
    args = parser.parse_args()
    vendors = list(dict.fromkeys(args.vendor))
    if args.archive and len(vendors) != 1:
        parser.error("--archive requires a single vendor")
    if args.project.suffix.lower() != ".uproject" or not args.project.is_file():
        parser.error("--project must point to an existing .uproject")

    try:
        project = filesystem_path(args.project)
        plugins = project.parent / "Plugins"
        cache = filesystem_path(args.cache_dir)
        local_archive = filesystem_path(args.archive) if args.archive else None
        plans = []
        for vendor in vendors:
            package = lock[vendor]
            name = package["adapter"]
            companion = HERE / name
            missing_companion = needs_install(plugins / name, lambda target: verify_companion(target, companion))
            missing_sdks = [
                name for name, spec in package["plugins"].items()
                if needs_install(plugins / name, lambda target: verify_sdk(target, spec))
            ]
            plans.append((package, companion, missing_companion, missing_sdks))

        with tempfile.TemporaryDirectory(prefix=".dreamsettings-upscalers-", dir=project.parent) as temp:
            staged = Path(temp)
            for package, companion, missing_companion, missing_sdks in plans:
                if missing_sdks or local_archive:
                    archive = obtain_archive(package, cache, local_archive)
                    stage_sdk(staged, package, missing_sdks, archive)
                if missing_companion:
                    stage_companion(staged / companion.name, companion)
            if any(staged.iterdir()):
                publish(staged, plugins)
    except (OSError, ValueError, zipfile.BadZipFile, KeyError) as error:
        print(f"Installation failed: {error}", file=sys.stderr)
        return 1

    enabled = [name for vendor in vendors for name in [*lock[vendor]["plugins"], lock[vendor]["adapter"]]]
    print("Enable the selected plugins in your project: " + ", ".join(enabled))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
