"""Build the Linux x64 package, on Ubuntu 22.04: see docs/releasing.md. It takes no disc and no built player."""
import sys

import package_windows as shared

if __name__ == "__main__":
    sys.path.insert(0, str(shared.build_play.headless.toolkit() / "tools"))
    import psxpackage_linux
    psxpackage_linux.main(shared.ROOT, shared.TITLE, shared.build_play.RUNTIME_SOURCES, shared.sources(), shared.extras(),
                          region="")
