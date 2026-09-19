"""
Entry point: `python -m esp_manager` (run from tools/esp/).

No args, or first arg "gui"  -> launch the desktop GUI
Any other first arg          -> treated as a CLI subcommand
"""
import sys


def main():
    if len(sys.argv) <= 1 or sys.argv[1] == "gui":
        from . import gui
        gui.main()
    else:
        from . import cli
        cli.main(sys.argv[1:])


if __name__ == "__main__":
    main()
