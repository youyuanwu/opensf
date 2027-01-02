"""Lifecycle shared by disposable Linux onebox suites."""

import os
from pathlib import Path
import subprocess
import sys
import tempfile


REPO = Path(__file__).resolve().parents[3]
BUILD = Path(os.environ.get("OPENSF_BUILD_DIR", REPO / "out/build/linux-dev")).absolute()
ROOT = REPO / "out/onebox"


def launch(*args):
    subprocess.run([sys.executable, REPO / "opensf/onebox/onebox.py", *args], check=True)


class DisposableOnebox:
    @classmethod
    def create_identities(cls, *roles):
        credentials = tempfile.TemporaryDirectory(prefix="opensf-onebox-")
        cls.addClassCleanup(credentials.cleanup)
        directory = Path(credentials.name)
        subprocess.run([BUILD / "test/OpenSF.OneboxCertificates"], cwd=directory, check=True, timeout=30)
        pins = {}
        for role in roles:
            identity, = (directory / role).glob("*.pem")
            pins[role] = identity.stem
        return directory, pins

    @classmethod
    def setup_onebox(cls, *args):
        for binary in (BUILD / "bin/Fabric", BUILD / "bin/FabricHost"):
            if not os.access(binary, os.X_OK):
                raise FileNotFoundError(f"Build the onebox test prerequisites first: {binary}")
        # setup refuses an existing cluster. Never register cleanup before it succeeds.
        launch("setup", *args)
        cls.marker = (ROOT / ".opensf-onebox").open()
        cls.addClassCleanup(cls.marker.close)
        cls.addClassCleanup(cls.stop_and_clean)
        cls.run_launcher("start")

    @classmethod
    def check_marker(cls, command):
        if not os.path.samefile(cls.marker.fileno(), cls.marker.name):
            raise RuntimeError(f"Refusing to {command} a different onebox")

    @classmethod
    def run_launcher(cls, command):
        cls.check_marker(command)
        launch(command)

    @classmethod
    def stop_and_clean(cls):
        cls.run_launcher("stop")
        cls.run_launcher("clean")
