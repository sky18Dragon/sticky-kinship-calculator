# Usage: source scripts/idf-env.sh   (activates ESP-IDF 6.0.2 installed by eim)
# eim's activation script only aliases idf.py; codecraft needs the executable on PATH.
. "$HOME/.espressif/tools/activate_idf_v6.0.2.sh"
export PATH="$HOME/.espressif/tools/python/v6.0.2/venv/bin:$HOME/.espressif/v6.0.2/esp-idf/tools:$PATH"
