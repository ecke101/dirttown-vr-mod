#!/usr/bin/env python3
"""Check a Dirt Town update and prepare local hook candidates for manual review."""

import argparse
from bisect import bisect_right
from collections import Counter, defaultdict
from contextlib import redirect_stdout
from difflib import unified_diff
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
CACHE = ROOT / ".local/game-builds"
LAUNCHER = ROOT / ".local/vr/bin" / ("dirttown-vr.exe" if os.name == "nt" else "dirttown-vr")


def steam_game():
    roots = [Path.home() / ".local/share/Steam", Path.home() / ".steam/steam"]
    if os.name == "nt":
        roots = [Path(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)")) / "Steam"]
    for root in roots:
        game = root / "steamapps/common/Dirt Town"
        if (game / "dirttown.exe").is_file():
            return game
    raise ValueError("Dirt Town not found in the default Steam library. Supply --game DIR.")


def installed_build(exe):
    manifest = exe.parent.parent.parent / "appmanifest_5275590.acf"
    if exe.parent.parent.name.lower() != "common" or not manifest.is_file():
        return None
    fields = {k.lower(): v for k, v in re.findall(r'"(\w+)"\s*"([^"]*)"', manifest.read_text())}
    if fields.get("installdir", "").lower() != exe.parent.name.lower():
        return None
    if fields.get("stateflags") != "4":
        raise ValueError("Steam does not report a fully installed build. Finish the update first.")
    return int(fields.get("buildid", ""))


def hook_test(game):
    if not LAUNCHER.is_file():
        raise ValueError("Run tools/build_vr.py first, or use --compare-only.")
    with tempfile.TemporaryDirectory() as temp:
        report = Path(temp) / "hook.json"
        result = subprocess.run([str(LAUNCHER), "hook-test", "--game", str(game),
                                 "--report", str(report)], timeout=120)
        status = json.loads(report.read_text(encoding="utf-8"))
    if result.returncode == 0 and status.get("exit_code") == 0:
        return True
    if status.get("error", "").startswith("Unsupported game executable."):
        return False
    raise ValueError("Hook test failed outside signature validation. Check the launcher logs.")


def mask_offsets(mask, alphabet):
    pos = 0
    for char in mask:
        pos += alphabet.index(char)
        if char != "/":
            yield pos
            pos += 4


def masked_hash(raw, offsets):
    code = bytearray(raw)
    for pos in offsets:
        code[pos:pos + 4] = bytes(4)
    return sha256(code).hexdigest()


def anchors(raw, offsets):
    # Sample independent runs between relocations. Limit full-image scans for large functions.
    spans = []
    start = 0
    for end in [*offsets, len(raw)]:
        for i in range(start, end - 9, 20):
            spans.append(raw[i:min(i + 20, end)])
        start = end + 4
    spans = list(dict.fromkeys(spans))
    if len(spans) <= 20:
        return spans
    return [spans[i * len(spans) // 20] for i in range(20)]


def ranked_matches(scores):
    ranked = scores.most_common()
    if not ranked or ranked[0][1] < 2:
        return []
    # Keep close alternatives ambiguous. Never pick the first of several lookalikes.
    return [addr for addr, score in ranked if score >= ranked[0][1] * 0.75]


def instructions(image, rva, decoder):
    data = image.pe.get_data(rva, image.functions[rva] - rva)
    return decoder.disasm_lite(data, rva)


def shape(image, rva, decoder):
    return [(op, re.sub(r"0x[0-9a-f]+", "#", args))
            for _, _, op, args in instructions(image, rva, decoder)]


class Matcher:
    def __init__(self, image, decoder):
        self.image = image
        self.decoder = decoder
        self.starts = sorted(image.functions)
        self.by_size = defaultdict(list)
        for start, end in image.functions.items():
            self.by_size[end - start].append(start)
        self.sections = [(s.VirtualAddress, s.get_data()) for s in image.pe.sections
                         if s.Characteristics & 0x20000000]

    def owners(self, part):
        owners = set()
        for base, code in self.sections:
            for hit in re.finditer(re.escape(part), code):
                addr = base + hit.start()
                i = bisect_right(self.starts, addr)
                if i and addr + len(part) <= self.image.functions[self.starts[i - 1]]:
                    owners.add(self.starts[i - 1])
                if len(owners) > 8:
                    return set()
        return owners

    def find(self, old, rva, signature, alphabet, callees):
        size, digest, mask = signature
        offsets = list(mask_offsets(mask, alphabet))
        peers = self.by_size[size]
        exact = [p for p in peers
                 if masked_hash(self.image.pe.get_data(p, size), offsets) == digest]
        if exact:
            return "fingerprint", exact
        if size <= 128:
            pattern = shape(old, rva, self.decoder)
            similar = [p for p in peers if shape(self.image, p, self.decoder) == pattern]
            if similar:
                return "instruction pattern", similar
        scores = Counter()
        for part in anchors(old.pe.get_data(rva, size), offsets):
            for owner in self.owners(part):
                scores[owner] += 1
        if callees:
            linked = [p for p in scores if callees <= set(targets(self.image, p, self.decoder))]
            if linked:
                return "shared code and calls", linked
        return "shared code", ranked_matches(scores)


def targets(image, rva, decoder):
    return [int(args, 16) for _, _, op, args in instructions(image, rva, decoder)
            if op == "call" and args.startswith("0x")]


def lookup_sequence(image, caller, pattern, decoder):
    # Compare the order and repetition of the small vehicle getters in gameplay UI.
    # A,B,C,A,C and A,B,C,B,C must not be treated as the same sequence.
    sequence = []
    for target in targets(image, caller, decoder):
        if image.functions.get(target, 0) - target == 12 and shape(image, target, decoder) == pattern:
            sequence.append(target)
    unique = list(dict.fromkeys(sequence))
    return unique, [unique.index(addr) for addr in sequence]


def listing(image, rva, decoder, names, calls):
    """Hide relocation noise while retaining object fields and stack offsets."""
    for addr, size, op, args in instructions(image, rva, decoder):
        if (op == "call" or op.startswith("j")) and args.startswith("0x"):
            target = int(args, 16)
            args = names.get(target, "local" if rva <= target < image.functions[rva] else "external")
            if target in names and size == 5:
                calls.setdefault(args, []).append(hex(addr + 1 - rva))
        yield op + " " + re.sub(r"rip [+-] 0x[0-9a-f]+", "rip", args) + "\n"


def choose_reference(path, builds):
    if path is None:
        for build in reversed(builds):
            candidate = CACHE / f"{build}.exe"
            if candidate.is_file():
                path = candidate
                break
        else:
            raise ValueError("No cached reference. Supply --reference PATH to a verified executable.")
    digest = sha256(path.read_bytes()).hexdigest()
    for build, (expected, routines, _) in builds.items():
        if digest == expected:
            return path, build, routines, digest
    raise ValueError(f"{path} does not match a verified full-game reference.")


def compare(exe, build, digest, reference, overrides, output):
    try:
        from capstone import Cs, CS_ARCH_X86, CS_MODE_64
        from pefile import PEFormatError
    except ImportError as error:
        raise ValueError("Comparison needs capstone==5.0.7 and pefile==2024.8.26") from error
    if __package__:
        from . import generate_game_signatures as gen
    else:
        import generate_game_signatures as gen

    path, prior, routines, expected = choose_reference(reference, gen.FULL_BUILDS)
    print(f"Comparing {prior} to {build}", flush=True)
    try:
        old, new = gen.Image(path, expected), gen.Image(exe, digest)
    except (PEFormatError, AttributeError) as error:
        raise ValueError(f"Cannot read the game executable's x64 function table: {error}") from error
    decoder = Cs(CS_ARCH_X86, CS_MODE_64)
    decoder.skipdata = True
    baseline, found, report = match_routines(gen, old, new, routines, decoder, overrides)
    output.mkdir(parents=True, exist_ok=True)
    old_names = {v: k for k, v in routines.items()}
    new_names = {v: k for k, v in found.items()}
    with (output / "candidates.inc").open("w") as out, (output / "changes.diff").open("w") as diff:
        print("// Unverified candidates for review only. Check call targets and layouts.", file=out)
        for name in routines:
            entry = report[name]
            if name not in found:
                entry["status"] = "ambiguous" if entry["candidates"] else "missing"
                print(name, entry["status"], *entry["candidates"])
                continue
            addr = found[name]
            signature = new.fingerprint(addr)
            changed = signature != baseline[name]
            entry.update(rva=hex(addr), status="changed" if changed else "matched", calls={}, previous_calls={})
            print(f"{name:18} {addr:#10x}  {entry['status']} ({entry['method']})")
            after = list(listing(new, addr, decoder, new_names, entry["calls"]))
            before = list(listing(old, routines[name], decoder, old_names, entry["previous_calls"]))
            if entry["previous_calls"] != entry["calls"]:
                print("  Review call targets and operand offsets in report.json")
            if changed:
                diff.writelines(unified_diff(before, after, f"{prior}/{name}", f"{build}/{name}"))
                if name not in ("sdlInit", "sdlPopulate"):
                    with redirect_stdout(out):
                        gen.emit_signature(f"build{build}{name[0].upper()}{name[1:]}Code", signature)
                else:
                    print("SDL initialization changed. Review table wiring before generating signatures.")
    # The SDL table is addressed by two instructions in the verified initializer.
    table = None
    if report["sdlInit"]["status"] == "matched":
        addr = found["sdlInit"]
        if new.relative(addr + 0x106) == new.relative(addr + 0xa8):
            table = hex(new.relative(addr + 0x106))
    result = dict(build=build, sha256=digest, reference=prior, sdl_table=table, routines=report)
    (output / "report.json").write_text(json.dumps(result, indent=2) + "\n")
    print(f"Review {output} before changing the runtime profiles.")


def match_routines(gen, old, new, routines, decoder, overrides):
    matcher = Matcher(new, decoder)
    if not isinstance(overrides, dict) or overrides.keys() - routines.keys():
        raise ValueError("Expected a JSON object mapping known routine names to RVAs.")
    baseline = {}
    report = {}
    found = {}
    dependencies = {"analog": {"bindingDefaults"}, "playUi": {"taskWidget", "finalizeUi", "uiNewFrame"}}
    for name in sorted(routines, key=lambda key: key in dependencies):
        rva = routines[name]
        baseline[name] = old.fingerprint(rva)
        if name in overrides:
            addr = int(str(overrides[name]), 0)
            if addr not in new.functions:
                raise ValueError(f"{name}: {addr:#x} is not a function start")
            method, hits = "override", [addr]
        else:
            callees = {found[key] for key in dependencies.get(name, ()) if key in found}
            method, hits = matcher.find(old, rva, baseline[name], gen.ALPHABET, callees)
        report[name] = dict(method=method, candidates=[hex(p) for p in hits], previous=hex(rva))
        if len(hits) == 1:
            found[name] = hits[0]

    if "findDozer" not in found and "playUi" in found:
        pattern = shape(old, routines["findDozer"], decoder)
        old_ids, before = lookup_sequence(old, routines["playUi"], pattern, decoder)
        new_ids, after = lookup_sequence(new, found["playUi"], pattern, decoder)
        if before == after and len(old_ids) >= 3 and routines["findDozer"] in old_ids:
            addr = new_ids[old_ids.index(routines["findDozer"])]
            if hex(addr) in report["findDozer"]["candidates"]:
                found["findDozer"] = addr
                report["findDozer"]["method"] = "gameplay lookup sequence"

    # Collection lookups often have identical code. Check the actual call target in
    # their parent, but only use it if the instruction and fingerprint still agree.
    for child, parent in (("walkerLookup", "onFoot"), ("loaderLookup", "findLoader"),
                          ("dozerLookup", "findDozer")):
        if child not in routines or child in overrides or parent not in found:
            continue
        # The walker call moved in 27535554 and both vehicle searches were
        # inlined. Use the first verified edge from the reference build.
        offset = next((addr + 1 - routines[parent]
                       for addr, size, op, args in instructions(old, routines[parent], decoder)
                       if size == 5 and op in ("call", "jmp") and args == hex(routines[child])), None)
        if offset is None:
            continue
        operand = found[parent] + offset
        if (operand + 4 <= new.functions[found[parent]]
                and new.pe.get_data(operand - 1, 1) in (b"\xe8", b"\xe9")):
            target = new.relative(operand)
            if hex(target) in report[child]["candidates"]:
                found[child] = target
                report[child]["method"] = f"via {parent}"

    return baseline, found, report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, help="Steam game directory or target executable")
    parser.add_argument("--build", type=int, help="Steam build ID for a standalone executable")
    parser.add_argument("--reference", type=Path, help="verified full-game executable to compare against")
    parser.add_argument("--compare-only", action="store_true", help="skip hook-test and force offline comparison")
    parser.add_argument("--overrides", type=Path, help="JSON file of manually identified routine RVAs")
    parser.add_argument("--output", type=Path, help="directory for generated review files")
    args = parser.parse_args()
    game = (args.game or steam_game()).expanduser().absolute()
    exe = game / "dirttown.exe" if game.is_dir() else game
    installed = installed_build(exe)
    build = installed if args.build is None else args.build
    if not build or build <= 0 or (installed and build != installed):
        raise ValueError("Supply the correct positive Steam build ID with --build.")
    data = exe.read_bytes()
    digest = sha256(data).hexdigest()
    print(f"Dirt Town {build}  SHA-256 {digest}", flush=True)
    if not args.compare_only:
        if exe != exe.parent / "dirttown.exe":
            raise ValueError("Use --compare-only for a standalone executable.")
        if hook_test(exe.parent):
            if sha256(exe.read_bytes()).hexdigest() != digest:
                raise ValueError("The game changed during hook-test. Run again.")
            CACHE.mkdir(parents=True, exist_ok=True)
            saved = CACHE / f"{build}.exe"
            if not saved.exists():
                with saved.open("xb") as file:
                    file.write(data)
            elif sha256(saved.read_bytes()).hexdigest() != digest:
                raise ValueError(f"Different executable already cached as {saved}. Kept both originals.")
            print(f"Hook installation passed. Local reference: {saved}")
            return 0
    output = args.output or ROOT / ".local/game-updates" / f"{build}-{digest[:12]}"
    overrides = json.loads(args.overrides.read_text()) if args.overrides else {}
    compare(exe, build, digest, args.reference, overrides, output)
    return 2


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, ImportError, subprocess.TimeoutExpired) as error:
        sys.exit(str(error))
