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

Ordinary fields whose resolved type is a `system` participate automatically,
including system types declared later, imported from another source file, inside
a realm, or reached through a type alias. Classification uses the actual type,
not its short spelling: a component named `Pulse` does not become a system just
because another realm has a system with that name. `resource field: Type;`
makes a field available for explicit resource borrowing; if its type is also a
system, it retains automatic system lifecycle participation. `system field:
Type;` requires an actual system type. Both backends consume the same resolved
schedule and lifecycle. This preserves the existing resource/system dual role.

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

## Own a reusable system

```wio
system CounterSystem {
    ticks: i32;

    fn Update(delta: f64) {
        self.ticks += 1;
    }
}

application ThreeFrames {
    counter: CounterSystem;
    frames: i32;

    fn Update(delta: f64) {
        self.frames += 1;
        if (self.frames == 3) {
            self.Exit(self.counter.ticks == 3 ? 0 : 1);
        }
    }
}
```

The owned system participates in lifecycle and automatic updates; it is not an
unrelated object requiring a handwritten second loop. This exits after three
frames without assuming a frame rate. An application and explicit Entry cannot
both define executable entry ownership. Multiple root applications reject.

## Ordering, fixed steps and resources

Use a separate handler with Fixed(frequency) for fixed simulation work and
After/Before dependencies for stages; Main records affinity. Fixed frequency
must be positive/finite. A rendered frame can have no fixed step or several;
do not count fixed calls as rendered frames. Equal-ready stages keep declaration
order; dependency cycles and unknown targets reject.

A typed resource parameter is not automatically injected by matching a field
name. Canonical attribute-only typed injection and Worker execution remain `*`.
Legacy explicit schedule/resource syntax is compatibility, not a second recommended
application model. Custom hosts must call lifecycle/update and pump async main;
they must not also run the generated application loop. The [SDK session example](sdk-hosting.md)
shows host-driven state without a hidden loop.
