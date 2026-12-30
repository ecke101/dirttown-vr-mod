"""Exercise the shipped binary and cache without Python on its PATH."""
import configparser
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

from tools.bundle import BINARY_NAMES,bundle,payload_files

ROOT=Path(__file__).resolve().parents[1]
BINARY=ROOT/'.local/vr/bin'/('dirttown-vr.exe' if sys.platform=='win32' else 'dirttown-vr')
FULL_27290801 = '669f09a3627b38e7ca06119b6f39a6220142ea0dd7d417cf2765d531291c73e1'
FULL_27366926 = 'c8569b9d05f75550d7adc4ef868e2826fe792bcf194290c20979ca76e01acf35'
FULL_27489676 = '90797f31c8da8544c7fc6d7211c56e4046955430145b9b534544ecbd04bb6970'
FULL_27535554 = '9f02cd8c62056b51927afb3ed1f094f2ffa8d0e5589c74083d604a2231cc906c'
FULL_27700264 = 'e657244cd510d797dbb0f9dce853051fdbb509ecb1f228be1060a4d8a7b14dcc'


@unittest.skipUnless(BINARY.is_file(),'Build the native launcher first')
class NativeLauncherTests(unittest.TestCase):
    def setUp(self):
        temporary=tempfile.TemporaryDirectory();self.addCleanup(temporary.cleanup)
        self.root=Path(temporary.name)/'å space $()';self.root.mkdir()
        self.bin=self.root/'payload';self.bin.mkdir()
        for name in BINARY_NAMES:(self.bin/name).write_bytes(b'fixture '+name.encode())
        for name in ('README.rst','LICENSE','controls.example.ini'):(self.root/name).write_text('fixture '+name)
        (self.root/'VERSION').write_text('0.2.0');(self.root/'licenses').mkdir();(self.root/'licenses/test.txt').write_text('fixture')
        self.app=self.root/BINARY.name;bundle(BINARY,self.app,self.root,self.bin)
        self.env=dict(os.environ,PATH=str(self.root/'no-python'),XDG_CONFIG_HOME=str(self.root/'config'),
                      XDG_CACHE_HOME=str(self.root/'cache'),XDG_STATE_HOME=str(self.root/'state'),LOCALAPPDATA=str(self.root/'appdata'))

    def call(self,*args,success=True):
        report=self.root/'report.json';report.unlink(missing_ok=True)
        result=subprocess.run([str(self.app),*args,'--report',str(report)],env=self.env,cwd=self.root,capture_output=True,timeout=30)
        if success:self.assertEqual(result.returncode,0,result.stderr.decode(errors='replace'))
        else:self.assertNotEqual(result.returncode,0)
        return json.loads(report.read_text(encoding='utf-8')) if report.exists() else result

    def test_native_self_checks_without_python(self):
        result=subprocess.run([str(self.app),'self-test'],env=self.env,capture_output=True,timeout=30)
        self.assertEqual(result.returncode,0,result.stderr.decode(errors='replace'))

    def test_option_values_are_not_parsed_as_commands(self):
        self.assertEqual(self.call('prepare','--game','self-test')['settings']['game'],'self-test')

    def test_dozer_stick_swap_is_opt_in(self):
        (self.root / 'controls.example.ini').write_bytes((ROOT / 'controls.example.ini').read_bytes())
        bundle(BINARY, self.app, self.root, self.bin)
        controls = Path(self.call('prepare')['config']) / 'controls.ini'
        settings = configparser.ConfigParser()
        settings.read(controls, encoding='utf-8')
        self.assertFalse(settings.getboolean('controls', 'dozer_blade_on_left'))
        controls.write_text('[controls]\ndozer_blade_on_left=1\n', encoding='utf-8')
        self.call('prepare')
        self.assertEqual(controls.read_text(encoding='utf-8'), '[controls]\ndozer_blade_on_left=1\n')

    def test_antialiasing_defaults_off_and_preserves_opt_in(self):
        result=self.call('prepare')
        self.assertFalse(result['settings']['antialiasing'])
        config=Path(result['config'])/'config.json'
        settings=json.loads(config.read_text(encoding='utf-8'))
        settings['antialiasing']=True
        config.write_text(json.dumps(settings),encoding='utf-8')
        self.assertTrue(self.call('prepare')['settings']['antialiasing'])

    def test_rendering_modes_default_off_and_accept_cli_overrides(self):
        settings = self.call('prepare')['settings']
        self.assertFalse(settings['alternate_eyes'])
        self.assertFalse(settings['dynamic_resolution'])
        self.assertEqual(settings['foveation'], 'off')
        settings = self.call('prepare', '--alternate-eyes', '--dynamic-resolution',
                             '--foveation', 'tracked')['settings']
        self.assertTrue(settings['alternate_eyes'])
        self.assertTrue(settings['dynamic_resolution'])
        self.assertEqual(settings['foveation'], 'tracked')
        self.assertFalse(settings['horizon_lock'])
        self.assertTrue(self.call('prepare', '--horizon-lock')['settings']['horizon_lock'])
        self.assertFalse(self.call('prepare', '--no-horizon-lock')['settings']['horizon_lock'])
        self.assertFalse(settings['disable_seat_travel'])
        self.assertTrue(self.call('prepare', '--disable-seat-travel')['settings']['disable_seat_travel'])
        self.assertFalse(self.call('prepare', '--seat-travel')['settings']['disable_seat_travel'])
        invalid = self.call('prepare', '--foveation', 'invalid', success=False)
        self.assertIn('Foveation must be off, fixed or tracked', invalid['error'])

    @unittest.skipIf(sys.platform=='win32','XDG directories are Linux-only')
    def test_invalid_xdg_directories_use_home_defaults(self):
        home=self.root/'home';home.mkdir()
        self.env['HOME']=str(home)
        for value in ('','relative-path'):
            with self.subTest(value=value):
                for name in ('XDG_CONFIG_HOME','XDG_CACHE_HOME','XDG_STATE_HOME'):
                    self.env[name]=value
                result=self.call('prepare')
                self.assertEqual(Path(result['config']),home/'.config/dirttown-vr-mod')
                self.assertEqual(Path(result['cache']).parent,home/'.cache/dirttown-vr-mod')
                self.assertEqual(Path(result['logs']),home/'.local/state/dirttown-vr-mod/logs')

    def test_single_file_extracts_and_repairs_corrupt_cache(self):
        result=self.call('prepare');cache=Path(result['cache'])
        dll=cache/'bin/dirttown-vr.dll';expected=(self.bin/'dirttown-vr.dll').read_bytes()
        self.assertEqual(dll.read_bytes(),expected)
        dll.write_bytes(b'corrupt');self.call('prepare');self.assertEqual(dll.read_bytes(),expected)
        self.assertEqual((cache/'licenses/test.txt').read_text(),'fixture')

    def test_imports_old_preferences_and_controls_once(self):
        legacy=self.root/'.local';legacy.mkdir()
        settings={'game':str(self.root/'My Game'),'scale':1.0,'controllers':False,'antialiasing':False,'graphics':'d3d11'}
        (legacy/'config.json').write_text(json.dumps(settings));(legacy/'controls.ini').write_text('[controls]\ndeadzone=0.2\n')
        result=self.call('prepare');config=Path(result['config'])
        self.assertEqual(result['settings']['scale'],1.0);self.assertFalse(result['settings']['controllers'])
        self.assertEqual((config/'controls.ini').read_text(),'[controls]\ndeadzone=0.2\n')
        (legacy/'config.json').write_text('{}');self.assertEqual(self.call('prepare')['settings']['scale'],1.0)

    def test_corrupt_embedded_payload_is_rejected(self):
        image=bytearray(self.app.read_bytes());index_size,payload_size,_=struct.unpack('<QQ8s',image[-24:])
        index=json.loads(image[-24-index_size:-24]);entry=next(i for i in index['files'] if i['name']=='bin/dirttown-vr.dll')
        image[len(image)-24-payload_size+entry['offset']]^=0xff;self.app.write_bytes(image)
        result=self.call('prepare',success=False);self.assertIn('Corrupt embedded VR file',result['error'])

    def test_payload_cannot_extract_outside_its_cache(self):
        files=payload_files(self.root,self.bin);files['../escaped.txt']=self.root/'README.rst'
        with patch('tools.bundle.payload_files',return_value=files):bundle(BINARY,self.app,self.root,self.bin)
        result=self.call('prepare',success=False);self.assertIn('Invalid embedded file name',result['error'])
        self.assertFalse((self.root/'escaped.txt').exists())

    def test_unsupported_game_is_rejected_without_changes(self):
        game=self.root/'Game';game.mkdir();exe=game/'dirttown.exe';exe.write_bytes(b'unknown game')
        result=self.call('launch','--game',str(game),success=False)
        self.assertIn('Unsupported game executable',result['error']);self.assertEqual(exe.read_bytes(),b'unknown game')

    @unittest.skipUnless(os.environ.get('DTVR_TEST_FULL_EXE'), 'requires the reference full game')
    def test_sdl_slot_identity(self):
        from pefile import PE

        reference = Path(os.environ['DTVR_TEST_FULL_EXE']).read_bytes()
        # SDL's table and initializer data moved independently of the renderer.
        builds = {
            '2c00bcf74f0c00ba3afa26fb5290cf8ffe9e77e64d12885ad0e3b2d5cff731ee':
                (0x1ae4f60, 0x1c2e5d8, 0x1c2eee8),
            '7de2c8575898322ab337147cba25dfff372b83295862123b93fe945a0c8ca140':
                (0x1b5d040, 0x1cafa58, 0x1cb0368),
            FULL_27290801: (0x1bafd80, 0x1ce09f8, 0x1ce1308),
            FULL_27366926: (0x1c29de0, 0x1d624f8, 0x1d62e08),
            FULL_27489676: (0x1d18ee0, 0x1e5e3d8, 0x1e5ece8),
            FULL_27535554: (0x1d19f00, 0x1e5e5f8, 0x1e5ef08),
            FULL_27700264: (0x1b4b520, 0x1c3ba98, 0x1c3c3a8),
        }
        digest = hashlib.sha256(reference).hexdigest()
        self.assertIn(digest, builds, 'Expected a supported reference full game')
        table, attach, is_gamepad = builds[digest]
        pe = PE(data=reference, fast_load=True)
        self.addCleanup(pe.close)
        game = self.root / 'Game'
        game.mkdir()
        # The first pairs are equal-fingerprint wrappers. The last pair are
        # implementation pointers used by the built-in SDL table initializer.
        cases = [
            (table + 151 * 8, table + 608 * 8, 'Unexpected SDL_DetachVirtualJoystick target'),
            (table + 608 * 8, table + 665 * 8, 'Unexpected SDL_IsGamepad target'),
            (table + 28 * 8, table + 401 * 8, 'Unexpected SDL_AttachVirtualJoystick target'),
            (attach, is_gamepad, 'Changed SDL_AttachVirtualJoystick'),
        ]
        for first, second, error in cases:
            with self.subTest(error=error):
                a, b = (pe.get_offset_from_rva(rva) for rva in (first, second))
                image = bytearray(reference)
                image[a:a+8], image[b:b+8] = image[b:b+8], image[a:a+8]
                (game / 'dirttown.exe').write_bytes(image)
                result = self.call('hook-test', '--game', str(game), success=False)
                self.assertIn(error, result['error'])

    @unittest.skipUnless(os.environ.get('DTVR_TEST_FULL_EXE'), 'requires the reference full game')
    def test_vehicle_binding_channels(self):
        from pefile import PE

        reference = Path(os.environ['DTVR_TEST_FULL_EXE']).read_bytes()
        # Default binding rows grew to 0x70 bytes in staging3 and 0x78 in staging5.
        builds = {
            FULL_27290801: (0x1BC4AC0, 0x680, 0x1318),
            FULL_27366926: (0x1C3EA80, 0x680, 0x1318),
            FULL_27489676: (0x1D2DCC0, 0x700, 0x1420),
            FULL_27535554: (0x1D2EC00, 0x700, 0x1420),
            FULL_27700264: (0x1B5ECE0, 0x7F8, 0x16F8),
        }
        digest = hashlib.sha256(reference).hexdigest()
        if digest not in builds:
            self.skipTest('requires a build with grouped vehicle bindings')
        table, lift, steer = builds[digest]
        pe = PE(data=reference, fast_load=True)
        self.addCleanup(pe.close)
        game = self.root / 'Game'
        game.mkdir()
        for row, name in ((lift, 'loader.lift'), (steer, 'dozer.steer')):
            with self.subTest(binding=name):
                image = bytearray(reference)
                image[pe.get_offset_from_rva(table + row + 0x2a)] ^= 1
                (game / 'dirttown.exe').write_bytes(image)
                result = self.call('hook-test', '--game', str(game), success=False)
                self.assertIn('Changed vehicle binding: ' + name, result['error'])
        if digest == FULL_27700264:
            for offset, name in ((0x47D, 'binding initializer'), (0x106, 'grouped bindings'),
                                 (0x26F, 'ungrouped bindings')):
                with self.subTest(target=name):
                    image = bytearray(reference)
                    image[pe.get_offset_from_rva(0xF070 + offset)] ^= 8
                    (game / 'dirttown.exe').write_bytes(image)
                    result = self.call('hook-test', '--game', str(game), success=False)
                    self.assertIn(f'Unexpected {name} target', result['error'])

    @unittest.skipUnless(os.environ.get('DTVR_TEST_FULL_EXE'), 'requires the reference full game')
    def test_vehicle_lookup_identity(self):
        from pefile import PE

        reference = Path(os.environ['DTVR_TEST_FULL_EXE']).read_bytes()
        # Nearby machine lookups have identical fingerprints. Redirecting a
        # masked call or jump to one of them must still fail validation.
        builds = {
            FULL_27290801: (0x899EF0 + 0x66F7, 0xC51BE0, 0xC50CC0 + 0x39, 0xC3B2F0, None),
            FULL_27366926: (0x909040 + 0x6917, 0xCB96A0, 0xCBA200 + 0x39, 0xCA52F0, 0xCA4EB0),
            FULL_27489676: (0x985230 + 0x6BC0, 0xD3E5B0, 0xD3F160 + 0x39, 0xD28670, 0xD28230),
            # Vehicle searches are inline. The walker still calls a separate lookup.
            FULL_27535554: (0x969D30 + 0x8490, 0xD110B0, 0xD145F0 + 0x43, 0xD11920, None),
            # The walker lookup is now reached through tool selection.
            FULL_27700264: (0x919240 + 0x861F, 0xC30770, 0xC41360 + 0x5E, 0xC30FE0, None),
        }
        digest = hashlib.sha256(reference).hexdigest()
        if digest not in builds:
            self.skipTest('requires a build with a seated dozer check')
        dozer, wrong_dozer, lookup, wrong_lookup, second_lookup = builds[digest]
        pe = PE(data=reference, fast_load=True)
        self.addCleanup(pe.close)
        game = self.root / 'Game'
        game.mkdir()
        inline_fields = {
            FULL_27535554: (0xD147A0, 0x1DD, 0xD11920),
            FULL_27700264: (0xC33FF0, 0x1CD, 0xC30FE0),
        }
        for operand, target, error in (
                (dozer, wrong_dozer, 'Unexpected seated dozer lookup target'),
                (lookup, wrong_lookup, 'Changed walker collection lookup' if digest in inline_fields
                 else 'Unexpected second loader collection target')):
            with self.subTest(error=error):
                image = bytearray(reference)
                struct.pack_into('<i', image, pe.get_offset_from_rva(operand), target - operand - 4)
                (game / 'dirttown.exe').write_bytes(image)
                result = self.call('hook-test', '--game', str(game), success=False)
                self.assertIn(error, result['error'])

        if digest in inline_fields:
            loader, second, dozer_search = inline_fields[digest]
            for operand, name in ((loader + 0x26, 'loader'), (loader + second, 'loader'),
                                  (dozer_search + 6, 'dozer')):
                with self.subTest(field=hex(operand)):
                    image = bytearray(reference)
                    image[pe.get_offset_from_rva(operand)] ^= 8
                    (game / 'dirttown.exe').write_bytes(image)
                    result = self.call('hook-test', '--game', str(game), success=False)
                    self.assertIn(f'Missing {name} lookup', result['error'])
        elif second_lookup is not None:
            # The second collection now has its own copy of the lookup code.
            image = bytearray(reference)
            image[pe.get_offset_from_rva(second_lookup)] ^= 1
            (game / 'dirttown.exe').write_bytes(image)
            result = self.call('hook-test', '--game', str(game), success=False)
            self.assertIn('Changed second loader collection lookup', result['error'])
