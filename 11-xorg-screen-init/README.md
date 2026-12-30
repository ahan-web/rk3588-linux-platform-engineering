# Debugging an Xorg Initialization Conflict

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

## Reading order

Trace `mixed.json` in order. Each usable property contributes its name and first value. Zero is valid. A null or empty array contributes nothing. The expected pairs check that processing reaches the later property. Compare the package labels independently.

Read [the decision](ADR.md), then compare [the checker](src/check_properties.py) with [the tests](tests/test_check_properties.py).

## Build and run

Use Python 3.8 or later from this directory. No build or extra packages are needed. Run each command separately. All inputs are synthetic.

```sh
python3 -B src/check_properties.py fixtures/mixed.json
python3 -B src/check_properties.py fixtures/stale.json
python3 -B src/check_properties.py fixtures/truncated.json
python3 -B -m unittest discover -s tests -v
```

## Expected results

| Fixture | Exit | Evidence |
| --- | --- | --- |
| [mixed](fixtures/mixed.json) | 0 | Collect tone with zero and scale with two, skip one entry and find the guarded package. |
| [stale](fixtures/stale.json) | 1 | Output pairs match, but the installed baseline differs from the guarded package. |
| [truncated](fixtures/truncated.json) | 1 | The later scale pair is missing from the collected output. |

The test suite should exit with zero. A nonzero fixture result includes the reason on standard error.

## Where the analogy ends

The kernel display interface, X server and display driver were existing components. Board work narrowed a startup failure to a user space property access, rebuilt the package and corrected dependency handling in image assembly. The stale fixture reflects an image that was rebuilt after the fix and still contained the stock package. The comparison included a distribution build and display and input checks after reboot.

This new array exercise cannot reproduce the X server and kernel interaction. Its package labels model a comparison. Real verification requires inspecting the installed package in the assembled image and booting it.
