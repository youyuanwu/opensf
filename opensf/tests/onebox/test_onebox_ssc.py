"""Check SSC client roles and Naming persistence on a single-node onebox."""

from pathlib import Path
import subprocess
import tempfile
import unittest

from onebox_client import FabricError, NamingClient
from onebox_fixture import BUILD, DisposableOnebox


E_ACCESSDENIED = 0x80070005


class SscGatewayTest(DisposableOnebox, unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        credentials = tempfile.TemporaryDirectory(prefix="opensf-onebox-")
        cls.addClassCleanup(credentials.cleanup)
        directory = Path(credentials.name)
        subprocess.run([BUILD / "test/OpenSF.OneboxCertificates"], cwd=directory, check=True, timeout=30)
        pins = {}
        for role in ("gateway", "user", "admin"):
            identity, = (directory / role).glob("*.pem")
            pins[role] = identity.stem
        cls.user = NamingClient(directory / "user", pins["user"], pins["gateway"])
        cls.admin = NamingClient(directory / "admin", pins["admin"], pins["gateway"])
        cls.setup_onebox("--ssc-gateway", directory / "gateway", pins["gateway"], pins["user"], pins["admin"])

    def test_ssc_gateway_restart(self):
        name = "fabric:/SscPersistentName"
        self.assertFalse(self.user.name_exists(name))
        with self.assertRaises(FabricError) as denied:
            self.user.create_name(name)
        self.assertEqual(denied.exception.hresult, E_ACCESSDENIED)
        self.assertFalse(self.user.name_exists(name))
        self.admin.create_name(name)
        self.assertTrue(self.user.name_exists(name))

        self.run_launcher("restart")

        self.assertTrue(self.user.name_exists(name))
        self.admin.delete_name(name)
        self.assertFalse(self.user.name_exists(name))


if __name__ == "__main__":
    unittest.main()
