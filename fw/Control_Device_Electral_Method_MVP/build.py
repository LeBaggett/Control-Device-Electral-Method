from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parent
platform = root.parent / 'testbench' / 'MVP_H753_Hardware_Bench'
subprocess.run([sys.executable, str(platform / 'tools' / 'build.py'),
                str(platform), str(root)], check=True)
