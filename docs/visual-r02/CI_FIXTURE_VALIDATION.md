# R02 build-fixture CI correction

The first PR428 host-validation run found an incomplete test sandbox after the
R02 presenter was added. This correction changes two Python build-command
fixtures. It does not change the application, build scripts, generated vectors,
runtime providers or previously produced NRO/ELF files.

## Observed failure

[EXODUS host validation run 49965785739](https://github.com/Garyu-tt/EXODUSx1/actions/runs/49965785739)
tested R02 head `c686061e355a1355aafcad8f176e1407f58846ab` against base
`eb12bbad256535212c3a5b8760a8f7698a9d80b5`. Both Ubuntu jobs, Python 3.12 and
3.14, ran 324 tests with two failures and eight existing skips. The two failures
were `test_pkg_config_paths_with_spaces` and
`test_switch_pkg_config_preserves_paths_and_static_dependencies`.

The first sandbox omitted `visual_presenter.c`; the second omitted the nested
`visual_r02/design/exoboot-ui-r02/native/vector_cache.c`. The test files were
unchanged from the base commit, while the reviewed R02 build scripts correctly
included these new compilation units. The Windows matrix, memory and catalog
jobs passed. The separate [CorkDeck workflow 49965785695](https://github.com/Garyu-tt/EXODUSx1/actions/runs/49965785695)
also passed its real host/native build and packaged-source checks.

## Scoped correction and review

Both fixtures now create the nested renderer directory and small synthetic
presentation sources. Their test executable calls `visual_fixture()`, which
calls `vector_fixture()`, making both new objects necessary at link time.
Existing assertions for quoted paths, dependency headers, static libraries,
catalog refresh and executing the fixture remain in place. No skip condition,
timeout or expected success result was weakened.

The two-file diff received independent source review before execution. Exact
input hashes and results are in [ci-fixture-validation.json](ci-fixture-validation.json).

## Executed comparison

The comparison used private GCC 14.2.0 and Python 3.13.5 on mirbi-linux in two
new isolated directories. The base case was extracted from the exact base Git
commit. The head case used the reviewed R02 CorkDeck overlay and the two
approved test files. Both commands executed the real host compiler/linker on
synthetic sources:

```sh
python3 -B -m unittest -v tests.test_corkdeck_host_build tests.test_corkdeck_switch_build
```

| Case | Result | Runner elapsed time |
|---|---|---:|
| Original tests and original base build scripts | 2 passed, 0 skipped, exit 0 | 1.361254 s |
| Corrected tests and reviewed R02 build scripts | 2 passed, 0 skipped, exit 0 | 1.323003 s |

Complete original CI logs and the comparison's stdout, hashes, compiler version
and receipts were retained separately with the development evidence. The full
324-test matrix was not repeated locally; the follow-up commit still requires
its own GitHub Actions result for Python 3.12 and 3.14.

The Switch-script fixture intentionally uses host compiler wrappers and fake
packaging tools. Its result verifies build-command handling and linkage, not a
new target build or execution on a Switch. No device operation, global tool
installation or production rebuild was performed for this correction.
