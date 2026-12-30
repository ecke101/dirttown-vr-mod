#!/usr/bin/env python3
"""Regenerate the VR code fingerprints from locally owned reference builds."""

import argparse
from hashlib import sha256
from pathlib import Path
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_GRP_CALL, CS_GRP_JUMP
from capstone.x86 import X86_INS_XBEGIN, X86_OP_MEM, X86_OP_IMM, X86_REG_RIP
from pefile import PE, DIRECTORY_ENTRY

# These locations are generation inputs for the verified reference executables.
# The runtime does not use them to locate a hook.
DEMO = {
    "render": 0x64CAC0, "vertex": 0xD56A60, "fragment": 0xD56B20,
    "projection": 0x6256E0, "resize": 0x6264F0, "submit": 0xE8E540,
    "analog": 0x299D80, "onFoot": 0x939CF0, "findLoader": 0x939430,
    "findDozer": 0x939810, "play1": 0x244CD0, "play2": 0x2E9E90,
    "targets": 0x626260, "sdlInit": 0xD206F0, "sdlPopulate": 0xD1B9C0,
    "drawUi": 0x120A190, "uiNewFrame": 0x1208C80,
    "syncUiScale": 0x27EC70, "setUiScale": 0xCD8590,
    "playUi": 0x264540, "finalizeUi": 0x1181BF0, "selectTool": 0x941560,
}
FULL = {
    "render": 0xBDDBC0, "vertex": 0x1376460, "fragment": 0x1376520,
    "projection": 0xBA2FC0, "resize": 0xBA57E0, "submit": 0x14AE240,
    "analog": 0x96E0, "onFoot": 0xC4C7A0, "findLoader": 0xC4B4F0,
    "findDozer": 0xC4C2A0, "play1": 0x7655A0, "play2": 0x7FFE00,
    "targets": 0xBA5550, "view": 0xBC3C50, "walkerLookup": 0xC38E40,
    "loaderLookup": 0xC37CB0, "dozerLookup": 0xC36330,
    "sdlInit": 0x13400F0, "sdlPopulate": 0x133B3C0,
    "drawUi": 0x182A550, "uiNewFrame": 0x1829040,
    "syncUiScale": 0x7B9490, "setUiScale": 0x12924C0,
    "playUi": 0x790490, "finalizeUi": 0x17A1FB0,
    "taskWidget": 0x1231AD0, "selectTool": 0xCAA520,
}
FULL_27184849 = {
    "render": 0xC243E0, "vertex": 0x13E9660, "fragment": 0x13E9720,
    "projection": 0xB9150, "resize": 0xBEB370, "submit": 0x1521580,
    "analog": 0x96A0, "onFoot": 0xC946E0, "findLoader": 0xC93830,
    "findDozer": 0xC941C0, "play1": 0x796940, "play2": 0x83A6A0,
    "targets": 0xBEB0E0, "view": 0xC094D0, "walkerLookup": 0xC809B0,
    "loaderLookup": 0xC7F810, "dozerLookup": 0xC7DA50,
    "sdlInit": 0x13B32F0, "sdlPopulate": 0x13AE5C0,
    "drawUi": 0x189D890, "uiNewFrame": 0x189C380,
    "syncUiScale": 0x7ECE60, "setUiScale": 0x1304F00,
    "playUi": 0x7C18B0, "finalizeUi": 0x18152F0,
    "taskWidget": 0x12A2A70, "selectTool": 0xCF56C0,
}
FULL_27290801 = {
    "render": 0xBE7B20, "vertex": 0x1361EE0, "fragment": 0x1361FA0,
    "projection": 0xDFD50, "resize": 0xBAB450, "submit": 0x1499E40,
    "analog": 0x10B00, "onFoot": 0xC51DA0, "findLoader": 0xC50CC0,
    "findDozer": 0xC514A0, "play1": 0x87F730, "play2": 0x915590,
    "targets": 0xBAB1C0, "view": 0xBCA610, "walkerLookup": 0xC3E320,
    "loaderLookup": 0xC3D930, "dozerLookup": 0xC3B2F0,
    "sdlInit": 0x132BB90, "sdlPopulate": 0x1326E60,
    "drawUi": 0x1816190, "uiNewFrame": 0x1814C80,
    "syncUiScale": 0x8CEB60, "setUiScale": 0x1289A20,
    "playUi": 0x899EF0, "finalizeUi": 0x178DBF0,
    "taskWidget": 0x1242120, "selectTool": 0xCAE900, "bindingDefaults": 0xA190,
}
FULL_27366926 = {
    "render": 0xC5B4A0, "vertex": 0x13D7A20, "fragment": 0x13D7AE0,
    "projection": 0xE6150, "resize": 0xC1EDD0, "submit": 0x150F980,
    "analog": 0x10C10, "onFoot": 0xCB9F80, "findLoader": 0xCBA200,
    "findDozer": 0xCB96C0, "play1": 0x8E7590, "play2": 0x980050,
    "targets": 0xC1EB40, "view": 0xC3DF90, "walkerLookup": 0xCA6120,
    "loaderLookup": 0xCA52F0, "dozerLookup": 0xCA30F0,
    "sdlInit": 0x13A16D0, "sdlPopulate": 0x139C9A0,
    "drawUi": 0x188BCD0, "uiNewFrame": 0x188A7C0,
    "syncUiScale": 0x93A420, "setUiScale": 0x12FF7C0,
    "playUi": 0x909040, "finalizeUi": 0x1803730,
    "taskWidget": 0x12B1C20, "selectTool": 0xD15E80, "bindingDefaults": 0xA1D0,
}
FULL_27489676 = {
    "render": 0xCDD8A0, "vertex": 0x14B02A0, "fragment": 0x14B0360,
    "projection": 0xEB710, "resize": 0xCA1090, "submit": 0x15E8980,
    "analog": 0x10980, "onFoot": 0xD3EEE0, "findLoader": 0xD3F160,
    "findDozer": 0xD3E5D0, "play1": 0x94E450, "play2": 0x9FF1E0,
    "targets": 0xCA0E00, "view": 0xCC0410, "walkerLookup": 0xD29500,
    "loaderLookup": 0xD28670, "dozerLookup": 0xD268B0,
    "sdlInit": 0x1479F50, "sdlPopulate": 0x1475220,
    "drawUi": 0x1964DD0, "uiNewFrame": 0x19638C0,
    "syncUiScale": 0x9B8C40, "setUiScale": 0x13D7380,
    "playUi": 0x985230, "finalizeUi": 0x18DC830,
    "taskWidget": 0x136E160, "selectTool": 0xDA5E80, "bindingDefaults": 0xA090,
}

