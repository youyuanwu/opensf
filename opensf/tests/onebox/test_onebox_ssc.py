"""Check SSC client roles and Naming persistence on a single-node onebox."""

from pathlib import Path
import subprocess
import tempfile
import unittest

from onebox_client import FabricError, NamingClient
from onebox_fixture import BUILD, DisposableOnebox


E_ACCESSDENIED = 0x80070005
FABRIC_E_SERVER_AUTHENTICATION_FAILED = 0x80071C44
FABRIC_E_GATEWAY_NOT_REACHABLE = 0x80071C49


class SscGatewayTest(DisposableOnebox, unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        credentials = tempfile.TemporaryDirectory(prefix="opensf-onebox-")
        cls.addClassCleanup(credentials.cleanup)
        directory = Path(credentials.name)
        subprocess.run([BUILD / "test/OpenSF.OneboxCertificates"], cwd=directory, check=True, timeout=30)
        pins = {}
        for role in ("gateway", "user", "admin", "unlisted"):
            identity, = (directory / role).glob("*.pem")
            pins[role] = identity.stem
        cls.user = NamingClient(directory / "user", pins["user"], pins["gateway"])
        cls.admin = NamingClient(directory / "admin", pins["admin"], pins["gateway"])
        cls.unlisted = NamingClient(directory / "unlisted", pins["unlisted"], pins["gateway"])
        cls.wrong_gateway = NamingClient(directory / "user", pins["user"], pins["admin"])
        cls.setup_onebox("--ssc-gateway", directory / "gateway", pins["gateway"], pins["user"], pins["admin"])

    def test_gateway_identity(self):
        with self.assertRaises(FabricError) as rejected:
            self.wrong_gateway.name_exists("fabric:/SscGatewayIdentity")
        self.assertEqual(rejected.exception.hresult, FABRIC_E_SERVER_AUTHENTICATION_FAILED)

    def test_unlisted_client(self):
        name = "fabric:/SscUnlistedClient"
        self.assertFalse(self.user.name_exists(name))
        with self.assertRaises(FabricError) as rejected:
            self.unlisted.name_exists(name)
        # The gateway closes TLS before it can send an encrypted Fabric denial.
        self.assertEqual(rejected.exception.hresult, FABRIC_E_GATEWAY_NOT_REACHABLE)
        self.assertFalse(self.user.name_exists(name))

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
        with self.assertRaises(FabricError) as denied:
            self.user.delete_name(name)
        self.assertEqual(denied.exception.hresult, E_ACCESSDENIED)
        self.assertTrue(self.user.name_exists(name))
        self.admin.delete_name(name)
        self.assertFalse(self.user.name_exists(name))


if __name__ == "__main__":
    unittest.main()
