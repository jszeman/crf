# C Reactive Framework

:warning: **Experimental code, expect breaking changes.**

A C library providing advanced state machine features, such as event queuing and event deferral.  

CRF (C Reactive Framework) draws significant inspiration from Miro Samek's excellent book, [Practical UML Statecharts in C/C++](http://www.state-machine.com/psicc2/). If you're new to UML statecharts, this book is a great starting point. The first few chapters offer clear explanations of the essential concepts, supported by easy-to-follow examples.

**CRF Features:**  
- **Run-to-completion (RTC) execution model**  
- **C99 implementation**: Uses C11 atomics when available; otherwise, the application must define two simple atomic functions.  
- **Function-based states**: Each state is implemented as a function that processes events with an `if` / `else if` chain on the signal.  
- **Optional event pools**: Provide O(1) dynamic memory management to simplify buffering for modules.  
- **Wait-free event queues**: Multi-producer, single-consumer event queues for each state machine.  
- **Deferred and recalled events**: Support for deferring events and recalling them when needed.  
- **Interrupt-safe event generation**: Events can be generated and distributed safely from interrupt contexts.  
- **Unit testing**: Includes tests using the Unity framework.  

## Using CRF in a project

Add `src` to the include path and compile the sources in `src/core`. Include headers relative to `src`:

```c
#include "crf.h"
#include "mod/crf_lm73.h"
```

Modules live in `src/mod/<module>`: compile the sources of the modules you use. Their public headers sit directly in `src/mod` with a `crf_` prefix, so they do not collide with application headers. IDEs that compile every source under a linked folder (Eclipse-based ones like CCS or STM32CubeIDE) need the unused module folders excluded.

### Signals

A signal is the address of a small const object, so modules define their signals without a central list of numbers. Declare a module's signals in its header, after the event types they use, and define them in one of its source files:

```c
// header
#define LM73_SIGNALS(X) \
    X(SIG_LM73_TEMP, lm73_temp_tst) \
    X(SIG_LM73_READ, crf_event_tst)

LM73_SIGNALS(CRF_SIGNAL_DECLARE)

// one source file
LM73_SIGNALS(CRF_SIGNAL_DEFINE)
```

`CRF_NEW(SIG_LM73_TEMP)` then returns a `lm73_temp_tst *` of the right size. Compare signals with `==`: they are not integer constants, so they cannot be `switch` cases, and their values change between builds. Define `CRF_SIGNAL_NAMES` to store each signal's name for logging.

### State machines

`CRF_HSM_DEFINE` defines a state machine instance together with its event queue and defer queue, and `CRF_HSM_CTOR` constructs it on them. The queue lengths must be powers of 2 (the defer queue may be 0); other lengths do not compile. An initializer can follow the definition:

```c
CRF_HSM_DEFINE(lm73_tst, lm73_st, 8, 0) = {
    .config_st = { .address_u8 = 0x48, .period_ms_u16 = 100 }};

void app_init(void)
{
    CRF_HSM_CTOR(lm73_st, lm73_top);
}
```

The queue storage is static, so call `CRF_HSM_CTOR` in the file that holds the definition.

## Running the tests

The unit tests are built with [Zig](https://ziglang.org/) (0.16 or newer); Unity is fetched automatically as a Zig package.

```
zig build test              # build and run every test suite
zig build test-crf          # run a single suite (see `zig build --help` for the list)
zig build test -- -v        # pass arguments to the Unity runner
```

Framework tests live in `test/crf`, module tests in `test/modules/<module>`.

## Motivation

After reading [*Practical UML Statecharts in C/C++*](http://www.state-machine.com/psicc2/) (*The Book*), I became convinced of the importance of state machines and reactive code in embedded systems. It also hit me that the only way to keep source code documentation truly up-to-date is to generate the code from the documentation itself. Too often, I've seen beautiful documentation fall out of sync with the code because it was treated as an afterthought—written once the code was *done*. And let's face it, code is rarely *done*. Released? Maybe. But finished? Hardly.

According to *The Book*, most embedded applications can be broken down into independent state machines linked by event queues. If you can see the state charts and event data structures, you can get a solid understanding of what an application does. This realization was particularly relevant as I found myself increasingly tasked with firmware analysis at work. 

It often went something like this: "Hey, could you figure out why this motor driver suddenly started generating screeching dubstep music at a customer's site? Here’s the code." And as I dug in, I’d find out that the code had been running flawlessly for a decade across hundreds of deployments. No one had touched the source in 15 years, and the engineer who originally wrote it had left the company five years ago. 

The issue wasn’t with the hardware—it had been swapped out twice, and both replacements showed the same problem. The fault was in the firmware. This experience made me appreciate how invaluable reliable, up-to-date documentation is when dealing with large, legacy codebases. It’s one thing to inherit someone else’s code; it’s another to inherit their lack of documentation.

So just for fun, I decided to create my own state machine framework as a learning exercise. I wanted to explore how effective this docs-first approach could be on my own terms, without the pressure of deadlines. However, finding a purpose-built state machine drawing tool was challenging. I tried PlantUML to avoid building a GUI from scratch, but it quickly fell apart for anything beyond simple diagrams. Complex state machines became unmanageable, requiring hours to organize arrows and maintain readability, and even the smallest changes would mess everything up again. It became ovious that it would be easier to organize transitions manually than to wrestle with PlantUML.  

Since I already knew Python, I initially wanted to use Tkinter to build the GUI. Unfortunately, the lack of antialiasing made the drawings look terrible. GTK and Qt were viable options, but installing them can be fiddly and did not want them as dependency. Finally, I realized that SVG rendered in the browser would look great, allow saving the drawings as-is, and communication between the browser and a Python backend would be simple by using the Eel package. That approach worked, and I kept adding features until I had roughly what I needed.

I began using the code generator and the C framework for my projects, implementing features as new requirements and ideas came up.