# The loader and dozer collection searches are inlined in this build.
FULL_27535554 = {
    "render": 0xCB3B30, "vertex": 0x1450420, "fragment": 0x14504E0,
    "projection": 0xEF5F0, "resize": 0xC7B910, "submit": 0x1588B00,
    "analog": 0x106B0, "onFoot": 0xD145F0, "findLoader": 0xD147A0,
    "findDozer": 0xD11920, "play1": 0x939E30, "play2": 0x9E6D90,
    "targets": 0xC7B680, "view": 0xC9B650, "walkerLookup": 0xCFD270,
    "sdlInit": 0x141A0D0, "sdlPopulate": 0x14153A0,
    "drawUi": 0x1904F50, "uiNewFrame": 0x1903A40,
    "syncUiScale": 0x9A3D10, "setUiScale": 0x1376B30,
    "playUi": 0x969D30, "finalizeUi": 0x187C9B0,
    "taskWidget": 0x130E040, "selectTool": 0xD345C0, "bindingDefaults": 0x9AD0,
}

FULL_27700264 = {
    "render": 0xBF79E0, "vertex": 0x1325020, "fragment": 0x13250E0,
    "projection": 0xE4200, "resize": 0xBC9310, "submit": 0x145D700,
    "analog": 0xF070, "onFoot": 0xC33CB0, "findLoader": 0xC33FF0,
    "findDozer": 0xC30FE0, "play1": 0x8F8010, "play2": 0x970D10,
    "targets": 0xBC9080, "view": 0xBE8E10, "walkerLookup": 0xC26CA0,
    "sdlInit": 0x12EECB0, "sdlPopulate": 0x12E9F80,
    "drawUi": 0x17D9B50, "uiNewFrame": 0x17D8640,
    "syncUiScale": 0x94BA20, "setUiScale": 0x1242170,
    "playUi": 0x919240, "finalizeUi": 0x17515B0,
    "taskWidget": 0x11D8F30, "selectTool": 0xC41360, "bindingDefaults": 0x2130,
    "loadControls": 0x53CC0, "readFloat": 0x127AFA0,
}

