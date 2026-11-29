# Installation and first program

Install the distribution offered on the download page. On Windows the installer
sets up the toolchain; the portable archive can be extracted to a directory you
control. Keep `bin`, `std`, `runtime`, `sdk` and the supplied toolchain together.
The SDK headers alone are not a complete compiler installation.

## Verify the toolchain

<a id="install"></a>

Open a new terminal and run:

```sh
wio --version
wio --help
wio env status
wio env doctor
```

If `wio` cannot be found, add the package's `bin` directory to PATH. Use `wio env
print --help` to inspect shell-specific environment setup without changing it.
The current Windows installer is unsigned; verify the official source and
published SHA-256 values. A checksum detects a mismatch, not publisher identity.

## Run a file

<a id="run"></a>

Save `hello.wio`:

```wio
use std::console as console;

fn Entry() -> i32 {
    console::PrintLine!("Hello from Wio.");
    return 0;
}
```

```sh
wio file check hello.wio
wio file run hello.wio
```

`check` analyzes without executing the program. `run` builds and executes.
`PrintLine` is fallible; the `!` call explicitly unwraps its Result and panics on
failure. See [errors](errors.md) before using this shortcut for recoverable I/O.

## Start a project

```sh
wio project new --help
wio project check
wio project build
wio project run
wio project run --backend vm
```

Create the project with the template/options shown by `project new --help`, then
run commands from its manifest directory. `project check` uses the manifest's
entry, target, imports and include settings; it does not build C++ dependencies.
Native execution is the default. Selecting VM changes execution, not language
semantics. Native dependencies may require a bridge on the first VM build.

## Pass arguments and rebuild

Arguments after `--` belong to the program, not Wio:

```sh
wio project run -- --name Ada
wio project run --backend vm --rebuild
```

Use `Entry(args: string[])` when the application needs arguments. A rebuild is
appropriate after replacing a toolchain when old generated entry bytecode must
be regenerated. Avoid copying generated C++ into your source directory.

Next read [projects](projects.md), [functions](functions.md) and [backends](backends.md).
