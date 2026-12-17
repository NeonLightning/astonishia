"""Exercise every RecompLauncher choice against the native game's CLI parser."""
import json
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
profile = json.loads((root / "recomplauncher.json").read_text())
source = r"""
#include "launch_options.hpp"
#include <iostream>
int main(int argc, char** argv) try {
    rengoku_cli::parse(argc, argv);
} catch (const std::exception& error) {
    std::cerr << error.what() << std::endl;
    return 1;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    executable = Path(tmp) / "parse"
    subprocess.run(["c++", "-std=c++20", "-I", root / "game/platform/linux",
                    "-x", "c++", "-", "-o", executable], input=source, text=True, check=True)
    count = 0
    for setting in profile["settings"]:
        for choice in setting["choices"]:
            subprocess.run([executable, *choice["args"]], check=True)
            count += 1
    print(f"Accepted {count} choices for {len(profile['settings'])} settings")