# In generation order: SHA-256, routine RVAs and SDL API table RVA.
FULL_BUILDS = {
    27140130: ("2c00bcf74f0c00ba3afa26fb5290cf8ffe9e77e64d12885ad0e3b2d5cff731ee",
               FULL, 0x1AE4F60),
    27184849: ("7de2c8575898322ab337147cba25dfff372b83295862123b93fe945a0c8ca140",
               FULL_27184849, 0x1B5D040),
    27290801: ("669f09a3627b38e7ca06119b6f39a6220142ea0dd7d417cf2765d531291c73e1",
               FULL_27290801, 0x1BAFD80),
    27366926: ("c8569b9d05f75550d7adc4ef868e2826fe792bcf194290c20979ca76e01acf35",
               FULL_27366926, 0x1C29DE0),
    27489676: ("90797f31c8da8544c7fc6d7211c56e4046955430145b9b534544ecbd04bb6970",
               FULL_27489676, 0x1D18EE0),
    27535554: ("9f02cd8c62056b51927afb3ed1f094f2ffa8d0e5589c74083d604a2231cc906c",
               FULL_27535554, 0x1D19F00),
    27700264: ("e657244cd510d797dbb0f9dce853051fdbb509ecb1f228be1060a4d8a7b14dcc",
               FULL_27700264, 0x1B4B520),
}

# Each row describes a verified SDL API slot. The first two operands belong
# to its wrapper (dispatch and initialization). The last two belong to the
# built-in table writer (implementation source and paired destination store).
# MOVQ loads a relocated pointer, while LEA takes the implementation directly.
SDL_APIS = (
    ("AttachVirtualJoystick", 28, 0x34, 0x41, 0x21f, 0x236, True),
    ("BeginGPURenderPass", 32, 0x4c, 0x51, 0x25d, 0x274, True),
    ("CreateGPUTexture", 102, 0x3c, 0x41, 0x69a, 0x6b1, True),
    ("DetachVirtualJoystick", 151, 0x32, 0x41, 0x8d8, 0x999, False),
    ("EndGPURenderPass", 170, 0x34, 0x41, 0xab8, 0xacf, True),
    ("GetError", 294, 0x2d, 0x39, 0x123a, 0x1251, True),
    ("GetGPUDeviceDriver", 300, 0x34, 0x41, 0x1297, 0x12ae, True),
    ("GetGPUSwapchainTextureFormat", 303, 0x3c, 0x41, 0x120c, 0x12cd, False),
    ("GetKeyboardState", 401, 0x34, 0x41, 0x17fb, 0x18bc, False),
    ("GetWindowID", 544, 0x34, 0x41, 0x215d, 0x2174, True),
    ("GetWindowSize", 558, 0x44, 0x51, 0x2236, 0x224d, True),
    ("IsGamepad", 608, 0x32, 0x41, 0x253d, 0x2554, True),
    ("OpenJoystick", 665, 0x32, 0x41, 0x27f7, 0x28b8, False),
    ("PushEvent", 682, 0x34, 0x41, 0x29b8, 0x29cf, True),
    ("ReleaseGPUTexture", 720, 0x3c, 0x41, 0x2c05, 0x2c1c, True),
    ("SetJoystickVirtualAxis", 825, 0x43, 0x51, 0x31a7, 0x3268, False),
    ("SetJoystickVirtualButton", 827, 0x43, 0x51, 0x31c6, 0x3287, False),
    ("WaitAndAcquireGPUSwapchainTexture", 1204, 0x5a, 0x61, 0x4953, 0x496a, True),
)
ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"


