# Fork build notes: trusted wheel dispatch through iframes

## Base revision and submodule

Repository remote: `https://github.com/ryandntv/ff-ruyijs-wheel-trusted` (snapshot remote `origin`). Base commit: `403e192`.

```sh
git clone --recurse-submodules https://github.com/ryandntv/ff-ruyijs-wheel-trusted.git
cd ff-ruyijs-wheel-trusted
git checkout 403e192
git submodule update --init --recursive
git -C firefox rev-parse HEAD
```

The `firefox` submodule is pinned by the gitlink to `2887d9de1f69c0e9776413da80e7ba0d1225dd9b`. Confirm that the final command prints exactly that hash. The mapping is in `.gitmodules` and the gitlink in the base commit.

## Toolchain

Use Linux x86_64 / Ubuntu 24.04 as documented in `ci/linux/build.sh:2-4`. The script's `deps` step installs CMake, Ninja, Clang 21 and libclang 21; it installs `cbindgen 0.29.4` if missing and prints Rust/cbindgen/CMake versions (`ci/linux/build.sh:32-56`). Firefox configure/make is driven by that script (`ci/linux/build.sh:57-70`). Cargo is required by the Rust build steps (`tools/build_linux.py:44-60, 76-99`). For this source, the documented commands are:

```sh
ci/linux/build.sh deps
ci/linux/build.sh donor
ci/linux/build.sh shell
ci/linux/build.sh necko
```

`ci/linux/build.sh` pins Clang major 21 (`:32-36`), and pins cbindgen 0.29.4 when installing it (`:55`). It does not pin exact CMake, Ninja, Cargo, rustc, or Python versions in those lines; use the Ubuntu 24.04 packages and versions supported by the Firefox 160 submodule. The donor step uses `/usr/bin/python3` by default, while the wheel/helper stage uses `PYTHON` or `python3` (`ci/linux/build.sh:37, 57-73`).

## Build wheel

From the repository root, after the prerequisite steps above:

```sh
ci/linux/build.sh wheel
```

This installs build-time Python packages and invokes `python -m pip wheel --no-deps --no-build-isolation -w wheelhouse .` (`ci/linux/build.sh:74-77`).

## Fresh install and tests

The project test convention for built wheels is a fresh venv and offline wheel installation (`ci/linux/build.sh:78-89`). Run:

```sh
python3 -m venv /tmp/ruyijs-wheel-test
/tmp/ruyijs-wheel-test/bin/python -m pip install --no-index wheelhouse/*.whl
RUYIJS_WHEEL_TRUSTED_FORK=1 /tmp/ruyijs-wheel-test/bin/python -m unittest discover -s tests -p 'test_wheel_trusted_iframe.py' -v
```

The canonical test file is `tests/test_wheel_trusted_iframe.py`, matching this repository's `tests/` directory (`git ls-tree HEAD` lists `tests/`; the project Python package is under `python/`, configured in `pyproject.toml:36-39`). The test file combines the base wheel test and all five iframe cases.

## Success criteria

All six tests must pass using the newly built wheel installed in `/tmp/ruyijs-wheel-test`: base trusted wheel dispatch, real `src` iframe after load, nested iframe, dispatch to the second of two iframes, detached target after iframe removal, and cross-origin host-privileged dispatch. Do not count a run against a preinstalled `ruyijs` package as a source-build validation. The cross-origin test explicitly exercises `Context.eval` host privilege; it does not assert that page JavaScript can access cross-origin `contentDocument`.
