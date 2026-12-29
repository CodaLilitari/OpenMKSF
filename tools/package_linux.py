"""Build the Linux x64 package, on Ubuntu 22.04: see docs/releasing.md. It takes no disc and no built player."""
import sys

import package_windows as shared
import psxpackage_linux

if __name__ == "__main__":
    psxpackage_linux.main(shared.ROOT, shared.TITLE, shared.build_play.RUNTIME_SOURCES, shared.sources(), shared.extras(),
                          region="", ports=shared.ports())