class Image:
    def __init__(self, path, digest):
        data = path.read_bytes()
        if sha256(data).hexdigest() != digest:
            raise ValueError(f"{path} differs from its reference Steam build")
        self.pe = PE(data=data, fast_load=True)
        self.pe.parse_data_directories(
            directories=[DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXCEPTION"]]
        )
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.functions = {
            entry.struct.BeginAddress: entry.struct.EndAddress
            for entry in self.pe.DIRECTORY_ENTRY_EXCEPTION
        }

    def relative(self, operand):
        displacement, = struct.unpack("<i", self.pe.get_data(operand, 4))
        return operand + 4 + displacement

    def pointer(self, rva):
        pointer, = struct.unpack("<Q", self.pe.get_data(rva, 8))
        return pointer - self.base

    def fingerprint(self, start):
        end = self.functions[start]
        raw = self.pe.get_data(start, end - start)
        normalized = bytearray(raw)
        offsets = []
        decoder = Cs(CS_ARCH_X86, CS_MODE_64)
        decoder.detail = True
        decoder.skipdata = True
        for ins in decoder.disasm(raw, self.base + start):
            if not ins.id:
                continue
            offset = ins.address - self.base - start
            if any(op.type == X86_OP_MEM and op.mem.base == X86_REG_RIP for op in ins.operands):
                # RIP-relative addressing always encodes a four-byte displacement.
                if not ins.disp_offset or ins.disp_offset + 4 > ins.size:
                    raise ValueError(f"Unexpected RIP-relative encoding at {ins.address:#x}")
                offsets.append(offset + ins.disp_offset)
            if ins.group(CS_GRP_JUMP) or ins.group(CS_GRP_CALL) or ins.id == X86_INS_XBEGIN:
                if any(op.type == X86_OP_IMM and not self.base + start <= op.imm < self.base + end
                       for op in ins.operands):
                    if ins.imm_size != 4:
                        raise ValueError(f"Unexpected relative branch at {ins.address:#x}")
                    offsets.append(offset + ins.imm_offset)

        previous_end = 0
        mask = []
        for offset in offsets:
            if offset < previous_end:
                raise ValueError("Overlapping relocatable operands")
            skips, delta = divmod(offset - previous_end, 63)
            mask.extend("/" * skips)
            mask.append(ALPHABET[delta])
            normalized[offset:offset + 4] = bytes(4)
            previous_end = offset + 4
        return len(raw), sha256(normalized).hexdigest(), "".join(mask)


def emit_signature(name, signature):
    size, digest, mask = signature
    print(f"inline constexpr CodeSignature {name}{{{size},")
    print(f'    "{digest}",')
    lines = [f'    "{mask[i:i+92]}"' for i in range(0, len(mask), 92)]
    print("\n".join(lines or ["    {}"]) + "};\n")


def emit_changes(build, image, routines, baseline):
    code = {name: image.fingerprint(rva) for name, rva in routines.items()}
    for name, signature in code.items():
        if signature == baseline.get(name):
            continue
        if name in ("sdlInit", "sdlPopulate"):
            raise ValueError(f"SDL table initialization changed in build {build}")
        emit_signature(f"build{build}" + name[0].upper() + name[1:] + "Code", signature)
    return code


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("demo", type=Path, help="Dirt Town Demo Steam build 26690600")
    for build in FULL_BUILDS:
        key = "full" if build == 27140130 else f"full_{build}"
        parser.add_argument(key, type=Path, help=f"Dirt Town Steam build {build}")
    paths = vars(parser.parse_args())
    demo = Image(paths.pop("demo"), "d8fddd701778b9c4e19ffeedc68243d49bac983c87e6900cc6d14f6997c0e898")
    images = {}
    for build, (digest, routines, table) in FULL_BUILDS.items():
        key = "full" if build == 27140130 else f"full_{build}"
        images[build] = (Image(paths[key], digest), routines, table)
    full = images[27140130][0]
    demo_code = {name: demo.fingerprint(rva) for name, rva in DEMO.items()}
    full_code = {name: full.fingerprint(rva) for name, rva in FULL.items()}
    builds = [str(build) for build in FULL_BUILDS]
    build_list = ", ".join(builds[:-1]) + " and " + builds[-1]
    print(f"""#pragma once

// Generated from Demo build 26690600 and full-game builds {build_list}.
// The masks skip four-byte RIP-relative operands and branches leaving a
// function. All other bytes, including stack/object offsets and branches
// inside the function, participate in the hash.
namespace dtvr {{""")
    common = {name for name, code in demo_code.items() if full_code.get(name) == code}
    for name in demo_code:
        if name in common:
            emit_signature(name + "Code", demo_code[name])
    for edition, code in (("demo", demo_code), ("full", full_code)):
        for name, signature in code.items():
            if name not in common:
                emit_signature(edition + name[0].upper() + name[1:] + "Code", signature)

    if not {"sdlInit", "sdlPopulate"} <= common:
        raise ValueError("SDL table initialization differs between the reference builds")
    # 27184849 and 27290801 both use the original full game as baseline.
    previous = full_code
    for build, (image, routines, _) in images.items():
        if build != 27140130:
            baseline = full_code if build == 27290801 else previous
            previous = emit_changes(build, image, routines, baseline)
    rows = []
    identities = set()
    for name, slot, dispatch, initialize, source, store, indirect in SDL_APIS:
        profiles = []
        for image, routines, table in ((demo, DEMO, 0x1470280), *images.values()):
            init, populate = routines["sdlInit"], routines["sdlPopulate"]
            wrapper = image.pointer(table + slot * 8)
            if (image.relative(init + 0x106) != table or image.relative(init + 0xa8) != table
                    or image.relative(init + 0x119) != populate
                    or image.relative(wrapper + dispatch) != table + slot * 8
                    or image.relative(wrapper + initialize) != init
                    or image.relative(populate + store) != table + (slot & ~1) * 8):
                raise ValueError(f"Unexpected SDL table wiring for {name}")
            target = image.relative(populate + source)
            implementation = image.pointer(target) if indirect else target
            profiles.append((image.fingerprint(wrapper), image.fingerprint(implementation)))
        wrapper_code, implementation_code = profiles[0]
        if len(set(profiles)) != 1 or implementation_code in identities:
            raise ValueError(f"SDL implementation identity is ambiguous for {name}")
        identities.add(implementation_code)
        emit_signature(f"sdl{name}Wrapper", wrapper_code)
        emit_signature(f"sdl{name}Impl", implementation_code)
        rows.append(f'    {{"SDL_{name}", SdlSlot::{name}, {dispatch:#x}, {initialize:#x}, '
                    f'{source:#x}, {store:#x}, {str(indirect).lower()},\n'
                    f'     sdl{name}Wrapper, sdl{name}Impl}}')
    print("inline constexpr SdlApiSignature sdlApis[]{")
    print(",\n".join(rows) + "};\n")
    print("} // namespace dtvr")


if __name__ == "__main__":
    main()
