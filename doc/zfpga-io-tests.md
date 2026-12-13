# FPGA I/O test applications

## zfpga-io-dsp-test

Runs the DSP server-side test `SYSTEM:DSP:TEST <type> <count>` and prints
the server's result string.

### Parameters

| Option                        | Description                                              | Default    |
|-------------------------------|----------------------------------------------------------|------------|
| `-a`, `--address <address>`   | DSP server address                                       | `127.0.0.1`|
| `-p`, `--port <port>`         | DSP server protobuf port                                 | `6310`     |
| `-i`, `--iterations <count>`  | Number of iterations, valid range `[1; 1000]`            | `100`      |
| `-t`, `--type <type>`         | Test type, `[0]` or `[1]` (see below)                    | `0`        |
| `-h`, `--help`                | Displays help on commandline options                     | –          |

Invalid values (e.g. port out of range, iterations `0` or `> 1000`, unknown
test type) cause the help text to be printed and a non-zero exit code.

### Test types

* **`0` – boot test:** the server resets and re-boots the DSP once per
  iteration and verifies that the DSP is running afterwards. Result string:
  `Test booting dsp <n> times, errors <e>`.
* **`1` – data write/read test:** the server writes 40,000 bytes (10,000
  floats) into DSP memory (`UWSPACE`), reads them back and compares, once
  per iteration. On mismatch the result string contains the fault address
  and the written/read values.

### Example

```bash
# 50 boot test iterations on the local DSP server
zfpga-io-dsp-test -t 0 -i 50

# 200 data write/read iterations against a remote DSP server
zfpga-io-dsp-test -a 192.168.1.10 -p 6310 -t 1 -i 200
```

### ⚠️ Reboot the device after running zfpga-io-dsp-test

**The device must be rebooted after running `zfpga-io-dsp-test`** before it
is used again. The test manipulates the DSP/FPGA IO state (reset/boot or
memory write/read cycles) which is not fully restorable without a complete
device reboot.

## zfpga-io-sec-test

Runs the SEC server-side FPGA register IO test `TEST:FPGAREGIO <count>` and
prints the server's result string.

### Parameters

| Option                       | Description                                             | Default     |
|------------------------------|---------------------------------------------------------|-------------|
| `-a`, `--address <address>`  | SEC server address                                      | `127.0.0.1` |
| `-p`, `--port <port>`        | SEC server protobuf port                                | `6305`      |
| `-i`, `--iterations <count>` | Number of iterations, valid range `[1; 1000]`           | `100`       |
| `-h`, `--help`               | Displays help on commandline options                    | –           |

### What the test does

The server saves the current value of the `MTCNTin` register of every SEC
channel, then repeatedly writes/reads a fixed set of 40 test patterns
(zeros, ones, walking ones/zeros, alternating patterns, ...) to that
register on all channels, once per iteration. After the test the original
register values are restored.

Result string: `OK: <n> transactions` (where `n = iterations × 40 patterns
× channel count`) or `ERROR: <n> transactions / <e> errors`.

### Example

```bash
# 100 iterations on the local SEC server
zfpga-io-sec-test

# 1000 iterations, high stress test
zfpga-io-sec-test -i 1000
```

## Notes / pitfalls

* **Exit codes for automation:** `0` means the test passed, any non-zero
  value means failure. The result string is printed to stdout (`qInfo`),
  error messages to stderr (`qCritical`) – both apps are therefore safe to
  use in DUT test scripts.
* **One long transaction:** the server executes the *complete* test inside a
  single SCPI transaction. The client waits up to **300 s** (DSP test) resp.
  **120 s** (SEC test) for the answer, plus a 25 s connection timeout. With
  a high iteration count the app may appear to hang for minutes – this is
  normal, don't kill it prematurely. If the server never answers, the app
  reports `... failed - no server answer received`.
* **Error details:** `zfpga-io-sec-test` only prints the aggregated result;
  per-mismatch details (iteration, channel, expected/read pattern) are
  logged on the **server** side (`sec1000d` journal). Check the server log
  when the SEC test reports errors.
* **Order of tests:** run `zfpga-io-sec-test` any time; schedule
  `zfpga-io-dsp-test` last, since it requires a device reboot afterwards.