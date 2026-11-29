# Applications and systems

An application owns lifecycle and a schedule rather than requiring every user
to handwrite an entry loop. Start initializes, Update receives elapsed seconds,
and Close releases application resources. Exit requests termination through the
lifecycle rather than skipping cleanup.

```wio
application CounterApp {
    frames: i32;

    fn Start() {
        self.frames = 0;
    }

    fn Update(delta: f64) {
        self.frames += 1;
        if (self.frames == 3) {
            self.Exit(0);
        }
    }

    fn Close() {
    }
}
```

## Time and affinity

Delta is elapsed time, not a frame counter. Native and VM use the same elapsed
seconds contract; the first frame may legitimately round to zero at clock
resolution. Simulation should use delta rather than assume a render FPS.
Different real clock samples are different inputs, so replay fixed delta/input
when testing deterministic simulation parity.

Application hosting binds and pumps the main executor. Render/UI code must keep
its owner-thread restrictions. A handler running on a worker cannot assume it
may call a main-affine native API.

## Systems and stages

Systems package reusable lifecycle/update behavior. Application resources can
be injected through supported handler contracts. Stage ordering uses normalized
attributes: `[After(Physics)]` expresses a dependency; `[Fixed(60)]` selects a
fixed-frequency stage; `[Main]` states main affinity. Cycles and incompatible
resource accesses must diagnose rather than become nondeterministic ordering.
Conventional Start/Update/Close names and explicit lifecycle attributes feed the
same model, not separate runtime systems.

Lifecycle handlers are synchronous, non-generic and unit-returning. Start/Close
take no parameters; Update takes none or one f64 delta. An application has one
update role; duplicate roles reject. Ordinary fields are mutable by default.
An owned system field starts in field order and closes in reverse successful-
start order. Equal-ready stages keep declaration order. Fixed steps accumulate
delta and may execute zero or multiple times in one rendered frame.

`[Worker]` handler execution remains reserved `*`, not enabled parallel updates.
The current canonical scheduler is sequential. Typed resource injection in the
attribute-only surface remains `*`; current explicit resource arguments use
legacy schedule compatibility syntax. New code should not guess injection by
parameter name. Locally composed scheduling attributes must be declared earlier
in the same module; import-aware/forward composition remains `*`.

## Failure and shutdown

Partial startup failure must release what was acquired. Exit/Close ordering must
not double-close a native resource, and pending owned work needs its cancellation
and join policy. Do not start and synchronously wait for threads inside a Windows
DLL's loader-time global initializer; use explicit post-load startup instead.

## Host integration *

Complete application hosting, resource/schedule reflection and SDK cross-backend
acceptance are still under qualification. A C++ host that owns the loop must
explicitly drive the exported lifecycle; it must not also start a second hidden
Wio application loop.
