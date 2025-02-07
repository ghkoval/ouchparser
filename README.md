
# OUCH protocol message parser v1.0

by Andriy Koval (<gakoval@gmail.com>)

This is a cross-platfrom (Windows/Linux) solution for OUCH protocol message dump parser.
It collects statistics from the parsed OUCH messages and prints it to standard output.

The implementation approch is defined by the file data structure, which makes only possible the sequential message processing, so the task is poorly parallizable. Batching messages was considred but it does not make much sense for the task - because the parsing process is I/O-bound, not CPU-bound. Also,  batching would introduce additional memory allocations to hold the batches. That would hardly give us any profit traditionally expected from batching. Hence, I kept is simple, straightforward and efficient - the message is processed in-place, after parsing.

```plaintext
PS .\OuchParser\install\windows\release\bin> ./OuchParser.exe
Parsing OUCH packets dump file OUCHLMM2.incoming.packets
Stream 0
  Accepted: 8296 messages
  System Event: 1 messages
  Replaced: 0 messages
  Canceled: 8373 messages
  Executed: 3 messages: 655 executed shares

Stream 1
  Accepted: 8383 messages
  System Event: 0 messages
  Replaced: 1 messages
  Canceled: 8444 messages
  Executed: 1 messages: 250 executed shares

Stream 2
  Accepted: 8317 messages
  System Event: 0 messages
  Replaced: 0 messages
  Canceled: 8170 messages
  Executed: 0 messages: 0 executed shares

Stream 3
  Accepted: 8409 messages
  System Event: 0 messages
  Replaced: 0 messages
  Canceled: 8442 messages
  Executed: 4 messages: 346 executed shares

Stream 4
  Accepted: 8330 messages
  System Event: 0 messages
  Replaced: 0 messages
  Canceled: 8139 messages
  Executed: 2 messages: 700 executed shares

Stream 5
  Accepted: 8334 messages
  System Event: 0 messages
  Replaced: 1 messages
  Canceled: 8349 messages
  Executed: 1 messages: 300 executed shares

Totals:
  Accepted: 50069 messages
  System Event: 1 messages
  Replaced: 2 messages
  Canceled: 49917 messages
  Executed: 11 messages: 2251 executed shares

Elapsed time (main): 14 ms
```

The input file may be provided on the command line:

```plaintext
./OuchParser.exe <dumpfile.incoming.packets>
```

# OUCH parser tests

Apart from main application 'OuchParser.exe' the installation folder conatins also testing binaries:

## Unit tests

OuchParser.Test.exe runs the number of unit tests for the OUCH message parser:

```plaintext
PS .\OuchParser\install\windows\release\bin> ./OuchParser.Test.exe
Running main() from gmock_main.cc
[==========] Running 4 tests from 1 test suite.
[----------] Global test environment set-up.
[----------] 4 tests from OuchTestSuite/OuchValidMessagesTestFixture
[ RUN      ] OuchTestSuite/OuchValidMessagesTestFixture.ValidOuchMessages/0
[       OK ] OuchTestSuite/OuchValidMessagesTestFixture.ValidOuchMessages/0 (0 ms)
[ RUN      ] OuchTestSuite/OuchValidMessagesTestFixture.ValidOuchMessages/1
[       OK ] OuchTestSuite/OuchValidMessagesTestFixture.ValidOuchMessages/1 (0 ms)
[ RUN      ] OuchTestSuite/OuchValidMessagesTestFixture.ValidOuchMessages/2
[       OK ] OuchTestSuite/OuchValidMessagesTestFixture.ValidOuchMessages/2 (0 ms)
[ RUN      ] OuchTestSuite/OuchValidMessagesTestFixture.ValidOuchMessages/3
[       OK ] OuchTestSuite/OuchValidMessagesTestFixture.ValidOuchMessages/3 (0 ms)
[----------] 4 tests from OuchTestSuite/OuchValidMessagesTestFixture (0 ms total)

[----------] Global test environment tear-down
[==========] 4 tests from 1 test suite ran. (1 ms total)
[  PASSED  ] 4 tests.
```

## Benchamrk

'OuchParser.Benchmark.exe' benchmarks different size of reading buffers. The figures do not differ much when reading from disk, which do not cancel the necesity to read data in realtively small chunks as we may read the data from network.

```plaintext
PS .\OuchParser\install\windows\release\bin> .\OuchParser.Benchmark.exe
2025-02-07T19:39:31+00:00
Running .\OuchParser\install\windows\release\bin\OuchParser.Benchmark.exe
Run on (24 X 2496 MHz CPU s)
CPU Caches:
  L1 Data 48 KiB (x12)
  L1 Instruction 32 KiB (x12)
  L2 Unified 1280 KiB (x12)
  L3 Unified 30720 KiB (x1)
-----------------------------------------------------------------
Benchmark                       Time             CPU   Iterations
-----------------------------------------------------------------
BM_OuchParser/1024           8.48 ms         3.11 ms          266
BM_OuchParser/4096           8.21 ms         4.29 ms          204
BM_OuchParser/16384          8.07 ms         5.18 ms          166
BM_OuchParser/65536          7.95 ms         2.85 ms          280
BM_OuchParser/262144         7.86 ms         4.26 ms          264
BM_OuchParser/1048576        8.28 ms         5.44 ms          204
BM_OuchParser/4194304        9.39 ms         5.62 ms          100
BM_OuchParser/16777216       12.5 ms         5.26 ms          110
```

