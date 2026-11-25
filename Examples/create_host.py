"""Generate a standalone DreamSettings example for UE 5.8 on Windows."""

import argparse
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory


EXAMPLES = Path(__file__).resolve().parent
DREAM_SETTINGS = EXAMPLES.parent
DREAM_GUI_URL = "https://github.com/kisspread/DreamGUI.git"
DREAM_GUI_REVISION = "03db9eb9ece8ba55abdb9fe36e3b1417e881472a"


def create_host(output: Path) -> None:
    if output.exists():
        raise ValueError(f"Choose a new output directory: {output}")
    if output.is_relative_to(DREAM_SETTINGS) or DREAM_SETTINGS.is_relative_to(output):
        raise ValueError("Choose an output directory outside the DreamSettings checkout.")
    git = shutil.which("git")
    if not git:
        raise RuntimeError("Install Git and make sure it is on PATH.")

    output.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix=".settings-host-", dir=output.parent) as temporary:
        host = Path(temporary) / "SettingsHost"
        shutil.copytree(EXAMPLES / "SettingsHost", host)

        dream_settings = host / "Plugins" / "DreamSettings"
        dream_settings.mkdir(parents=True)
        shutil.copy2(DREAM_SETTINGS / "DreamSettings.uplugin", dream_settings)
        shutil.copy2(DREAM_SETTINGS / "LICENSE", dream_settings)
        for name in ("Content", "Resources", "Source"):
            shutil.copytree(DREAM_SETTINGS / name, dream_settings / name)

        dream_gui = host / "Plugins" / "DreamGUI"
        dream_gui.mkdir()
        subprocess.run([git, "init", "--quiet"], cwd=dream_gui, check=True)
        subprocess.run([git, "remote", "add", "origin", DREAM_GUI_URL], cwd=dream_gui, check=True)
        subprocess.run([git, "fetch", "--depth", "1", "origin", DREAM_GUI_REVISION], cwd=dream_gui, check=True)
        subprocess.run([git, "checkout", "--quiet", "--detach", "FETCH_HEAD"], cwd=dream_gui, check=True)

        if output.exists():
            raise ValueError(f"Output directory was created during setup: {output}")
        host.rename(output)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True, help="New standalone project directory.")
    args = parser.parse_args()
    output = args.out.resolve()
    try:
        create_host(output)
    except (OSError, ValueError, RuntimeError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"Could not create the example: {error}\n")
    print(f"Open {output / 'SettingsHost.uproject'} and rebuild the project when prompted.")


if __name__ == "__main__":
    main()
