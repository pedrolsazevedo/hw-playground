"""
Standalone launcher for esp_manager — works regardless of your current
directory (unlike `python -m esp_manager`, which requires running from
inside tools/esp/).

Usage:
    python run_esp_manager.py                  # GUI
    python run_esp_manager.py identify --port COM4
    python run_esp_manager.py list-ports
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))

from esp_manager.__main__ import main  # noqa: E402

if __name__ == "__main__":
    main()