# Configure, Build, Run

Use cmake to build the parser. The installation folder is './install/[windows|linux]/[debug|release]/bin'

## Configure

```plaintext
cmake --list-presets
Available configure presets:

  "windows-debug"
  "windows-release"
  "linux-debug"
  "linux-release"

cmake --preset linux-release
```

## Build

```plaintext
cmake --build --list-presets
Available build presets:

  "build-windows-debug"
  "build-windows-release"
  "build-linux-debug"
  "build-linux-release"

cmake --build --preset build-linux-release
```

## Install

```plaintext
cmake --build ./build/linux/release --target install --
```

## Run

```plaintext
ls ./install/linux/release/bin
OUCHLMM2.incoming.packets  OuchParser  OuchParser.Benchmark  OuchParser.Test

cd ./install/linux/release/bin
(py3env) andrew@aknotebook:~/work/test/OuchParser/install/linux/release/bin$ ./OuchParser.Test
Running main() from gmock_main.cc
[==========] Running 4 tests from 1 test suite.
[----------] Global test environment set-up.
[----------] 4 tests from OuchTestSuite/OuchValidMessagesTestFixture
[ RUN      ] OuchTestSuite/OuchValidMessagesTestFixture.ValidOuchMessages/0
[       OK ] OuchTestSuite/OuchValidMessagesTestFixture.ValidOuchMessages/0 (0 ms)
[ RUN      ] OuchTestSuite/OuchValidMessagesTestFixture.ValidOuchMessages/1
[       OK ] OuchTestSuite/OuchValidMessagesTestFixture.ValidOuchMessages/1 (0 ms)
[ RUN      ] OuchTestSuite/OuchValidMessagesTestFixture.ValidOuchMessages/2
[       OK ] OuchTestSuite/OuchValidMessagesTestFixture.ValidOuchMessages/2 (0 ms)
[ RUN      ] OuchTestSuite/OuchValidMessagesTestFixture.ValidOuchMessages/3
[       OK ] OuchTestSuite/OuchValidMessagesTestFixture.ValidOuchMessages/3 (0 ms)
[----------] 4 tests from OuchTestSuite/OuchValidMessagesTestFixture (0 ms total)

[----------] Global test environment tear-down
[==========] 4 tests from 1 test suite ran. (0 ms total)
[  PASSED  ] 4 tests.

(py3env) andrew@aknotebook:~/work/test/OuchParser/install/linux/release/bin$ ./OuchParser.Benchmark
2025-02-07T20:27:18+00:00
Running ./OuchParser.Benchmark
Run on (4 X 2667 MHz CPU s)
CPU Caches:
  L1 Data 32 KiB (x2)
  L1 Instruction 32 KiB (x2)
  L2 Unified 256 KiB (x2)
  L3 Unified 4096 KiB (x1)
Load Average: 0.69, 1.98, 1.69
***WARNING*** CPU scaling is enabled, the benchmark real time measurements may be noisy and will incur extra overhead.
-----------------------------------------------------------------
Benchmark                       Time             CPU   Iterations
-----------------------------------------------------------------
BM_OuchParser/1024           13.3 ms         13.3 ms           53
BM_OuchParser/4096           13.1 ms         13.1 ms           54
BM_OuchParser/16384          15.7 ms         15.2 ms           56
BM_OuchParser/65536          16.0 ms         15.8 ms           36
BM_OuchParser/262144         12.9 ms         12.8 ms           53
BM_OuchParser/1048576        12.8 ms         12.8 ms           57
BM_OuchParser/4194304        15.0 ms         14.9 ms           51
BM_OuchParser/16777216       16.6 ms         16.5 ms           42

(py3env) andrew@aknotebook:~/work/test/OuchParser/install/linux/release/bin$ ./OuchParser
Parsing OUCH packets dump file OUCHLMM2.incoming.packets
Stream 0
  Accepted: 8296 messages
  System Event: 1 messages
  Replaced: 0 messages
  Canceled: 8373 messages
  Executed: 3 messages: 655 executed shares

Stream 1
  Accepted: 8383 messages
  System Event: 0 messages
  Replaced: 1 messages
  Canceled: 8444 messages
  Executed: 1 messages: 250 executed shares

Stream 2
  Accepted: 8317 messages
  System Event: 0 messages
  Replaced: 0 messages
  Canceled: 8170 messages
  Executed: 0 messages: 0 executed shares

Stream 3
  Accepted: 8409 messages
  System Event: 0 messages
  Replaced: 0 messages
  Canceled: 8442 messages
  Executed: 4 messages: 346 executed shares

Stream 4
  Accepted: 8330 messages
  System Event: 0 messages
  Replaced: 0 messages
  Canceled: 8139 messages
  Executed: 2 messages: 700 executed shares

Stream 5
  Accepted: 8334 messages
  System Event: 0 messages
  Replaced: 1 messages
  Canceled: 8349 messages
  Executed: 1 messages: 300 executed shares

Totals:
  Accepted: 50069 messages
  System Event: 1 messages
  Replaced: 2 messages
  Canceled: 49917 messages
  Executed: 11 messages: 2251 executed shares

Elapsed time (main): 20 ms

```
