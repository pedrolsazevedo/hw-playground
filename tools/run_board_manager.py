"""
Standalone launcher for board_manager — works regardless of your current
directory (unlike `python -m board_manager`, which requires running from
inside tools/).

Usage:
    python run_board_manager.py                  # GUI
    python run_board_manager.py identify --port COM4
    python run_board_manager.py list-ports
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))

from board_manager.__main__ import main  # noqa: E402

if __name__ == "__main__":
    main()
