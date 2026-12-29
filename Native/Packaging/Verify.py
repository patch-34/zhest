"""Installation smoke tests for a clean, disposable macOS runner only."""
import os
import plistlib
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

if os.environ.get("GITHUB_ACTIONS") != "true" or os.environ.get("RUNNER_ENVIRONMENT") != "github-hosted":
    sys.exit("Use a disposable GitHub-hosted macOS runner.")

def run(*args):
    subprocess.run(args, check=True)

pkg = Path(sys.argv[1]).resolve(strict=True)
root = Path.home() / "Library/Audio/Plug-Ins"
targets = {"au": root / "Components/P34 ZHEST.component", "vst3": root / "VST3/P34 ZHEST.vst3"}
if any(os.path.lexists(p) for p in targets.values()):
    sys.exit("Expected a clean test environment.")

installer = ["installer", "-pkg", str(pkg), "-target", "CurrentUserHomeDirectory"]
with tempfile.TemporaryDirectory() as tmp:
    temp = Path(tmp)
    run("sw_vers")
    run("uname", "-m")
    run("shasum", "-a", "256", pkg)
    run("installer", "-dominfo", "-pkg", pkg)
    # Check discovery after a normal installation before moving any bundles.
    run(*installer)
    for path in targets.values():
        assert path.is_dir(), path
    print("PASS installed both defaults", flush=True)
    import time
    for attempt in range(6):
        if b"Zhst" in subprocess.check_output(["auval", "-a"]):
            break
        if not attempt:
            run("touch", targets["au"], targets["au"].parent)
            # Refresh the disposable runner's cached Audio Units. Never in the installer.
            subprocess.run(["killall", "-9", "-u", subprocess.check_output(["id", "-un"], text=True).strip(), "AudioComponentRegistrar"], check=False)
        time.sleep(4)
    run("auval", "-v", "aumu", "Zhst", "Ptch")
    for path in targets.values():
        shutil.move(str(path), str(temp / ("first-" + path.name)))
    for selected in ({"au"}, {"vst3"}, {"au","vst3"}):
        opts = []
        if len(selected) == 1:
            xml = temp / "choices.plist"
            xml.write_bytes(plistlib.dumps([
                dict(choiceIdentifier=k, choiceAttribute="selected", attributeSetting=int(k in selected))
                for k in targets
            ]))
            opts = ["-applyChoiceChangesXML", str(xml)]
        run(*installer, *opts)
        for key, path in targets.items():
            assert path.exists() == (key in selected), (selected, path)
            if key not in selected:
                continue
            run("codesign", "--verify", "--all-architectures", "--strict", path)
            binary = path / "Contents/MacOS/P34 ZHEST"
            run("lipo", binary, "-verify_arch", "x86_64", "arm64")
            if len(selected)==1:
                shutil.move(str(path), str(temp / path.name))
        print("PASS installed", sorted(selected), flush=True)
    # Reinstall over the same version, catching accidental relocation or merge.
    run(*installer)
    for path in targets.values():
        run("diff", "-qr", temp / path.name, path)
    print("PASS same-version reinstall", flush=True)
    # Load VST3 with the native architecture and ask for the exported factory.
    test = temp / "probe.mm"
    test.write_text("""
#import <Cocoa/Cocoa.h>
#include <dlfcn.h>
#include <cstdio>
int main(int argc, char** argv) {
    @autoreleasepool {
        [NSApplication sharedApplication];
        NSBundle* bundle = [NSBundle bundleWithPath:[NSString stringWithUTF8String:argv[1]]];
        void* library = dlopen(bundle.executablePath.fileSystemRepresentation, RTLD_NOW | RTLD_LOCAL);
        if (!library) { fprintf(stderr, "%s\\n", dlerror()); return 1; }
        auto enter = (bool (*)(CFBundleRef))dlsym(library, "bundleEntry");
        auto factory = (void* (*)())dlsym(library, "GetPluginFactory");
        if (!enter || !factory) return 2;
        CFBundleRef ref = CFBundleCreate(nullptr, (__bridge CFURLRef)bundle.bundleURL);
        if (!ref || !enter(ref) || !factory()) return 3;
        puts("PASS VST3 factory");
    }
}
""")
    run("xcrun", "clang++", "-std=c++17", "-framework", "Cocoa", test, "-o", temp / "probe")
    run(temp / "probe", targets["vst3"])
    run("xcrun", "clang++", "-std=c++17", ".github/checks/render-au.cpp",
        "-o", temp / "render-au", "-framework", "AudioToolbox", "-framework", "CoreFoundation", "-framework", "AudioUnit")
    run(temp / "render-au", targets["au"])
